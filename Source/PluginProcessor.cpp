#include "PluginProcessor.h"
#include "PluginEditor.h"

const juce::StringArray SpiralProcessor::beatNames { "Free", "RES", "1/16", "1/8", "1/4", "1/2", "3/4", "1", "2", "4", "8" };

double SpiralProcessor::beatToMs (int beatIndex, double bpm, double freeMs)
{
    static const double beats[] = { 0.0, 0.0, 1.0 / 16, 1.0 / 8, 1.0 / 4, 1.0 / 2, 3.0 / 4, 1.0, 2.0, 4.0, 8.0 };
    if (beatIndex <= 0 || beatIndex >= (int) std::size (beats)) return freeMs;
    if (beatIndex == 1) return 10.0;   // RES: 10 ms resonator
    return juce::jlimit (10.0, 8000.0, beats[beatIndex] * 60000.0 / juce::jmax (1.0, bpm));
}

namespace
{
    juce::NormalisableRange<float> logRange (float lo, float hi)
    {
        return { lo, hi,
                 [] (float a, float b, float x) { return a * std::pow (b / a, x); },
                 [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); },
                 [] (float a, float b, float v) { return juce::jlimit (a, b, v); } };
    }

    juce::String msText (float v, int)
    {
        return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " ms"
                           : juce::String (v / 1000.0f, 2) + " s";
    }
    float msValue (const juce::String& t)
    {
        auto s = t.trim().toLowerCase();
        auto v = s.getFloatValue();
        return (s.endsWith ("s") && ! s.endsWith ("ms")) ? v * 1000.0f : v;
    }
    juce::String pctText (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; }
    juce::String hzText (float v, int)  { return juce::String (v / 1000.0f, 1) + " kHz"; }
    float hzValue (const juce::String& t)
    {
        auto s = t.trim().toLowerCase();
        auto v = s.getFloatValue();
        return s.contains ("k") || v < 100.0f ? v * 1000.0f : v;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SpiralProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pid = [] (const char* id) { return ParameterID { id, 1 }; };
    auto floatAttr = [] (auto toText, auto fromText, const char* label)
    {
        return AudioParameterFloatAttributes().withStringFromValueFunction (toText)
                                              .withValueFromStringFunction (fromText)
                                              .withLabel (label);
    };
    auto pctAttr = [&] { return floatAttr (pctText, [] (const String& t) { return t.getFloatValue(); }, "%"); };

    l.add (std::make_unique<AudioParameterBool>   (pid (ParamID::on), "ON/OFF", false));
    l.add (std::make_unique<AudioParameterChoice> (pid (ParamID::beat), "Beat", beatNames, 5));
    l.add (std::make_unique<AudioParameterFloat>  (pid (ParamID::time), "Time", logRange (10.0f, 8000.0f), 242.0f,
                                                   floatAttr (msText, msValue, "ms")));
    l.add (std::make_unique<AudioParameterFloat>  (pid (ParamID::depth), "Level/Depth", NormalisableRange<float> (0.0f, 100.0f), 60.0f, pctAttr()));
    l.add (std::make_unique<AudioParameterBool>   (pid (ParamID::low), "Low", true));
    l.add (std::make_unique<AudioParameterBool>   (pid (ParamID::mid), "Mid", true));
    l.add (std::make_unique<AudioParameterBool>   (pid (ParamID::hi), "Hi", true));
    l.add (std::make_unique<AudioParameterBool>   (pid (ParamID::freeze), "Freeze", false));
    l.add (std::make_unique<AudioParameterFloat>  (pid (ParamID::glide), "Pitch speed", logRange (20.0f, 1500.0f), 180.0f,
                                                   floatAttr (msText, msValue, "ms")));
    l.add (std::make_unique<AudioParameterFloat>  (pid (ParamID::tail), "Tail", NormalisableRange<float> (60.0f, 99.5f, 0.5f), 93.0f, pctAttr()));
    l.add (std::make_unique<AudioParameterFloat>  (pid (ParamID::diffusion), "Diffusion", NormalisableRange<float> (0.0f, 100.0f), 50.0f, pctAttr()));
    l.add (std::make_unique<AudioParameterFloat>  (pid (ParamID::colour), "Colour", logRange (1200.0f, 16000.0f), 6466.0f,
                                                   floatAttr (hzText, hzValue, "kHz")));
    l.add (std::make_unique<AudioParameterFloat>  (pid (ParamID::width), "Width", NormalisableRange<float> (0.0f, 100.0f), 30.0f, pctAttr()));
    l.add (std::make_unique<AudioParameterFloat>  (pid (ParamID::volume), "Volume", NormalisableRange<float> (0.0f, 120.0f), 85.0f, pctAttr()));
    return l;
}

SpiralProcessor::SpiralProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SpiralState", createLayout())
{
    auto r = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    raw = { r (ParamID::beat), r (ParamID::time), r (ParamID::depth),
            r (ParamID::low), r (ParamID::mid), r (ParamID::hi),
            r (ParamID::on), r (ParamID::freeze),
            r (ParamID::glide), r (ParamID::tail), r (ParamID::diffusion),
            r (ParamID::colour), r (ParamID::width), r (ParamID::volume) };
}

bool SpiralProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    if (in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono()) return false;
    return ! (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono());
}

spiral::Params SpiralProcessor::readParams() const
{
    spiral::Params p;
    p.timeMs    = (float) beatToMs (juce::roundToInt (raw.beat->load()), lastBpm, raw.time->load());
    p.depth     = raw.depth->load() / 100.0f;
    p.bands[0]  = raw.low->load() > 0.5f;
    p.bands[1]  = raw.mid->load() > 0.5f;
    p.bands[2]  = raw.hi->load() > 0.5f;
    p.on        = raw.on->load() > 0.5f;
    p.freeze    = raw.freeze->load() > 0.5f;
    p.glideMs   = raw.glide->load();
    p.fbMax     = raw.tail->load() / 100.0f;
    p.diffusion = raw.diffusion->load() / 100.0f;
    p.colourHz  = raw.colour->load();
    p.width     = raw.width->load() / 100.0f;
    p.volume    = raw.volume->load() / 100.0f;
    return p;
}

void SpiralProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    scratch.setSize (3, juce::jmax (512, samplesPerBlock));
    dsp.setParams (readParams());
    dsp.prepare (sampleRate);
}

void SpiralProcessor::reset()
{
    dsp.reset();
}

void SpiralProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 1.0 && *bpm < 1000.0)
                    lastBpm = *bpm;
    hostBpm.store (lastBpm, std::memory_order_relaxed);

    dsp.setParams (readParams());

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    if (numIn == 0 || numOut == 0) { buffer.clear(); return; }

    for (int start = 0; start < n; start += scratch.getNumSamples())
    {
        const int len = juce::jmin (scratch.getNumSamples(), n - start);
        // Copy the input first: the DSP must never read a sample it has already overwritten.
        scratch.copyFrom (0, 0, buffer, 0, start, len);
        scratch.copyFrom (1, 0, buffer, numIn > 1 ? 1 : 0, start, len);

        float* outL = buffer.getWritePointer (0, start);
        float* outR = numOut > 1 ? buffer.getWritePointer (1, start) : scratch.getWritePointer (2);
        dsp.process (scratch.getReadPointer (0), scratch.getReadPointer (1), outL, outR, len);
    }

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);
}

void SpiralProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SpiralProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SpiralProcessor::createEditor()
{
    return new SpiralEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SpiralProcessor();
}
