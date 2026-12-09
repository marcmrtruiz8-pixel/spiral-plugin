#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "SpiralDSP.h"
#include "XPad.h"
#include "Presets.h"

namespace ParamID
{
    inline constexpr const char* beat      = "beat";
    inline constexpr const char* time      = "time";
    inline constexpr const char* depth     = "depth";
    inline constexpr const char* low       = "low";
    inline constexpr const char* mid       = "mid";
    inline constexpr const char* hi        = "hi";
    inline constexpr const char* on        = "on";
    inline constexpr const char* freeze    = "freeze";
    inline constexpr const char* glide     = "pitchSpeed";
    inline constexpr const char* tail      = "tail";
    inline constexpr const char* diffusion = "diffusion";
    inline constexpr const char* colour    = "colour";
    inline constexpr const char* width     = "width";
    inline constexpr const char* volume    = "volume";
    inline constexpr const char* snap      = "snap";
    inline constexpr const char* padLayout = "padLayout";
    inline constexpr const char* xpadTouch = "xpadTouch";
    inline constexpr const char* xpadPos   = "xpadPos";
}

class SpiralProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    SpiralProcessor();
    ~SpiralProcessor() override;

    // Beat choices: 0 = Free (use Time), 1 = RES (10 ms), then 1/16 .. 8 beats.
    static const juce::StringArray beatNames;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets { *this };

    // Sets a parameter from the message thread as one host gesture.
    void setParam (const char* id, float plainValue);

    // Live state for the editor (written by the audio thread).
    std::atomic<double> hostBpm   { 120.0 };
    std::atomic<double> activeMs  { 242.0 };   // delay time the engine is heading to
    std::atomic<int>    activePad { 4 };       // highlighted pad, -1 = none
    std::atomic<bool>   effectOn  { false };   // ON as heard (includes a held X-Pad)
    std::atomic<bool>   momentary { false };   // X-Pad held with FX off, not latched
    const spiral::Meter& meter() const { return dsp.meter; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleAsyncUpdate() override;

    spiral::SpiralDSP dsp;
    spiral::XPadLogic xpad;
    juce::AudioBuffer<float> scratch;
    double lastBpm = 120.0;

    std::atomic<int>    pendingBeat { 0 };
    std::atomic<double> pendingTime { 0.0 };

    struct Raw
    {
        std::atomic<float>* beat; std::atomic<float>* time; std::atomic<float>* depth;
        std::atomic<float>* low;  std::atomic<float>* mid;  std::atomic<float>* hi;
        std::atomic<float>* on;   std::atomic<float>* freeze;
        std::atomic<float>* glide; std::atomic<float>* tail; std::atomic<float>* diffusion;
        std::atomic<float>* colour; std::atomic<float>* width; std::atomic<float>* volume;
        std::atomic<float>* snap; std::atomic<float>* padLayout;
        std::atomic<float>* xpadTouch; std::atomic<float>* xpadPos;
    } raw {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpiralProcessor)
};
