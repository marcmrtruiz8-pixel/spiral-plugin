#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Phase 1 editor: a status header (Ableton BPM, live delay time, pitch) above the
// generic parameter list. The designed interface arrives in phase 3.
class SpiralEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SpiralEditor (SpiralProcessor&);
    ~SpiralEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    SpiralProcessor& proc;
    juce::LookAndFeel_V4 lnf;
    juce::GenericAudioProcessorEditor generic;
    juce::String status;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpiralEditor)
};
