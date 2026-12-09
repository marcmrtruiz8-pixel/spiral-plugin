#include "Presets.h"
#include "PluginProcessor.h"

namespace
{
    const char* kName    = "presetName";
    const char* kFactory = "presetFactory";
    const char* kSnap    = "PresetSnapshot";

    struct Factory { const char* name; std::map<juce::String, float> values; };

    // beat index: 1 RES, 2 1/16, 3 1/8, 4 1/4, 5 1/2, 6 3/4, 7 1, 8 2, 9 4, 10 8
    const std::vector<Factory>& factory()
    {
        static const std::vector<Factory> f = {
            { "Classic Spiral", { { "beat", 5 }, { "time", 242 }, { "depth", 60 }, { "low", 1 }, { "mid", 1 }, { "hi", 1 },
                                  { "snap", 1 }, { "padLayout", 0 }, { "pitchSpeed", 180 }, { "tail", 93 }, { "diffusion", 50 },
                                  { "colour", 6466 }, { "width", 30 }, { "volume", 85 } } },
            { "Resonator",      { { "beat", 1 }, { "time", 10 }, { "depth", 80 }, { "low", 1 }, { "mid", 1 }, { "hi", 1 },
                                  { "snap", 0 }, { "padLayout", 0 }, { "pitchSpeed", 120 }, { "tail", 95 }, { "diffusion", 20 },
                                  { "colour", 9000 }, { "width", 10 }, { "volume", 85 } } },
            { "Long Wash",      { { "beat", 7 }, { "time", 484 }, { "depth", 75 }, { "low", 1 }, { "mid", 1 }, { "hi", 1 },
                                  { "snap", 1 }, { "padLayout", 1 }, { "pitchSpeed", 400 }, { "tail", 97 }, { "diffusion", 85 },
                                  { "colour", 4200 }, { "width", 60 }, { "volume", 85 } } },
            { "Dark Dub",       { { "beat", 6 }, { "time", 363 }, { "depth", 65 }, { "low", 0 }, { "mid", 1 }, { "hi", 1 },
                                  { "snap", 1 }, { "padLayout", 0 }, { "pitchSpeed", 250 }, { "tail", 94 }, { "diffusion", 35 },
                                  { "colour", 2000 }, { "width", 40 }, { "volume", 90 } } },
        };
        return f;
    }
}

PresetManager::PresetManager (SpiralProcessor& p) : proc (p) {}

const juce::StringArray& PresetManager::paramIds()
{
    static const juce::StringArray ids { "beat", "time", "depth", "low", "mid", "hi", "snap", "padLayout",
                                         "pitchSpeed", "tail", "diffusion", "colour", "width", "volume" };
    return ids;
}

juce::File PresetManager::folder()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Presets/Spiral");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Spiral/Presets");
   #endif
}

juce::Array<PresetManager::Entry> PresetManager::entries() const
{
    juce::Array<Entry> list;
    for (auto& f : factory()) list.add ({ f.name, true, {} });

    auto files = folder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
    for (auto& f : files) list.add ({ f.getFileNameWithoutExtension(), false, f });
    return list;
}

std::map<juce::String, float> PresetManager::currentValues() const
{
    std::map<juce::String, float> v;
    for (auto& id : paramIds())
        v[id] = proc.apvts.getRawParameterValue (id)->load();
    return v;
}

void PresetManager::apply (const std::map<juce::String, float>& values)
{
    // Time first, so a preset with a manual time never glides through the old one.
    if (auto it = values.find ("time"); it != values.end()) proc.setParam ("time", it->second);
    for (auto& [id, v] : values)
        if (id != "time" && paramIds().contains (id))
            proc.setParam (id.toRawUTF8(), v);
}

void PresetManager::remember (const juce::String& name, bool isFactory, const std::map<juce::String, float>& values)
{
    auto& st = proc.apvts.state;
    st.setProperty (kName, name, nullptr);
    st.setProperty (kFactory, isFactory, nullptr);
    auto snap = st.getOrCreateChildWithName (kSnap, nullptr);
    snap.removeAllProperties (nullptr);
    for (auto& [id, v] : values) snap.setProperty (id, v, nullptr);
}

void PresetManager::initialiseIfNeeded()
{
    if (! proc.apvts.state.hasProperty (kName))
        remember (factory().front().name, true, factory().front().values);
}

std::map<juce::String, float> PresetManager::readFile (const juce::File& f)
{
    std::map<juce::String, float> v;
    if (auto xml = juce::XmlDocument::parse (f))
        if (xml->hasTagName ("SpiralPreset"))
            for (auto* e : xml->getChildWithTagNameIterator ("Param"))
                if (paramIds().contains (e->getStringAttribute ("id")))
                    v[e->getStringAttribute ("id")] = (float) e->getDoubleAttribute ("value");
    return v;
}

bool PresetManager::writeFile (const juce::File& f, const juce::String& name) const
{
    juce::XmlElement xml ("SpiralPreset");
    xml.setAttribute ("name", name);
    xml.setAttribute ("version", 1);
    for (auto& [id, v] : currentValues())
    {
        auto* e = xml.createNewChildElement ("Param");
        e->setAttribute ("id", id);
        e->setAttribute ("value", v);
    }
    f.getParentDirectory().createDirectory();
    return xml.writeTo (f);
}

void PresetManager::load (const Entry& e)
{
    std::map<juce::String, float> values;
    if (e.factory)
    {
        for (auto& f : factory()) if (e.name == f.name) values = f.values;
    }
    else values = readFile (e.file);
    if (values.empty()) return;

    apply (values);
    remember (e.name, e.factory, currentValues());
}

int PresetManager::currentIndex() const
{
    const auto list = entries();
    for (int i = 0; i < list.size(); ++i)
        if (list[i].name == currentName() && list[i].factory == currentIsFactory()) return i;
    return -1;
}

void PresetManager::step (int dir)
{
    const auto list = entries();
    if (list.isEmpty()) return;
    int i = currentIndex();
    i = i < 0 ? 0 : (i + dir + list.size()) % list.size();
    load (list[i]);
}

bool PresetManager::saveAs (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty()) return false;
    if (! writeFile (folder().getChildFile (name + extension), name)) return false;
    remember (name, false, currentValues());
    return true;
}

bool PresetManager::saveCurrent()
{
    if (currentIsFactory()) return false;
    return saveAs (currentName());
}

bool PresetManager::renameCurrent (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (currentIsFactory() || name.isEmpty()) return false;
    const auto from = folder().getChildFile (currentName() + extension);
    const auto to = folder().getChildFile (name + extension);
    if (! from.existsAsFile() || (to.existsAsFile() && to != from)) return false;
    if (! from.moveFileTo (to)) return false;
    if (auto xml = juce::XmlDocument::parse (to)) { xml->setAttribute ("name", name); xml->writeTo (to); }
    proc.apvts.state.setProperty (kName, name, nullptr);
    return true;
}

bool PresetManager::deleteCurrent()
{
    if (currentIsFactory()) return false;
    const auto f = folder().getChildFile (currentName() + extension);
    if (! f.deleteFile()) return false;
    // stay on the same sound, now unsaved
    proc.apvts.state.setProperty (kName, currentName(), nullptr);
    remember (currentName(), false, {});
    return true;
}

juce::String PresetManager::currentName() const
{
    return proc.apvts.state.getProperty (kName, "Classic Spiral").toString();
}

bool PresetManager::currentIsFactory() const
{
    return (bool) proc.apvts.state.getProperty (kFactory, true);
}

bool PresetManager::isDirty() const
{
    const auto snap = proc.apvts.state.getChildWithName (kSnap);
    if (! snap.isValid() || snap.getNumProperties() == 0) return true;
    for (auto& id : paramIds())
    {
        if (! snap.hasProperty (id)) return true;
        auto* prm = proc.apvts.getParameter (id);
        const float a = prm->convertTo0to1 ((float) snap.getProperty (id));
        const float b = prm->convertTo0to1 (proc.apvts.getRawParameterValue (id)->load());
        if (std::abs (a - b) > 1.0e-3f)
        {
            // a manual time only matters when Beat is Free
            if (id == "time" && juce::roundToInt (proc.apvts.getRawParameterValue ("beat")->load()) != 0) continue;
            return true;
        }
    }
    return false;
}
