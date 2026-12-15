#pragma once
#include "GuiComponents.h"

class MvEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MvEditor (MvProcessor&);
    ~MvEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void place (juce::Component& c, float x, float y, float w, float h);   // координаты макета 1672x941
    void showSettingsMenu();
    static juce::Image makeBackground (int w, int h);

    MvProcessor& proc;
    MvLookAndFeel laf;
    juce::Image background;
    float k = 1.0f;

    KnobComponent upThresh, upRatio, dnThresh, dnRatio;
    KnobComponent attack, release, knee, makeup, mix;
    MeterComponent inMeter, outMeter;
    CurveComponent curve;
    MvButton bypassBtn, deltaBtn, btnA, btnB, copyBtn, undoBtn, redoBtn, gearBtn;
    juce::ButtonParameterAttachment bypassAttach, deltaAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MvEditor)
};
