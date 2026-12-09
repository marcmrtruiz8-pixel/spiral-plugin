#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// Phase 2 editor: working X-Pad and controls in a plain Booth-coloured layout.
// The designed interface (3 layouts, 3 themes, Vortex, fonts) arrives in phase 3.

class SpiralLook : public juce::LookAndFeel_V4
{
public:
    SpiralLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
};

class XPadStrip : public juce::Component
{
public:
    explicit XPadStrip (SpiralProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void setPos (const juce::MouseEvent&);
    SpiralProcessor& proc;
    juce::RangedAudioParameter* pos;
    juce::RangedAudioParameter* touch;
};

class SpiralEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SpiralEditor (SpiralProcessor&);
    ~SpiralEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    float param (const char* id) const;
    void toggle (const char* id);
    void stepBeat (int dir);
    void timeKnobToFree();

    SpiralProcessor& proc;
    SpiralLook look;
    juce::TooltipWindow tooltips { this, 700 };

    XPadStrip strip;
    juce::TextButton beatLeft { juce::String::fromUTF8 ("\xe2\x97\x80") }, beatRight { juce::String::fromUTF8 ("\xe2\x96\xb6") };
    juce::TextButton layoutEqual { "Equal" }, layoutSmooth { "Smooth" }, snapButton { "Snap: beats" };
    juce::TextButton bandButtons[3] { juce::TextButton ("Low"), juce::TextButton ("Mid"), juce::TextButton ("Hi") };
    juce::TextButton onButton { "ON / OFF" }, freezeButton { "Freeze" };

    juce::Slider timeKnob, depthKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> depthAttach;
    bool timeDragging = false;

    struct Fine { juce::Label label; juce::Slider slider; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach; };
    Fine fine[6];

    juce::Rectangle<int> leftCard, rightCard, fineCard, readout, beatOut, hintArea, xpadTitle, bandsTitle, fineTitle;
    juce::String hint, beatText = "1/2", msText = "242", statusText;
    bool blink = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpiralEditor)
};
