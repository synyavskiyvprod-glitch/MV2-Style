#include "PluginEditor.h"

static constexpr float kDesignW = 1672.0f, kDesignH = 941.0f;

MvEditor::MvEditor (MvProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      upThresh (p.apvts, "upThresh", "Threshold"), upRatio (p.apvts, "upRatio", "Ratio"),
      dnThresh (p.apvts, "dnThresh", "Threshold"), dnRatio (p.apvts, "dnRatio", "Ratio"),
      attack (p.apvts, "attack", "Attack"), release (p.apvts, "release", "Release"),
      knee (p.apvts, "knee", "Knee"), makeup (p.apvts, "makeup", "Make-Up"), mix (p.apvts, "mix", "Mix"),
      inMeter ("INPUT", true), outMeter ("OUTPUT", false), curve (p),
      bypassBtn ("BYPASS"), deltaBtn ("DELTA"), btnA ("A"), btnB ("B"), copyBtn ("A>B"),
      undoBtn ("undo", MvButton::Undo), redoBtn ("redo", MvButton::Redo), gearBtn ("settings", MvButton::Gear),
      bypassAttach (*p.apvts.getParameter ("bypass"), bypassBtn, &p.undoManager),
      deltaAttach  (*p.apvts.getParameter ("delta"),  deltaBtn,  &p.undoManager)
{
    setLookAndFeel (&laf);

    for (juce::Component* c : std::initializer_list<juce::Component*> { &upThresh, &upRatio, &dnThresh, &dnRatio, &attack, &release, &knee, &makeup, &mix,
                     &inMeter, &outMeter, &curve, &bypassBtn, &deltaBtn, &btnA, &btnB, &copyBtn, &undoBtn, &redoBtn, &gearBtn })
        addAndMakeVisible (c);

    btnA.setClickingTogglesState (true); btnB.setClickingTogglesState (true);
    btnA.setRadioGroupId (101);          btnB.setRadioGroupId (101);
    btnA.setToggleState (true, juce::dontSendNotification);
    btnA.onClick = [this] { if (btnA.getToggleState()) proc.switchSlot (0); };
    btnB.onClick = [this] { if (btnB.getToggleState()) proc.switchSlot (1); };
    copyBtn.onClick = [this] { proc.copyToOtherSlot(); };
    undoBtn.onClick = [this] { proc.undoManager.undo(); };
    redoBtn.onClick = [this] { proc.undoManager.redo(); };
    gearBtn.onClick = [this] { showSettingsMenu(); };

    setResizable (false, false);
    setSize (1100, 619);
    startTimerHz (30);
}

MvEditor::~MvEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MvEditor::place (juce::Component& c, float x, float y, float w, float h)
{
    c.setBounds (juce::roundToInt (x * k), juce::roundToInt (y * k), juce::roundToInt (w * k), juce::roundToInt (h * k));
}

void MvEditor::resized()
{
    k = (float) getWidth() / kDesignW;

    place (upThresh, 431 - 115, 212, 230, 280);   place (upRatio, 695 - 115, 212, 230, 280);
    place (dnThresh, 983 - 115, 212, 230, 280);   place (dnRatio, 1250 - 115, 212, 230, 280);

    place (attack,  393  - 85, 539, 170, 190);    place (release, 611  - 85, 539, 170, 190);
    place (knee,    836  - 85, 539, 170, 190);    place (makeup,  1061 - 85, 539, 170, 190);
    place (mix,     1283 - 85, 539, 170, 190);

    place (inMeter, 40, 145, 217, 603);           place (outMeter, 1418, 145, 217, 603);
    place (curve, 300, 788, 1080, 84);

    place (bypassBtn, 78, 814, 152, 66);          place (deltaBtn, 1405, 814, 134, 66);
    place (btnA, 1066, 38, 66, 52);               place (btnB, 1132, 38, 66, 52);
    place (copyBtn, 1244, 38, 104, 52);
    place (undoBtn, 1394, 38, 62, 52);            place (redoBtn, 1458, 38, 62, 52);
    place (gearBtn, 1565, 38, 68, 52);

    background = makeBackground (getWidth(), getHeight());
}

juce::Image MvEditor::makeBackground (int w, int h)
{
    juce::Image img (juce::Image::ARGB, w, h, false);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    juce::Random rnd (1234);
    for (int y = 0; y < h; ++y)
    {
        const float ty = (float) y / (float) h;
        const float rowN = (rnd.nextFloat() - 0.5f) * 9.0f;             // горизонтальные «царапины» шлифовки
        for (int x = 0; x < w; ++x)
        {
            const float dx = ((float) x / (float) w - 0.5f) * 2.0f, dy = (ty - 0.35f) * 2.0f;
            const float glow = 12.0f * std::exp (-(dx * dx * 0.8f + dy * dy * 1.6f));
            float v = 17.0f + 7.0f * (1.0f - ty) + glow + rowN + (rnd.nextFloat() - 0.5f) * 3.5f;
            v = juce::jlimit (0.0f, 255.0f, v);
            bd.setPixelColour (x, y, juce::Colour::fromRGB ((juce::uint8) v, (juce::uint8) v, (juce::uint8) (v + 4.0f)));
        }
    }
    return img;
}

void MvEditor::paint (juce::Graphics& g)
{
    using namespace mv;
    g.fillAll (juce::Colour (0xff060608));
    if (background.isValid()) g.drawImageAt (background, 0, 0);
    g.addTransform (juce::AffineTransform::scale (k));

    // стальная рамка
    juce::Path frame;
    frame.setUsingNonZeroWinding (false);
    frame.addRoundedRectangle (0.0f, 0.0f, kDesignW, kDesignH, 26.0f);
    frame.addRoundedRectangle (9.0f, 9.0f, kDesignW - 18.0f, kDesignH - 18.0f, 20.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb2b2bd), 0, 0, juce::Colour (0xff2a2a31), 0, kDesignH, false));
    g.fillPath (frame);

    // стальные разделители шапки и подвала
    for (float y : { 117.0f, 771.0f })
    {
        juce::ColourGradient s (juce::Colour (0xff3a3a42), 9, y, juce::Colour (0xff3a3a42), kDesignW - 9, y, false);
        s.addColour (0.5, juce::Colour (0xffb8b8c4));
        g.setGradientFill (s);
        g.fillRect (9.0f, y, kDesignW - 18.0f, 4.0f);
    }

    // название
    {
        juce::ColourGradient s (juce::Colour (0xfff2f2f8), 0, 30, juce::Colour (0xff7c7c88), 0, 100, false);
        g.setGradientFill (s);
        g.setFont (makeFont (84.0f, true, 0.0f, true));
        g.drawText ("MV-2", juce::Rectangle<float> (82, 22, 260, 96), juce::Justification::centredLeft);
        g.setColour (purple);
        g.setFont (makeFont (84.0f, false, 0.0f, true));
        g.drawText ("Style", juce::Rectangle<float> (320, 20, 220, 96), juce::Justification::centredLeft);
    }
    g.setColour (dimCol);
    g.setFont (makeFont (23.0f, false, 0.20f));
    g.drawText ("UP / DOWN COMPRESSOR", juce::Rectangle<float> (560, 40, 460, 50), juce::Justification::centredLeft);

    // тонкие вертикальные разделители в шапке и подвале
    g.setColour (juce::Colour (0xff3b3b46));
    for (float x : { 522.0f, 1226.0f, 1378.0f, 1541.0f }) g.fillRect (x, 38.0f, 2.0f, 54.0f);
    g.fillRect (272.0f, 815.0f, 2.0f, 66.0f);
    g.fillRect (1563.0f, 815.0f, 2.0f, 66.0f);

    // заголовки секций
    auto header = [&] (const juce::String& t, float cx, float lineL0, float lineL1, float lineR0, float lineR1)
    {
        g.setColour (purple);
        g.setFont (makeFont (40.0f, true, 0.02f));
        g.drawText (t, juce::Rectangle<float> (cx - 190, 142, 380, 58), juce::Justification::centred);
        juce::ColourGradient l (purple.withAlpha (0.0f), lineL0, 0, purple.withAlpha (0.8f), lineL1, 0, false);
        g.setGradientFill (l); g.fillRect (lineL0, 182.0f, lineL1 - lineL0, 2.0f);
        juce::ColourGradient r (purple.withAlpha (0.8f), lineR0, 0, purple.withAlpha (0.0f), lineR1, 0, false);
        g.setGradientFill (r); g.fillRect (lineR0, 182.0f, lineR1 - lineR0, 2.0f);
    };
    header ("UPWARD",   577, 300, 478, 673, 800);
    header ("DOWNWARD", 1104, 872, 982, 1226, 1372);

    g.setColour (juce::Colour (0x553b3b46));
    g.fillRect (835.0f, 195.0f, 2.0f, 295.0f);
    g.setColour (juce::Colour (0xff35353f));
    g.fillRect (283.0f, 510.0f, 1107.0f, 2.0f);

    g.setColour (juce::Colour (0xff6c6c7a));
    g.setFont (makeFont (21.0f, false, 0.32f));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("SMOOTH  \xE2\x80\xA2  TRANSPARENT  \xE2\x80\xA2  MUSICAL")),
                juce::Rectangle<float> (300, 860, 1072, 40), juce::Justification::centred);
}

void MvEditor::timerCallback()
{
    inMeter.pushLevels  (proc.inPeak[0].exchange (0.0f),  proc.inPeak[1].exchange (0.0f));
    outMeter.pushLevels (proc.outPeak[0].exchange (0.0f), proc.outPeak[1].exchange (0.0f));
    curve.repaint();

    undoBtn.setEnabled (proc.undoManager.canUndo());
    redoBtn.setEnabled (proc.undoManager.canRedo());
    btnA.setToggleState (proc.currentSlot == 0, juce::dontSendNotification);
    btnB.setToggleState (proc.currentSlot == 1, juce::dontSendNotification);
    const juce::String lbl = proc.currentSlot == 0 ? "A>B" : "B>A";
    if (copyBtn.getButtonText() != lbl) copyBtn.setButtonText (lbl);
}

void MvEditor::showSettingsMenu()
{
    juce::PopupMenu m;
    m.addItem (1, "Reset all parameters");
    m.addItem (2, "About");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (gearBtn), [this] (int r)
    {
        if (r == 1) proc.resetAllParameters();
        if (r == 2)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "MV-2 Style",
                "Up / Down compressor.\nUpward lifts quiet parts, Downward tames loud ones.\nA/B slots, undo/redo, delta listen.");
    });
}
