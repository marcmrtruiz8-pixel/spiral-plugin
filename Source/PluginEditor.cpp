#include "PluginEditor.h"

namespace
{
    const juce::Colour bg     { 0xff0b0c0e };
    const juce::Colour panel  { 0xff16181c };
    const juce::Colour edge   { 0xff2c3037 };
    const juce::Colour ink    { 0xffefede8 };
    const juce::Colour dim    { 0xffa0a5ad };
    const juce::Colour led    { 0xffffd400 };
    constexpr int headerH = 56;
}

SpiralEditor::SpiralEditor (SpiralProcessor& p)
    : AudioProcessorEditor (p), proc (p), generic (p)
{
    lnf.setColourScheme ({ bg, panel, panel, edge, ink, edge, ink, led, ink });
    lnf.setColour (juce::Slider::thumbColourId, led);
    lnf.setColour (juce::Slider::trackColourId, led.withAlpha (0.6f));
    lnf.setColour (juce::ToggleButton::tickColourId, led);
    setLookAndFeel (&lnf);
    generic.setLookAndFeel (&lnf);

    addAndMakeVisible (generic);
    setResizable (true, true);
    setResizeLimits (420, 360, 1200, 1100);
    setSize (560, headerH + juce::jmax (300, generic.getHeight()));
    startTimerHz (15);
}

SpiralEditor::~SpiralEditor()
{
    generic.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void SpiralEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto h = getLocalBounds().removeFromTop (headerH).reduced (16, 8);
    g.setColour (led);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("SPIRAL", h.removeFromLeft (150), juce::Justification::centredLeft);
    g.setColour (dim);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (status, h, juce::Justification::centredRight);
    g.setColour (edge);
    g.drawHorizontalLine (headerH - 1, 0.0f, (float) getWidth());
}

void SpiralEditor::resized()
{
    generic.setBounds (getLocalBounds().withTrimmedTop (headerH));
}

void SpiralEditor::timerCallback()
{
    const auto& m = proc.meter();
    const double ms = m.ms.load();
    const double rate = juce::jmax (0.25, (double) m.rate.load());
    const double st = 12.0 * std::log2 (rate);
    auto s = juce::String (proc.hostBpm.load(), 1) + " BPM (Ableton)   ·   "
           + juce::String (juce::roundToInt (ms)) + " ms   ·   pitch "
           + (st >= 0 ? "+" : "") + juce::String (st, 1) + " st";
    if (s != status) { status = s; repaint (0, 0, getWidth(), headerH); }
}
