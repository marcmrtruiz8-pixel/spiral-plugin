#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/Widgets.h"

// One movable, resizable block of the interface. Its children lay themselves out
// from its size, so it works anywhere and at any size above its minimum.
class Module : public juce::Component
{
public:
    Module (const juce::String& n, bool hasCard, int minWidth, int minHeight)
        : name (n), card (hasCard), minW (minWidth), minH (minHeight) {}
    void resized() override { if (layout) layout (getLocalBounds()); }
    void paint (juce::Graphics&) override;

    juce::String name, label;        // label: drawn by the module (e.g. "FX Frequency")
    bool card, labelIsTitle = false;
    int minW, minH;
    juce::Rectangle<int> labelArea;
    std::function<void (juce::Rectangle<int>)> layout;
};

// Shown while the layout is unlocked: drag a module to move it, drag its corner to resize.
class LayoutEditor : public juce::Component
{
public:
    explicit LayoutEditor (juce::Array<Module*>& m) : modules (m) {}
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onChanged;
    juce::Rectangle<int> area;       // where modules may go (content coordinates)

private:
    Module* hit (juce::Point<int>, bool& corner) const;
    juce::Array<Module*>& modules;
    Module* dragging = nullptr;
    bool resizing = false;
    juce::Rectangle<int> startRect;
};

// Small dialog drawn inside the plugin window (preset name, delete confirmation).
class NameDialog : public juce::Component
{
public:
    NameDialog();
    void show (const juce::String& title, const juce::String& initial, bool withEditor, const juce::String& okText,
               std::function<void (juce::String)> onOk);
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void close (bool ok);
    juce::String title;
    juce::TextEditor editor;
    spiral::ui::Pill okButton { "OK", spiral::ui::Pill::Style::toggle }, cancelButton { "Cancel", spiral::ui::Pill::Style::plain };
    std::function<void (juce::String)> done;
    bool hasEditor = true;
    juce::Rectangle<int> box;
};

class LockButton : public juce::Button
{
public:
    LockButton() : juce::Button ("Layout lock") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// The whole interface, drawn at its design size (1200 x 560) and scaled by the editor.
class SpiralContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int designW = 1200, designH = 560, headerH = 52;
    enum ModuleId { mScreen, mStrip, mBeat, mPadOpts, mKnobs, mFine, mBands, mOnOff, numModules };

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
    void showPresetMenu();
    void savePreset();
    void applyTheme();
    void placeHeader();
    void setupModules();
    juce::Rectangle<int> moduleRect (int layoutIndex, int module) const;
    void storeModuleRects();
    void resetModuleRects();
    void setEditing (bool);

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
    Pill layoutToggle { "Equal", Pill::Style::toggle }, snapButton { "Snap: beats", Pill::Style::toggle };
    Pill presetPrev { juce::String::fromUTF8 ("\xe2\x97\x80"), Pill::Style::plain }, presetNext { juce::String::fromUTF8 ("\xe2\x96\xb6"), Pill::Style::plain };
    Pill presetBox { "Classic Spiral", Pill::Style::plain }, saveButton { "Save", Pill::Style::plain }, menuButton { "", Pill::Style::plain };
    Pill resetButton { "Reset layout", Pill::Style::plain };
    LockButton lockButton;

    Module modules[numModules] {
        Module ("Screen", false, 200, 140), Module ("X-Pad", false, 240, 44), Module ("Beat", false, 120, 36),
        Module ("Pad options", false, 96, 36), Module ("Knobs", true, 150, 110), Module ("Fine tuning", true, 160, 100),
        Module ("FX Frequency", false, 120, 64), Module ("ON / OFF", false, 100, 60) };
    juce::Array<Module*> moduleList;
    LayoutEditor layoutEditor { moduleList };
    NameDialog dialog;

    bool timeDragging = false, editing = false;
    juce::Rectangle<int> header, titleArea, bpmArea;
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
