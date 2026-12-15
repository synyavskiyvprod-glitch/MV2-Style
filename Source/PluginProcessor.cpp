#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF  = juce::AudioParameterFloat;
using Attr = juce::AudioParameterFloatAttributes;

static juce::NormalisableRange<float> skewed (float lo, float hi, float step, float centre)
{
    juce::NormalisableRange<float> r (lo, hi, step);
    r.setSkewForCentre (centre);
    return r;
}

juce::AudioProcessorValueTreeState::ParameterLayout MvProcessor::createLayout()
{
    using juce::ParameterID;
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    auto fromText = [] (const juce::String& s) { return s.retainCharacters ("-+.0123456789").getFloatValue(); };
    auto db   = [&] { return Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })
                                   .withValueFromStringFunction (fromText); };
    auto ratio = [&] { return Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + ":1"; })
                                    .withValueFromStringFunction (fromText); };
    auto ms   = [&] { return Attr().withStringFromValueFunction ([] (float v, int)
                                   { return v < 10.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms"; })
                                   .withValueFromStringFunction (fromText); };

    l.add (std::make_unique<APF> (ParameterID { "upThresh", 1 }, "Upward Threshold",
           juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -48.0f, db()));
    l.add (std::make_unique<APF> (ParameterID { "upRatio", 1 }, "Upward Ratio",
           skewed (1.0f, 8.0f, 0.1f, 2.5f), 1.5f, ratio()));
    l.add (std::make_unique<APF> (ParameterID { "dnThresh", 1 }, "Downward Threshold",
           juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -24.0f, db()));
    l.add (std::make_unique<APF> (ParameterID { "dnRatio", 1 }, "Downward Ratio",
           skewed (1.0f, 20.0f, 0.1f, 4.0f), 4.0f, ratio()));
    l.add (std::make_unique<APF> (ParameterID { "attack", 1 }, "Attack",
           skewed (0.1f, 100.0f, 0.1f, 5.0f), 1.0f, ms()));
    l.add (std::make_unique<APF> (ParameterID { "release", 1 }, "Release",
           skewed (5.0f, 1000.0f, 1.0f, 100.0f), 100.0f, ms()));
    l.add (std::make_unique<APF> (ParameterID { "knee", 1 }, "Knee",
           juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f), 6.0f,
           Attr().withStringFromValueFunction ([] (float v, int) { return v < 0.05f ? juce::String ("Hard") : juce::String (v, 1) + " dB"; })
                 .withValueFromStringFunction (fromText)));
    l.add (std::make_unique<APF> (ParameterID { "makeup", 1 }, "Make-Up",
           juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 3.0f,
           Attr().withStringFromValueFunction ([] (float v, int) { return (v >= 0 ? "+" : "") + juce::String (v, 1) + " dB"; })
                 .withValueFromStringFunction (fromText)));
    l.add (std::make_unique<APF> (ParameterID { "mix", 1 }, "Mix",
           juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
           Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + "%"; })
                 .withValueFromStringFunction (fromText)));
    l.add (std::make_unique<juce::AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    l.add (std::make_unique<juce::AudioParameterBool> (ParameterID { "delta", 1 }, "Delta", false));
    return l;
}

MvProcessor::MvProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "STATE", createLayout())
{
    for (int i = 0; i < 2; ++i) { inPeak[i].store (0.0f); outPeak[i].store (0.0f); }
    slotState[0] = apvts.copyState();
    slotState[1] = apvts.copyState();
}

juce::AudioProcessorEditor* MvProcessor::createEditor() { return new MvEditor (*this); }

bool MvProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo())
           && o == l.getMainInputChannelSet();
}

GainParams MvProcessor::getGainParams() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    GainParams p;
    p.upThresh = v ("upThresh"); p.upRatio = v ("upRatio");
    p.dnThresh = v ("dnThresh"); p.dnRatio = v ("dnRatio");
    p.knee = v ("knee");
    return p;
}

void MvProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    env = 0.0f;
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    makeupSm.reset (sr, 0.03); mixSm.reset (sr, 0.03); bypassSm.reset (sr, 0.02);
    makeupSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (v ("makeup")));
    mixSm.setCurrentAndTargetValue (v ("mix") * 0.01f);
    bypassSm.setCurrentAndTargetValue (v ("bypass") > 0.5f ? 1.0f : 0.0f);
}

static void storeMax (std::atomic<float>& a, float v)
{
    float cur = a.load();
    while (v > cur && ! a.compare_exchange_weak (cur, v)) {}
}

void MvProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n  = buf.getNumSamples();
    const int ch = juce::jmin (buf.getNumChannels(), 2);
    if (ch == 0) return;

    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const GainParams gp = getGainParams();
    const float attMs = juce::jmax (0.05f, v ("attack")), relMs = juce::jmax (1.0f, v ("release"));
    const float aA = std::exp (-1.0f / (attMs * 0.001f * (float) sr));
    const float aR = std::exp (-1.0f / (relMs * 0.001f * (float) sr));
    const bool delta = v ("delta") > 0.5f;

    makeupSm.setTargetValue (juce::Decibels::decibelsToGain (v ("makeup")));
    mixSm.setTargetValue (v ("mix") * 0.01f);
    bypassSm.setTargetValue (v ("bypass") > 0.5f ? 1.0f : 0.0f);

    float pkIn[2] = { 0, 0 }, pkOut[2] = { 0, 0 };
    float lastDb = -100.0f;

    float* data[2] = { buf.getWritePointer (0), ch > 1 ? buf.getWritePointer (1) : nullptr };

    for (int i = 0; i < n; ++i)
    {
        float in[2] = { 0, 0 };
        float level = 0.0f;
        for (int c = 0; c < ch; ++c)
        {
            in[c] = data[c][i];
            const float a = std::abs (in[c]);
            pkIn[c] = juce::jmax (pkIn[c], a);
            level   = juce::jmax (level, a);
        }

        // детектор (линк по каналам): быстрая реакция на рост, release на спад
        env = level > env ? aA * env + (1.0f - aA) * level
                          : aR * env + (1.0f - aR) * level;
        lastDb = juce::Decibels::gainToDecibels (env, -120.0f);
        const float g = juce::Decibels::decibelsToGain (computeGainDb (lastDb, gp));

        const float mk = makeupSm.getNextValue(), mx = mixSm.getNextValue(), bp = bypassSm.getNextValue();
        for (int c = 0; c < ch; ++c)
        {
            const float wet   = in[c] * g * mk;
            const float mixed = in[c] * (1.0f - mx) + wet * mx;
            const float sig   = delta ? (mixed - in[c]) : mixed;
            const float out   = in[c] * bp + sig * (1.0f - bp);
            data[c][i] = out;
            pkOut[c] = juce::jmax (pkOut[c], std::abs (out));
        }
    }

    for (int c = 0; c < ch; ++c) { storeMax (inPeak[c], pkIn[c]); storeMax (outPeak[c], pkOut[c]); }
    if (ch == 1) { storeMax (inPeak[1], pkIn[0]); storeMax (outPeak[1], pkOut[0]); }
    levelDb.store (lastDb);
}

void MvProcessor::switchSlot (int newSlot)
{
    if (newSlot == currentSlot) return;
    slotState[currentSlot] = apvts.copyState();
    currentSlot = newSlot;
    apvts.replaceState (slotState[currentSlot].createCopy());
}

void MvProcessor::copyToOtherSlot()
{
    slotState[1 - currentSlot] = apvts.copyState();
}

void MvProcessor::resetAllParameters()
{
    undoManager.beginNewTransaction();
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->getDefaultValue());
            rp->endChangeGesture();
        }
}

void MvProcessor::getStateInformation (juce::MemoryBlock& d)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d);
}

void MvProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MvProcessor(); }
