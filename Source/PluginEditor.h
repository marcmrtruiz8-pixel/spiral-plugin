#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/Widgets.h"

// The whole interface, drawn at its design size (1200 x 560) and scaled by the editor.
class SpiralContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int designW = 1200, designH = 560;

    explicit SpiralContent (SpiralProcessor&);
    ~SpiralContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    int layout() const;
    int themeIndex() const;     // the theme in use (resolves "auto")
    std::function<void (float)> onScaleChosen;

private:
    void timerCallback() override;
    float param (const char* id) const;
    void toggle (const char* id);
    void stepBeat (int dir);
    void timeKnobToFree();
    void showMenu();
    void applyTheme();
    void layoutA();
    void layoutB();
    void layoutC();

    SpiralProcessor& proc;
    spiral::ui::SpiralLook look;
    juce::TooltipWindow tooltips { this, 700 };

    spiral::ui::Vortex vortex;
    spiral::ui::XPadStrip strip;
    spiral::ui::BeatBox beat;
    spiral::ui::Knob timeKnob { "Time" }, depthKnob { "Level/Depth" };
    spiral::ui::Knob fine[6] { spiral::ui::Knob ("Pitch speed"), spiral::ui::Knob ("Tail"), spiral::ui::Knob ("Diffusion"),
                               spiral::ui::Knob ("Colour"), spiral::ui::Knob ("Width"), spiral::ui::Knob ("Volume") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> depthAttach, fineAttach[6];

    using Pill = spiral::ui::Pill;
    Pill bands[3] { Pill ("Low", Pill::Style::toggle), Pill ("Mid", Pill::Style::toggle), Pill ("Hi", Pill::Style::toggle) };
    Pill onButton { "ON / OFF", Pill::Style::onOff }, freezeButton { "Freeze", Pill::Style::freeze };
    Pill segEqual { "Equal", Pill::Style::segmentLeft }, segSmooth { "Smooth", Pill::Style::segmentRight };
    Pill layoutToggle { "Equal", Pill::Style::toggle }, snapButton { "Snap: beats", Pill::Style::toggle };
    Pill presetPrev { juce::String::fromUTF8 ("\xe2\x97\x80"), Pill::Style::plain }, presetNext { juce::String::fromUTF8 ("\xe2\x96\xb6"), Pill::Style::plain };
    Pill presetBox { "Default", Pill::Style::plain }, saveButton { "Save", Pill::Style::plain }, menuButton { "", Pill::Style::plain };

    bool timeDragging = false;
    juce::Rectangle<int> header, titleArea, bpmArea, beatLabelArea, bandsLabelArea, fineTitleArea;
    juce::Array<juce::Rectangle<int>> cards, dividers;
    juce::String bpmText;
    int appliedTheme = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpiralContent)
};

class SpiralEditor : public juce::AudioProcessorEditor
{
public:
    explicit SpiralEditor (SpiralProcessor&);
    void resized() override;

private:
    SpiralProcessor& proc;
    SpiralContent content;
    bool ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpiralEditor)
};
