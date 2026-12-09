#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Theme.h"
#include "../PluginProcessor.h"

namespace spiral::ui
{

// Look and feel bound to the current theme.
class SpiralLook : public juce::LookAndFeel_V4
{
public:
    SpiralLook();
    void setTheme (int index);
    const Theme& t() const { return *current; }
    const Fonts& fonts() const { return *fontsPtr; }
    bool sketch() const { return current->sketch; }
    float rad (float r) const { return current->sketch ? 0.0f : r; }        // corner radius for this look
    juce::Font text (float h, int weight = 400) const;                      // UI text for this look
    juce::Font display (float h) const;                                     // values / titles for this look

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getPopupMenuFont() override;

private:
    juce::SharedResourcePointer<Fonts> fontsPtr;
    const Theme* current = &theme (0);
};

inline SpiralLook& lookOf (const juce::Component& c) { return dynamic_cast<SpiralLook&> (c.getLookAndFeel()); }

// Flat button drawn from the theme.
class Pill : public juce::Button
{
public:
    enum class Style { plain, toggle, onOff, freeze, segmentLeft, segmentRight };
    Pill (const juce::String& label, Style s) : juce::Button (label), style (s) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    Style style;
    bool blinkPhase = true;
    float fontHeight = 15.0f;
    bool displayFont = false;
};

// Rotary knob with its name and a value box (click the box and type an exact value).
class Knob : public juce::Component
{
public:
    explicit Knob (const juce::String& name);
    enum class Box { below, beside };
    void setBox (Box b, int knobSize);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;

private:
    juce::String name;
    Box box = Box::below;
    int knobSize = 80;
};

// The X-Pad strip (10 pads, Equal or Smooth layout).
class XPadStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit XPadStrip (SpiralProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    float labelHeight = 13.0f;
    void refreshIfChanged();   // repaint only when something it shows has changed

private:
    juce::String lastState;
    void setPos (const juce::MouseEvent&);
    SpiralProcessor& proc;
    juce::RangedAudioParameter* pos;
    juce::RangedAudioParameter* touch;
};

// Beat value with ◀ ▶ around it (inline) or under it (stacked).
class BeatBox : public juce::Component
{
public:
    BeatBox();
    void setStacked (bool s) { stacked = s; resized(); }
    void setText (const juce::String& s) { if (s != text) { text = s; repaint(); } }
    void paint (juce::Graphics&) override;
    void resized() override;
    Pill left, right;
    float fontHeight = 18.0f;

private:
    juce::Rectangle<int> display;
    juce::String text = "1/2";
    bool stacked = false;
};

// The "Vortex" screen: one ring per echo, fed by the audio engine (ported from the prototype).
class Vortex : public juce::Component, private juce::Timer
{
public:
    explicit Vortex (SpiralProcessor&);
    void setCompact (bool c) { compact = c; repaint(); }
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    float param (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }

    SpiralProcessor& proc;
    struct Echo { double p0, a0, r = 0, amp = 0, rf = 0, af = 0; bool frozen = false; };
    std::vector<Echo> echoes;
    double visMs = 242, visRate = 1, visLvl = 0, visWet = 0, phase = 0, lastSpawn = 0, spin = 0;
    double lastTime = 0;
    bool compact = false;
    juce::String beatText, msText, status, lastSignature;
};

} // namespace spiral::ui
