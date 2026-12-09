#include "Widgets.h"
#include <BinaryData.h>

namespace spiral::ui
{

//==============================================================================
static juce::Typeface::Ptr loadFont (const char* originalName)
{
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const char* res = BinaryData::namedResourceList[i];
        if (juce::String (BinaryData::getNamedResourceOriginalFilename (res)) == originalName)
        {
            int size = 0;
            if (auto* data = BinaryData::getNamedResource (res, size))
                return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
        }
    }
    jassertfalse;
    return {};
}

Fonts::Fonts()
    : michroma (loadFont ("Michroma-Regular.ttf")),
      regular  (loadFont ("Manrope-Regular.ttf")),
      semibold (loadFont ("Manrope-SemiBold.ttf")),
      bold     (loadFont ("Manrope-Bold.ttf"))
{
}

juce::Font Fonts::display (float h) const
{
    return michroma != nullptr ? juce::Font (juce::FontOptions (michroma).withHeight (h)) : juce::Font (juce::FontOptions (h));
}

juce::Font Fonts::text (float h, int weight) const
{
    auto tf = weight >= 700 ? bold : weight >= 600 ? semibold : regular;
    return tf != nullptr ? juce::Font (juce::FontOptions (tf).withHeight (h)) : juce::Font (juce::FontOptions (h));
}

//==============================================================================
juce::Font SpiralLook::text (float h, int weight) const
{
    if (current->sketch)
        return juce::Font (juce::FontOptions ("Arial", h, weight >= 600 ? juce::Font::bold : juce::Font::plain));
    return fontsPtr->text (h, weight);
}

juce::Font SpiralLook::display (float h) const
{
    if (current->sketch)
        return juce::Font (juce::FontOptions ("Arial", h * 1.05f, juce::Font::plain));
    return fontsPtr->display (h);
}

SpiralLook::SpiralLook()
{
    if (auto tf = fontsPtr->manropeRegular()) setDefaultSansSerifTypeface (tf);
    setTheme (0);
}

void SpiralLook::setTheme (int index)
{
    current = &theme (index);
    const auto& c = *current;
    if (c.sketch) { setDefaultSansSerifTypeface ({}); setDefaultSansSerifTypefaceName ("Arial"); }
    else if (auto tf = fontsPtr->manropeRegular()) setDefaultSansSerifTypeface (tf);
    setColourScheme ({ c.bg, c.panel, c.panel, c.edge, c.ink, c.edge, c.ink, c.accent, c.ink });
    setColour (juce::Slider::textBoxTextColourId, c.accent);
    setColour (juce::Slider::textBoxOutlineColourId, c.edge);
    setColour (juce::Slider::textBoxBackgroundColourId, c.valueBg);
    setColour (juce::Slider::textBoxHighlightColourId, c.accent.withAlpha (0.35f));
    setColour (juce::Label::textColourId, c.ink);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textWhenEditingColourId, c.ink);
    setColour (juce::Label::backgroundWhenEditingColourId, c.valueBg);
    setColour (juce::Label::outlineWhenEditingColourId, c.accent);
    setColour (juce::TextEditor::backgroundColourId, c.valueBg);
    setColour (juce::TextEditor::textColourId, c.ink);
    setColour (juce::TextEditor::highlightColourId, c.accent.withAlpha (0.35f));
    setColour (juce::TextEditor::highlightedTextColourId, c.ink);
    setColour (juce::TextEditor::focusedOutlineColourId, c.accent);
    setColour (juce::TextEditor::outlineColourId, c.edge);
    setColour (juce::CaretComponent::caretColourId, c.accent);
    setColour (juce::TextButton::buttonColourId, c.panel2);
    setColour (juce::TextButton::textColourOffId, c.ink);
    setColour (juce::PopupMenu::backgroundColourId, c.panel);
    setColour (juce::PopupMenu::textColourId, c.ink);
    setColour (juce::PopupMenu::headerTextColourId, c.dim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, c.accent);
    setColour (juce::PopupMenu::highlightedTextColourId, c.accentInk);
    setColour (juce::TooltipWindow::backgroundColourId, c.panel2);
    setColour (juce::TooltipWindow::textColourId, c.ink);
    setColour (juce::TooltipWindow::outlineColourId, c.edge);
}

void SpiralLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                   float start, float end, juce::Slider&)
{
    const auto& c = *current;
    const auto r = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float size = juce::jmin (r.getWidth(), r.getHeight());
    const auto ctr = r.getCentre();
    const float s = size / 100.0f;                      // the design draws knobs in a 100 x 100 box
    const float a = start + pos * (end - start);

    if (c.sketch)
    {
        // a plain circle with a line, like a pencil sketch
        const auto circle = juce::Rectangle<float> (84 * s, 84 * s).withCentre (ctr);
        g.setColour (c.knobBody);
        g.fillEllipse (circle);
        g.setColour (c.knobCapEdge);
        g.drawEllipse (circle, juce::jmax (1.0f, 1.2f * s));
        g.drawLine (ctr.x, ctr.y, ctr.x + std::sin (a) * 36 * s, ctr.y - std::cos (a) * 36 * s, juce::jmax (1.5f, 2.5f * s));
        return;
    }

    g.setColour (c.knobBody);
    g.fillEllipse (juce::Rectangle<float> (80 * s, 80 * s).withCentre (ctr));
    g.setColour (c.knobCapEdge.withAlpha (0.6f));
    g.drawEllipse (juce::Rectangle<float> (80 * s, 80 * s).withCentre (ctr), 2 * s);

    juce::Path track, arc;
    track.addCentredArc (ctr.x, ctr.y, 44 * s, 44 * s, 0.0f, start, end, true);
    arc.addCentredArc (ctr.x, ctr.y, 44 * s, 44 * s, 0.0f, start, juce::jmax (start + 0.001f, a), true);
    const juce::PathStrokeType stroke (7 * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (c.knobTrack); g.strokePath (track, stroke);
    g.setColour (c.accent);    g.strokePath (arc, stroke);

    g.setColour (c.knobCap);
    g.fillEllipse (juce::Rectangle<float> (56 * s, 56 * s).withCentre (ctr));
    g.setColour (c.knobCapEdge);
    g.drawEllipse (juce::Rectangle<float> (56 * s, 56 * s).withCentre (ctr), juce::jmax (1.0f, s));
    g.setColour (c.knobPointer);
    g.drawLine (ctr.x, ctr.y, ctr.x + std::sin (a) * 24 * s, ctr.y - std::cos (a) * 24 * s, 4 * s);
}

juce::Label* SpiralLook::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setJustificationType (juce::Justification::centred);
    l->setTooltip ("Click and type an exact value");
    l->setMouseCursor (juce::MouseCursor::IBeamCursor);
    return l;
}

juce::Font SpiralLook::getLabelFont (juce::Label& l)
{
    if (dynamic_cast<juce::Slider*> (l.getParentComponent()) != nullptr)
        return display (juce::jlimit (9.0f, 14.0f, l.getHeight() * 0.46f));
    return LookAndFeel_V4::getLabelFont (l);
}

void SpiralLook::drawLabel (juce::Graphics& g, juce::Label& l)
{
    if (dynamic_cast<juce::Slider*> (l.getParentComponent()) != nullptr && ! l.isBeingEdited())
    {
        auto r = l.getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (current->valueBg);
        g.fillRoundedRectangle (r, rad (5.0f));
        g.setColour (current->edge);
        g.drawRoundedRectangle (r, rad (5.0f), 1.0f);
        g.setColour (current->accent);
        g.setFont (getLabelFont (l));
        g.drawFittedText (l.getText(), l.getLocalBounds().reduced (3, 0), juce::Justification::centred, 1, 0.8f);
        return;
    }
    LookAndFeel_V4::drawLabel (g, l);
}

void SpiralLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? base.brighter (0.1f) : base);
    g.fillRoundedRectangle (r, rad (7.0f));
    g.setColour (over ? current->edgeHover : current->edge);
    g.drawRoundedRectangle (r, rad (7.0f), 1.0f);
}

juce::Font SpiralLook::getTextButtonFont (juce::TextButton&, int h)
{
    return text (juce::jmin (14.0f, h * 0.44f), 600);
}

juce::Font SpiralLook::getPopupMenuFont()
{
    return text (15.0f, 600);
}

//==============================================================================
void Pill::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto& look = lookOf (*this);
    const auto& c = look.t();
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();

    juce::Colour fill = c.panel2, textCol = c.ink, outline = over ? c.edgeHover : c.edge;
    if (on && style != Style::plain)
    {
        if (style == Style::onOff)       { fill = blinkPhase ? c.onColour : c.onColour.darker (0.3f); textCol = c.onInk; }
        else if (style == Style::freeze) { fill = c.freeze; textCol = c.freezeInk; }
        else                             { fill = c.accent; textCol = c.accentInk; }
        outline = fill;
    }
    if (down) fill = fill.brighter (0.08f);
    if (! isEnabled()) textCol = c.dim.withAlpha (0.6f);

    const float rad = look.rad (style == Style::onOff ? 12.0f : 8.0f);
    juce::Path p;
    const bool left = style == Style::segmentLeft, right = style == Style::segmentRight;
    p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), rad, rad,
                           ! right, ! left, ! right, ! left);
    g.setColour (fill);
    g.fillPath (p);
    g.setColour (outline);
    g.strokePath (p, juce::PathStrokeType (1.0f));

    g.setColour (textCol);
    g.setFont (displayFont ? (look.sketch() ? look.text (fontHeight, 700) : look.display (fontHeight)) : look.text (fontHeight, 700));
    g.drawFittedText (getButtonText(), getLocalBounds().reduced (4, 0), juce::Justification::centred, 2, 0.8f);
}

//==============================================================================
Knob::Knob (const juce::String& n) : name (n)
{
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (180);
    slider.setVelocityModeParameters (1.0, 1, 0.0, false, juce::ModifierKeys::shiftModifier);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 22);
    addAndMakeVisible (slider);
}

void Knob::setBox (Box b, int size)
{
    box = b; knobSize = size;
    resized();
}

void Knob::resized()
{
    auto r = getLocalBounds();
    if (box == Box::beside)
    {
        // [knob] [value box], name above
        r.removeFromTop (16);
        const int boxW = juce::jlimit (56, 80, r.getWidth() - knobSize - 6);
        slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, boxW, 24);
        slider.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), knobSize + boxW + 6), juce::jmin (r.getHeight(), knobSize)));
    }
    else
    {
        // knob, value box, name below
        r.removeFromBottom (16);
        const int boxH = knobSize >= 70 ? 24 : 20;
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jlimit (50, 96, r.getWidth() - 4), boxH);
        slider.setBounds (r.withSizeKeepingCentre (r.getWidth(), juce::jmin (r.getHeight(), knobSize + boxH + 2)));
    }
}

void Knob::paint (juce::Graphics& g)
{
    auto& look = lookOf (*this);
    g.setColour (look.t().dim);
    g.setFont (look.text (12.5f, 600));
    if (box == Box::beside)
        g.drawText (name, getLocalBounds().removeFromTop (16), juce::Justification::centredLeft);
    else
        g.drawText (name, getLocalBounds().removeFromBottom (16), juce::Justification::centred);
}

//==============================================================================
namespace
{
    const char* padLabels[XPad::numPads] = { "RES", "1/16", "1/8", "1/4", "1/2", "3/4", "1", "2", "4", "8" };
}

XPadStrip::XPadStrip (SpiralProcessor& p)
    : proc (p), pos (p.apvts.getParameter (ParamID::xpadPos)), touch (p.apvts.getParameter (ParamID::xpadTouch))
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip ("FX off: touch = Spiral while held, lift = release. Press ON/OFF while holding to latch.");
}

void XPadStrip::setPos (const juce::MouseEvent& e)
{
    pos->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (float) e.x / (float) juce::jmax (1, getWidth())));
}

void XPadStrip::mouseDown (const juce::MouseEvent& e)
{
    pos->beginChangeGesture();
    setPos (e);
    touch->beginChangeGesture();
    touch->setValueNotifyingHost (1.0f);
}

void XPadStrip::mouseDrag (const juce::MouseEvent& e) { setPos (e); }

void XPadStrip::mouseUp (const juce::MouseEvent&)
{
    touch->setValueNotifyingHost (0.0f);
    touch->endChangeGesture();
    pos->endChangeGesture();
}

void XPadStrip::refreshIfChanged()
{
    const auto st = juce::String (proc.activePad.load()) + "|" + juce::String (touch->getValue()) + "|" + juce::String (pos->getValue())
                  + "|" + juce::String (proc.apvts.getRawParameterValue (ParamID::padLayout)->load()) + "|" + juce::String (proc.hostBpm.load(), 2);
    if (st != lastState) { lastState = st; repaint(); }
}

void XPadStrip::paint (juce::Graphics& g)
{
    auto& look = lookOf (*this);
    const auto& c = look.t();
    const auto r = getLocalBounds().toFloat();
    const bool down = touch->getValue() > 0.5f;
    const bool smooth = proc.apvts.getRawParameterValue (ParamID::padLayout)->load() > 0.5f;
    const int lit = proc.activePad.load();

    juce::Path clip; clip.addRoundedRectangle (r, look.rad (10.0f));
    g.setColour (c.padBg);
    g.fillPath (clip);

    double p[XPad::numPads];
    XPad::positions (smooth, proc.hostBpm.load(), p);

    g.saveState();
    g.reduceClipRegion (clip);
    g.setFont (look.sketch() ? look.text (labelHeight + 2.0f) : look.display (labelHeight));
    const float w = r.getWidth();
    for (int j = 0; j < XPad::numPads; ++j)
    {
        const bool on = j == lit;
        if (! smooth)
        {
            const auto cell = juce::Rectangle<float> (w * j / 10.0f, 0, w / 10.0f, r.getHeight());
            if (on) { g.setColour (c.accent); g.fillRect (cell); }
            if (j > 0) { g.setColour (c.padLine); g.fillRect (cell.getX(), 0.0f, 1.0f, r.getHeight()); }
            g.setColour (on ? c.accentInk : (j == 0 ? c.accent : c.dim));
            g.drawFittedText (padLabels[j], cell.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
        else
        {
            const float x = (float) p[j] * w;
            const float tick = on ? 20.0f : 12.0f, tw = on ? 2.0f : 1.0f;
            g.setColour (on ? c.accent : c.edgeHover);
            g.fillRect (x - tw / 2, 0.0f, tw, tick);
            g.fillRect (x - tw / 2, r.getHeight() - tick, tw, tick);
            g.setColour (on || j == 0 ? c.accent : c.dim);
            g.drawText (padLabels[j], juce::Rectangle<float> (x - 26, 0, 52, r.getHeight()), juce::Justification::centred);
        }
    }
    if (down)
    {
        const float x = pos->getValue() * w;
        const auto cur = juce::Rectangle<float> (x - 8, 6, 16, r.getHeight() - 12);
        g.setColour (c.accent.withAlpha (0.35f)); g.fillRoundedRectangle (cur.expanded (8, 4), look.rad (12.0f));
        g.setColour (c.accent.interpolatedWith (juce::Colours::white, 0.75f)); g.fillRoundedRectangle (cur, look.rad (8.0f));
    }
    g.restoreState();
    g.setColour (down ? c.accent : c.edge);
    g.drawRoundedRectangle (r.reduced (0.5f), look.rad (10.0f), down ? 1.5f : 1.0f);
}

//==============================================================================
BeatBox::BeatBox()
    : left (juce::String::fromUTF8 ("\xe2\x97\x80"), Pill::Style::plain),
      right (juce::String::fromUTF8 ("\xe2\x96\xb6"), Pill::Style::plain)
{
    left.setTooltip ("Shorter beat");
    right.setTooltip ("Longer beat");
    left.fontHeight = right.fontHeight = 13.0f;
    addAndMakeVisible (left);
    addAndMakeVisible (right);
}

void BeatBox::resized()
{
    auto r = getLocalBounds();
    if (stacked)
    {
        display = r.removeFromTop (r.getHeight() * 46 / 88);
        r.removeFromTop (6);
        left.setBounds (r.removeFromLeft ((r.getWidth() - 6) / 2));
        r.removeFromLeft (6);
        right.setBounds (r);
    }
    else
    {
        const int bw = juce::jmin (44, r.getWidth() / 4);
        left.setBounds (r.removeFromLeft (bw));
        right.setBounds (r.removeFromRight (bw));
        display = r.reduced (6, 0);
    }
}

void BeatBox::paint (juce::Graphics& g)
{
    auto& look = lookOf (*this);
    const auto& c = look.t();
    auto d = display.toFloat().reduced (0.5f);
    g.setColour (c.sketch ? c.valueBg : c.screen);
    g.fillRoundedRectangle (d, look.rad (8.0f));
    g.setColour (c.edge);
    g.drawRoundedRectangle (d, look.rad (8.0f), 1.0f);
    g.setColour (c.accent);
    g.setFont (look.sketch() ? look.text (fontHeight * 0.9f) : look.display (fontHeight));
    g.drawText (text, display, juce::Justification::centred);
}

//==============================================================================
Vortex::Vortex (SpiralProcessor& p) : proc (p)
{
    setOpaque (false);
    lastTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (60);
}

void Vortex::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double dt = juce::jlimit (0.0, 0.05, (now - lastTime) / 1000.0);
    lastTime = now;

    const auto& m = proc.meter();
    const bool frozen = param (ParamID::freeze) > 0.5f;
    const bool on = proc.effectOn.load();
    const double depth = param (ParamID::depth) / 100.0, fbMax = param (ParamID::tail) / 100.0;

    visMs += (m.ms.load() - visMs) * 0.3;
    const double rate = m.rate.load();
    if (std::isfinite (rate)) visRate += (rate - visRate) * 0.25;
    visLvl += (juce::jmin (1.0, m.level.load() * 4.0) - visLvl) * 0.12;
    const double wetT = frozen ? 1.0 : juce::jmin (1.0, depth * 1.4);
    visWet += (wetT - visWet) * 0.2;
    double st = 12.0 * std::log2 (juce::jmax (0.25, visRate));
    const double ms = juce::jmax (10.0, visMs);
    const double fb = frozen ? 1.0 : 0.2 + (fbMax - 0.2) * std::sqrt (depth);

    // The delay line turns once per period: a new echo is born each turn while sound goes in.
    phase += dt * 1000.0 / ms;
    const bool playing = m.input.load() > 0.0003f;
    const bool eff = on && ! frozen && playing;
    const double every = juce::jmax (1.0, std::ceil (35.0 / ms));
    if (phase - lastSpawn >= every)
    {
        lastSpawn = std::floor (phase);
        if (eff) echoes.push_back ({ lastSpawn, 0.35 + 0.65 * juce::jmin (1.0, visLvl * 1.5 + 0.2) });
    }

    // Freeze: echoes keep their place and level, the loop only loses a little each turn;
    // when Freeze ends they pick up from there and decay normally.
    for (int i = (int) echoes.size() - 1; i >= 0; --i)
    {
        auto& e = echoes[(size_t) i];
        if (frozen)
        {
            if (! e.frozen) { e.rf = phase - e.p0; e.af = e.amp; e.frozen = true; }
            e.r = e.rf; e.af *= 1.0 - dt * 0.03; e.amp = e.af;
        }
        else
        {
            if (e.frozen)
            {
                e.p0 = phase - e.rf;
                e.a0 = e.af / juce::jmax (1e-6, std::pow (fb, e.rf) * visWet);
                e.frozen = false;
            }
            e.r = phase - e.p0;
            e.amp = e.a0 * std::pow (fb, e.r) * visWet;
        }
        if (e.amp < 0.01 || e.r > 160) echoes.erase (echoes.begin() + i);
    }
    while (echoes.size() > 90) echoes.erase (echoes.begin());

    // Time sets the spin, pitch pushes it faster or backwards.
    spin += dt * (1.2 * juce::jmin (4.0, 242.0 / ms) + st * 0.25);

    // readouts
    const int pad = proc.activePad.load();
    const double target = proc.activeMs.load();
    static const char* labels[XPad::numPads] = { "RES", "1/16", "1/8", "1/4", "1/2", "3/4", "1", "2", "4", "8" };
    beatText = pad >= 0 ? juce::String (labels[pad]) : (std::abs (target - 10.0) < 0.5 ? juce::String ("RES") : juce::String::fromUTF8 ("\xe2\x80\x94"));
    msText = juce::String (juce::roundToInt (visMs));
    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    const juce::String state = frozen ? "FREEZE" : on ? "FX on" : (! echoes.empty() ? juce::String::fromUTF8 ("release\xe2\x80\xa6") : "FX off");
    if (std::abs (st) < 0.05) st = 0.0;
    status = "pitch " + juce::String (st >= 0 ? "+" : "") + juce::String (st, 1) + " st" + dot + state + dot + juce::String ((int) echoes.size()) + " echoes";

    // Nothing moves on an idle screen: skip the repaint (saves CPU when the effect is off).
    const auto signature = beatText + msText + status + juce::String (param (ParamID::width)) + juce::String (param (ParamID::mid));
    if (! echoes.empty() || signature != lastSignature)
    {
        lastSignature = signature;
        repaint();
    }
}

void Vortex::paint (juce::Graphics& g)
{
    auto& look = lookOf (*this);
    const auto& c = look.t();
    // The screen keeps its LED look in every theme (yellow on black in the sketch look).
    const auto acc  = c.sketch ? juce::Colour (0xffffd400) : c.accent;
    const auto soft = c.sketch ? juce::Colour (0xffc9a93a) : c.accentSoft;
    const auto bounds = getLocalBounds().toFloat();
    juce::Path clip; clip.addRoundedRectangle (bounds, look.rad (12.0f));

    g.setColour (c.screen);
    g.fillPath (clip);
    g.saveState();
    g.reduceClipRegion (clip);

    const bool frozen = param (ParamID::freeze) > 0.5f;
    const bool on = proc.effectOn.load();
    const double width = param (ParamID::width) / 100.0, diff = param (ParamID::diffusion) / 100.0;
    const double tone = std::log (param (ParamID::colour) / 1200.0) / std::log (16000.0 / 1200.0);
    const bool bands[3] = { param (ParamID::low) > 0.5f, param (ParamID::mid) > 0.5f, param (ParamID::hi) > 0.5f };

    const float W = bounds.getWidth(), H = bounds.getHeight();
    const double ms = juce::jmax (10.0, visMs);
    const float cx = W / 2, cy = H * (compact ? 0.54f : 0.56f), R = juce::jmin (W, H) * 0.5f;
    const double zg = 0.21 * std::pow (ms / 242.0, 0.4), wide = 1.0 + 0.4 * width;
    const int nd = juce::roundToInt (diff * 3.0);

    const auto hotCol = acc.interpolatedWith (juce::Colours::white, 0.8f);
    const auto iceCol = juce::Colour (200, 235, 255);
    auto col = [&] (double al, bool hot) { return (hot ? hotCol : frozen ? iceCol : acc).withAlpha ((float) juce::jlimit (0.0, 1.0, al)); };
    auto ell = [&] (double x, double y, double rx, double ry, double lw, juce::Colour s, double rot)
    {
        if (rx < 0.3 || ry < 0.3) return;
        juce::Path p;
        p.addEllipse ((float) (x - std::abs (rx)), (float) (y - std::abs (ry)), (float) (2 * std::abs (rx)), (float) (2 * std::abs (ry)));
        if (std::abs (rot) > 1.0e-9) p.applyTransform (juce::AffineTransform::rotation ((float) rot, (float) x, (float) y));
        g.setColour (s);
        g.strokePath (p, juce::PathStrokeType ((float) lw));
    };

    // guide: faint rings of the vortex, visible even in silence
    for (int k = 1; k <= 6; ++k)
    {
        const double rr = R * k / 6.5;
        ell (cx, cy, rr * wide, rr * 0.8, 1.0, acc.withAlpha (0.07f), 0.0);
    }

    for (const auto& e : echoes)
    {
        const double p = 1.0 / (1.0 + (e.r + 0.3) * zg);
        if (p < 0.04) continue;
        const double th = spin - e.r * 0.55, rr = R * (1 - p) * 0.9 + R * 0.06;
        const double x = cx + std::cos (th) * rr * wide, y = cy + std::sin (th) * rr * 0.8;
        const double sz = R * 0.6 * p, tilt = std::abs (std::cos (e.r * 0.4 + spin * 0.3));
        // Colour: every turn goes through the loop filter, far echoes get darker
        const double dk = juce::jmax (0.12, 1.0 - (1.0 - tone) * e.r * 0.07);
        const double al = juce::jmin (1.0, e.amp * 2.6) * dk;
        const bool hot = on && ! frozen && e.r < 1;
        // Diffusion: each echo smears into close copies
        if (bands[1])
            for (int j = 0; j <= nd; ++j)
            {
                const double k = 1 + j * 0.12;
                ell (x, y, sz * k, sz * (0.18 + 0.8 * tilt) * k,
                     j ? 0.6 : (0.8 + 4.2 * e.amp) * juce::jmax (0.4, p),
                     col (j ? al * 0.4 / j : al, hot && ! j), th + juce::MathConstants<double>::halfPi);
            }
        if (bands[0]) ell (cx, cy, (rr + sz) * wide, (rr + sz) * 0.8, 0.6, col (al * 0.18, false), 0.0);
        if (bands[2])
        {
            const double rad = 1.2 + 2 * e.amp;
            g.setColour (col (al, false));
            g.fillEllipse ((float) (x - rad), (float) (y - rad), (float) (2 * rad), (float) (2 * rad));
        }
    }
    g.restoreState();

    // LED readouts
    auto area = getLocalBounds().reduced (16, 12);
    if (! compact)
    {
        const float big = juce::jlimit (26.0f, 40.0f, W / 11.0f);
        auto top = area.removeFromTop ((int) big + 22);
        g.setColour (acc);
        g.setFont (look.fonts().display (big));
        g.drawText (beatText, top.withHeight ((int) big + 4), juce::Justification::topLeft);
        g.drawText (msText, top.withHeight ((int) big + 4), juce::Justification::topRight);
        g.setColour (soft);
        g.setFont (look.fonts().display (11.5f));
        g.drawText ("beat", top.withTrimmedTop ((int) big + 6), juce::Justification::topLeft);
        g.drawText ("ms", top.withTrimmedTop ((int) big + 6), juce::Justification::topRight);
        g.setColour (juce::Colour (0xffa0a5ad));
        g.setFont (look.fonts().display (10.5f));
        g.drawText (status, area.removeFromBottom (16), juce::Justification::bottomLeft);
    }
    else
    {
        auto top = area.removeFromTop (34);
        g.setColour (acc);
        g.setFont (look.fonts().display (28.0f));
        const int msW = (int) juce::GlyphArrangement::getStringWidth (look.fonts().display (28.0f), msText) + 4;
        g.drawText (msText, top.removeFromLeft (msW), juce::Justification::centredLeft);
        g.setColour (soft);
        g.setFont (look.fonts().display (11.5f));
        g.drawText (" ms", top.removeFromLeft (40).withTrimmedTop (8), juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xffa0a5ad));
        g.setFont (look.fonts().display (10.5f));
        g.drawText (beatText + " beat" + juce::String::fromUTF8 (" \xc2\xb7 ") + status, top, juce::Justification::centredRight);
    }
}

} // namespace spiral::ui
