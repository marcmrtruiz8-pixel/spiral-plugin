#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class SpiralProcessor;

// Factory presets (built in) + user presets (files in ~/Library/Audio/Presets/Spiral).
// A preset stores Beat/Time, Depth, bands, Snap, Pad layout and the fine settings;
// never ON/OFF, Freeze, the X-Pad or the tempo (that always comes from Ableton).
// Message thread only.
class PresetManager
{
public:
    explicit PresetManager (SpiralProcessor&);

    struct Entry { juce::String name; bool factory = false; juce::File file; };
    juce::Array<Entry> entries() const;   // factory first, then user presets A-Z

    static const juce::StringArray& paramIds();
    static juce::File folder();
    static constexpr const char* extension = ".spiralpreset";

    void load (const Entry&);
    void step (int dir);                  // ◀ ▶ through the whole list
    bool saveAs (const juce::String& name);
    bool saveCurrent();                   // overwrite the current user preset
    bool renameCurrent (const juce::String& newName);
    bool deleteCurrent();

    juce::String currentName() const;
    bool currentIsFactory() const;
    bool isDirty() const;                 // values changed since load / save
    int currentIndex() const;             // in entries(), -1 if not found

    // Sets the starting preset of a new instance (the factory "Classic Spiral").
    void initialiseIfNeeded();

private:
    std::map<juce::String, float> currentValues() const;
    void apply (const std::map<juce::String, float>&);
    void remember (const juce::String& name, bool factory, const std::map<juce::String, float>&);
    static std::map<juce::String, float> readFile (const juce::File&);
    bool writeFile (const juce::File&, const juce::String& name) const;

    SpiralProcessor& proc;
};
