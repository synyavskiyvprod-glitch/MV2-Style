#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GainComputer.h"

class MvProcessor : public juce::AudioProcessor
{
public:
    MvProcessor();
    ~MvProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MV-2 Style"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- для интерфейса ---
    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> inPeak[2], outPeak[2];   // линейные пики с прошлого опроса
    std::atomic<float> levelDb { -100.0f };     // текущий уровень детектора, дБ

    GainParams getGainParams() const;
    void switchSlot (int newSlot);              // A/B
    void copyToOtherSlot();
    void resetAllParameters();
    int currentSlot = 0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::ValueTree slotState[2];

    double sr = 44100.0;
    float env = 0.0f;
    juce::SmoothedValue<float> makeupSm, mixSm, bypassSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MvProcessor)
};
