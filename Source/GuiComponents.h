#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace mv
{
    inline const juce::Colour purple   { 0xff9b5cff };
    inline const juce::Colour purpleHi { 0xffd9b3ff };
    inline const juce::Colour purpleLo { 0xff5a2ee0 };
    inline const juce::Colour textCol  { 0xffdcdce6 };
    inline const juce::Colour dimCol   { 0xff8a8a98 };

    inline juce::Font makeFont (float h, bool bold = true, float kerning = 0.0f, bool italic = false)
    {
        int style = (bold ? juce::Font::bold : 0) | (italic ? juce::Font::italic : 0);
        return juce::Font (juce::FontOptions (h, style).withKerningFactor (kerning));
    }
}

//==============================================================================
// Стиль ручек: металлическая «шайба», светящаяся фиолетовая дуга, риски по кругу
class MvLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider&) override
    {
        using namespace mv;
        const float R = juce::jmin (w, h) * 0.5f;
        const juce::Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
        const float ang = a0 + pos * (a1 - a0);
        auto pt = [&] (float r, float a) { return juce::Point<float> (c.x + r * std::sin (a), c.y - r * std::cos (a)); };

        // риски
        const int nT = 21;
        for (int i = 0; i < nT; ++i)
        {
            const float a = a0 + (float) i / (float) (nT - 1) * (a1 - a0);
            const bool lit = a <= ang + 0.001f;
            g.setColour (lit ? purple.withAlpha (0.85f) : juce::Colour (0xff4d4d58));
            g.drawLine (juce::Line<float> (pt (R * 0.90f, a), pt (R * 0.99f, a)), juce::jmax (1.0f, R * 0.02f));
        }

        // тёмный ободок
        const float rb = R * 0.82f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff23232b), c.x - rb * 0.6f, c.y - rb * 0.8f,
                                                 juce::Colour (0xff020203), c.x + rb * 0.6f, c.y + rb * 0.8f, false));
        g.fillEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f);

        // дорожка и светящаяся дуга значения
        const float rArc = R * 0.735f, th = R * 0.075f;
        juce::Path track;
        track.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, a0, a1, true);
        g.setColour (purpleLo.withAlpha (0.20f));
        g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (ang - a0 > 0.01f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, a0, ang, true);
            for (int k = 3; k >= 1; --k)
            {
                g.setColour (purple.withAlpha (0.07f * (float) (4 - k)));
                g.strokePath (val, juce::PathStrokeType (th + R * 0.05f * (float) k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setGradientFill (juce::ColourGradient (purpleLo, pt (rArc, a0), purpleHi, pt (rArc, a1), false));
            g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // металлическая шайба
        const float rf = R * 0.60f;
        juce::Rectangle<float> face (c.x - rf, c.y - rf, rf * 2.0f, rf * 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9b9c2), c.x - rf * 0.55f, c.y - rf * 0.75f,
                                                 juce::Colour (0xff1c1c22), c.x + rf * 0.6f, c.y + rf * 0.85f, false));
        g.fillEllipse (face);

        g.saveState();
        juce::Path clip; clip.addEllipse (face);
        g.reduceClipRegion (clip);
        juce::Random rnd (7);                                   // «точёный» металл: тонкие лучи
        for (int i = 0; i < 90; ++i)
        {
            const float a = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
            g.setColour (juce::Colours::white.withAlpha (rnd.nextFloat() * 0.07f));
            g.drawLine (juce::Line<float> (c, pt (rf, a)), 0.7f);
        }
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.16f), c.x, c.y,
                                                 juce::Colours::transparentBlack, c.x, c.y + rf, true));
        g.fillEllipse (face);
        g.restoreState();

        g.setColour (juce::Colours::white.withAlpha (0.50f));
        g.drawEllipse (face, juce::jmax (1.0f, R * 0.018f));
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.drawEllipse (face.expanded (R * 0.014f), juce::jmax (1.0f, R * 0.022f));

        // указатель
        juce::Path ind;
        ind.startNewSubPath (pt (rf * 0.16f, ang));
        ind.lineTo (pt (rf * 0.84f, ang));
        g.setColour (juce::Colour (0xfff2ecff));
        g.strokePath (ind, juce::PathStrokeType (juce::jmax (1.5f, R * 0.04f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};

//==============================================================================
// Ручка + подпись сверху + значение снизу
class KnobComponent : public juce::Component
{
public:
    KnobComponent (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID, const juce::String& title)
        : titleText (title), param (*apvts.getParameter (paramID)), attach (apvts, paramID, slider)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        slider.setMouseDragSensitivity (220);
        slider.setDoubleClickReturnValue (true, param.convertFrom0to1 (param.getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        b.removeFromTop ((int) (getHeight() * 0.14f));
        b.removeFromBottom ((int) (getHeight() * 0.13f));
        const int s = juce::jmin (b.getWidth(), b.getHeight());
        slider.setBounds (b.withSizeKeepingCentre (s, s));
    }

    void paint (juce::Graphics& g) override
    {
        using namespace mv;
        const auto all = getLocalBounds().toFloat();
        auto top = all.withHeight (all.getHeight() * 0.14f);
        g.setColour (textCol);
        g.setFont (makeFont (top.getHeight() * 0.60f, true, 0.05f));
        g.drawText (titleText.toUpperCase(), top, juce::Justification::centred);

        auto bot = all.withTop (all.getBottom() - all.getHeight() * 0.13f);
        auto pill = bot.withSizeKeepingCentre (juce::jmin (all.getWidth() * 0.78f, bot.getHeight() * 3.2f), bot.getHeight() * 0.92f);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (pill, pill.getHeight() * 0.35f);
        g.setColour (textCol);
        g.setFont (makeFont (bot.getHeight() * 0.62f, false));
        g.drawText (param.getText (param.convertTo0to1 ((float) slider.getValue()), 32), pill, juce::Justification::centred);
    }

private:
    juce::String titleText;
    juce::RangedAudioParameter& param;
    juce::Slider slider;
    juce::AudioProcessorValueTreeState::SliderAttachment attach;
};

//==============================================================================
// Кнопки: текстовые (Bypass, Delta, A, B, A>B) и иконки (undo, redo, шестерёнка)
class MvButton : public juce::Button
{
public:
    enum Kind { Text, Undo, Redo, Gear };
    explicit MvButton (const juce::String& name, Kind k = Text) : juce::Button (name), kind (k)
    {
        setButtonText (name);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paintButton (juce::Graphics& g, bool hover, bool down) override
    {
        using namespace mv;
        auto b = getLocalBounds().toFloat().reduced (2.0f);
        const bool on = getToggleState();
        const float en = isEnabled() ? 1.0f : 0.35f;

        if (kind == Text)
        {
            const float cr = b.getHeight() * 0.18f;
            if (on)
                for (int k = 1; k <= 4; ++k)
                {
                    g.setColour (purple.withAlpha (0.06f * (float) (5 - k) * en));
                    g.drawRoundedRectangle (b.expanded ((float) k * 1.6f), cr + (float) k, 2.0f);
                }
            g.setGradientFill (juce::ColourGradient (juce::Colour (on ? 0xff2d1b5c : 0xff1f1f26), b.getX(), b.getY(),
                                                     juce::Colour (on ? 0xff180e35 : 0xff111116), b.getX(), b.getBottom(), false));
            g.fillRoundedRectangle (b, cr);
            g.setColour ((on ? purple.brighter (0.2f) : juce::Colour (0xff414150)).withMultipliedAlpha (en));
            g.drawRoundedRectangle (b, cr, on ? 2.0f : 1.5f);
            g.setColour ((on ? juce::Colour (0xfff3eaff) : textCol).withMultipliedAlpha (en));
            g.setFont (makeFont (b.getHeight() * 0.40f, true, 0.04f));
            g.drawText (getButtonText(), b, juce::Justification::centred);
            if (hover || down) { g.setColour (juce::Colours::white.withAlpha (down ? 0.10f : 0.05f)); g.fillRoundedRectangle (b, cr); }
            return;
        }

        const auto col = (hover ? juce::Colours::white : textCol).withMultipliedAlpha (en);
        const auto c = b.getCentre();
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.30f;
        g.setColour (col);

        if (kind == Gear)
        {
            juce::Path p;
            p.setUsingNonZeroWinding (false);
            p.addStar (c, 8, r * 0.82f, r * 1.10f, 0.0f);
            p.addEllipse (c.x - r * 0.38f, c.y - r * 0.38f, r * 0.76f, r * 0.76f);
            g.setColour (purple.withMultipliedAlpha (en).interpolatedWith (juce::Colours::white, hover ? 0.35f : 0.1f));
            g.fillPath (p);
        }
        else
        {
            juce::Path arc;
            arc.startNewSubPath (c.x - r * 0.55f, c.y - r * 0.15f);
            arc.cubicTo (c.x - r * 0.1f, c.y - r * 1.0f, c.x + r * 1.0f, c.y - r * 0.8f, c.x + r * 0.9f, c.y + r * 0.6f);
            juce::Path head;
            head.addTriangle (c.x - r * 0.95f, c.y - r * 0.10f, c.x - r * 0.25f, c.y - r * 0.75f, c.x - r * 0.10f, c.y + r * 0.35f);
            if (kind == Redo)
            {
                const auto t = juce::AffineTransform::scale (-1.0f, 1.0f, c.x, c.y);
                arc.applyTransform (t); head.applyTransform (t);
            }
            g.strokePath (arc, juce::PathStrokeType (r * 0.20f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.fillPath (head);
        }
    }

private:
    Kind kind;
};

//==============================================================================
// Панель стереометра с шкалой, заголовком и пик-индикатором
class MeterComponent : public juce::Component
{
public:
    MeterComponent (const juce::String& title, bool scaleOnLeft) : titleText (title), scaleLeft (scaleOnLeft)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void pushLevels (float linL, float linR)
    {
        const float d[2] = { juce::Decibels::gainToDecibels (linL, -100.0f), juce::Decibels::gainToDecibels (linR, -100.0f) };
        for (int i = 0; i < 2; ++i)
        {
            shown[i] = juce::jmax (d[i], shown[i] - 2.2f);
            peakHold = juce::jmax (peakHold, d[i]);
        }
        repaint();
    }

    void mouseDown (const juce::MouseEvent&) override { peakHold = -100.0f; repaint(); }

    void paint (juce::Graphics& g) override
    {
        using namespace mv;
        g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 217.0f, (float) getHeight() / 603.0f));
        const juce::Rectangle<float> panel (0.0f, 0.0f, 217.0f, 603.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff101015), 0, 0, juce::Colour (0xff08080b), 0, 603, false));
        g.fillRoundedRectangle (panel.reduced (1.0f), 26.0f);
        g.setColour (juce::Colour (0xff30303a));
        g.drawRoundedRectangle (panel.reduced (1.5f), 26.0f, 2.0f);

        g.setColour (textCol);
        g.setFont (makeFont (30.0f, true, 0.03f));
        g.drawText (titleText, juce::Rectangle<float> (0, 18, 217, 40), juce::Justification::centred);

        const float topY = 95.0f, botY = 515.0f;
        const float xBars[2] = { scaleLeft ? 118.0f : 48.0f, scaleLeft ? 146.0f : 76.0f };
        const float barW = 24.0f;
        const int segs = 32;
        const float segH = (botY - topY) / (float) segs;

        for (int ch = 0; ch < 2; ++ch)
            for (int s = 0; s < segs; ++s)
            {
                const float segDb = -48.0f + (float) s * 1.5f;           // s=0 — нижний сегмент
                const float y = botY - (float) (s + 1) * segH;
                const float frac = (float) s / (float) (segs - 1);
                const bool lit = shown[ch] >= segDb;
                juce::Colour cLit = juce::Colour (0xff7d3dff).interpolatedWith (purpleHi, frac);
                if (segDb >= -3.0f) cLit = juce::Colour (0xffff86d6);
                g.setColour (lit ? cLit : juce::Colour (0xff17171d));
                g.fillRoundedRectangle (xBars[ch], y + 1.2f, barW, segH - 2.4f, 2.0f);
            }

        g.setColour (dimCol);
        g.setFont (makeFont (21.0f, false));
        for (int db = 0; db >= -48; db -= 6)
        {
            const float y = topY + (float) (-db) / 48.0f * (botY - topY - segH) + segH * 0.5f;
            if (scaleLeft)
                g.drawText (juce::String (db), juce::Rectangle<float> (20, y - 12, 60, 24), juce::Justification::centredRight);
            else
                g.drawText (juce::String (db), juce::Rectangle<float> (140, y - 12, 60, 24), juce::Justification::centredLeft);
        }

        auto pill = juce::Rectangle<float> (48, 535, 130, 44);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (pill, 12.0f);
        g.setColour (juce::Colour (0xff3a3a46));
        g.drawRoundedRectangle (pill, 12.0f, 1.5f);
        g.setColour (textCol);
        g.setFont (makeFont (25.0f, false));
        g.drawText (peakHold < -99.0f ? juce::String ("-inf dB") : juce::String (peakHold, 1) + " dB", pill, juce::Justification::centred);
    }

private:
    juce::String titleText;
    bool scaleLeft;
    float shown[2] = { -100.0f, -100.0f };
    float peakHold = -100.0f;
};

//==============================================================================
// Нижняя «волна»: кривая «входной уровень → добавка усиления» + точка текущего уровня
class CurveComponent : public juce::Component
{
public:
    explicit CurveComponent (MvProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }

    void paint (juce::Graphics& g) override
    {
        using namespace mv;
        const auto b = getLocalBounds().toFloat();
        const GainParams gp = proc.getGainParams();
        const int N = 240;
        std::vector<float> gv ((size_t) N + 1);
        float maxAbs = 6.0f;
        for (int i = 0; i <= N; ++i)
        {
            gv[(size_t) i] = computeGainDb (-60.0f + 60.0f * (float) i / (float) N, gp);
            maxAbs = juce::jmax (maxAbs, std::abs (gv[(size_t) i]));
        }
        const float mid = b.getCentreY(), amp = b.getHeight() * 0.36f / maxAbs;
        auto xAt = [&] (float lvl) { return b.getX() + b.getWidth() * (lvl + 60.0f) / 60.0f; };

        juce::Path path;
        for (int i = 0; i <= N; ++i)
        {
            const float px = b.getX() + b.getWidth() * (float) i / (float) N, py = mid - gv[(size_t) i] * amp;
            if (i == 0) path.startNewSubPath (px, py); else path.lineTo (px, py);
        }

        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawHorizontalLine ((int) mid, b.getX(), b.getRight());

        juce::ColourGradient grad (purple.withAlpha (0.0f), b.getX(), 0, purple.withAlpha (0.0f), b.getRight(), 0, false);
        grad.addColour (0.10, purple); grad.addColour (0.90, purple);
        g.setGradientFill (grad);
        const float w[3] = { 12.0f, 7.0f, 3.5f };
        const float a[3] = { 0.10f, 0.16f, 0.35f };
        for (int k = 0; k < 3; ++k)
        {
            g.setColour (purple.withAlpha (a[k]));
            g.setGradientFill (grad);
            g.setOpacity (a[k] * 3.0f);
            g.strokePath (path, juce::PathStrokeType (w[k], juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setGradientFill (grad);
        g.setOpacity (1.0f);
        g.strokePath (path, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float lvl = juce::jlimit (-60.0f, 0.0f, proc.levelDb.load());
        const float dx = xAt (lvl), dy = mid - computeGainDb (lvl, gp) * amp;
        g.setColour (purple.withAlpha (0.35f)); g.fillEllipse (dx - 9, dy - 9, 18, 18);
        g.setColour (juce::Colour (0xfff2ecff)); g.fillEllipse (dx - 4, dy - 4, 8, 8);
    }

private:
    MvProcessor& proc;
};
