#include "PluginEditor.h"

namespace
{
    const juce::Colour bg     { 0xff0b0c0e };
    const juce::Colour panel  { 0xff16181c };
    const juce::Colour panel2 { 0xff1e2126 };
    const juce::Colour edge   { 0xff2c3037 };
    const juce::Colour ink    { 0xffefede8 };
    const juce::Colour dim    { 0xffa0a5ad };
    const juce::Colour led    { 0xffffd400 };
    const juce::Colour ledInk { 0xff1f1a00 };
    const juce::Colour red    { 0xffd42a20 };
    const juce::Colour ice    { 0xffe9f4ff };

    const char* padLabels[spiral::XPad::numPads] = { "RES", "1/16", "1/8", "1/4", "1/2", "3/4", "1", "2", "4", "8" };

    juce::String beatLabel (int pad, double ms)
    {
        if (pad >= 0) return padLabels[pad];
        return std::abs (ms - 10.0) < 0.5 ? "RES" : juce::String::fromUTF8 ("\xe2\x80\x94");
    }

    juce::String formatMs (double v)
    {
        return v < 1000.0 ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0, 2) + " s";
    }

    juce::Font uiFont (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
}

//==============================================================================
SpiralLook::SpiralLook()
{
    setColourScheme ({ bg, panel, panel, edge, ink, edge, ink, led, ink });
    setColour (juce::Slider::thumbColourId, led);
    setColour (juce::Slider::trackColourId, led.withAlpha (0.75f));
    setColour (juce::Slider::backgroundColourId, panel2);
    setColour (juce::Slider::textBoxTextColourId, led);
    setColour (juce::Slider::textBoxOutlineColourId, edge);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0a0a0b));
    setColour (juce::TextEditor::textColourId, led);
    setColour (juce::TextEditor::highlightColourId, led.withAlpha (0.35f));
    setColour (juce::TextEditor::highlightedTextColourId, ink);
    setColour (juce::TextEditor::focusedOutlineColourId, led);
    setColour (juce::CaretComponent::caretColourId, led);
    setColour (juce::TooltipWindow::backgroundColourId, panel2);
    setColour (juce::TooltipWindow::textColourId, ink);
    setColour (juce::TooltipWindow::outlineColourId, edge);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, ink);
    setColour (juce::TextButton::buttonColourId, panel2);
    setColour (juce::TextButton::buttonOnColourId, led);
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, ledInk);
}

void SpiralLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                   float start, float end, juce::Slider&)
{
    const auto r = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float size = juce::jmin (r.getWidth(), r.getHeight());
    const auto c = r.getCentre();
    const float rad = size * 0.5f - 4.0f;
    const float a = start + pos * (end - start);

    g.setColour (juce::Colour (0xff0c0d0f));
    g.fillEllipse (juce::Rectangle<float> (size - 8.0f, size - 8.0f).withCentre (c));

    juce::Path track, arc;
    track.addCentredArc (c.x, c.y, rad, rad, 0.0f, start, end, true);
    arc.addCentredArc (c.x, c.y, rad, rad, 0.0f, start, a, true);
    const juce::PathStrokeType stroke (size * 0.07f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (juce::Colour (0xff2a2d33)); g.strokePath (track, stroke);
    g.setColour (led);                       g.strokePath (arc, stroke);

    const float cap = rad * 0.62f;
    g.setColour (juce::Colour (0xff25282e));
    g.fillEllipse (juce::Rectangle<float> (cap * 2, cap * 2).withCentre (c));
    g.setColour (juce::Colour (0xff3a3f47));
    g.drawEllipse (juce::Rectangle<float> (cap * 2, cap * 2).withCentre (c), 1.0f);
    g.setColour (ink);
    g.drawLine (c.x, c.y, c.x + std::sin (a) * cap * 0.9f, c.y - std::cos (a) * cap * 0.9f, size * 0.045f);
}

void SpiralLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base,
                                       bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = base;
    if (down) fill = fill.brighter (0.15f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (highlighted ? juce::Colour (0xff4a505a) : edge);
    if (b.getToggleState()) g.setColour (fill);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
}

juce::Font SpiralLook::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return uiFont (juce::jmin (16.0f, buttonHeight * 0.42f), true);
}

//==============================================================================
XPadStrip::XPadStrip (SpiralProcessor& p)
    : proc (p),
      pos (p.apvts.getParameter (ParamID::xpadPos)),
      touch (p.apvts.getParameter (ParamID::xpadTouch))
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void XPadStrip::setPos (const juce::MouseEvent& e)
{
    pos->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (float) e.x / (float) juce::jmax (1, getWidth())));
}

void XPadStrip::mouseDown (const juce::MouseEvent& e)
{
    pos->beginChangeGesture();
    setPos (e);                       // position first, so the first audio block already has it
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

void XPadStrip::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const bool down = touch->getValue() > 0.5f;
    const bool smooth = proc.apvts.getRawParameterValue (ParamID::padLayout)->load() > 0.5f;
    const int lit = proc.activePad.load();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0b0c0e), 0, 0, juce::Colour (0xff17191d), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 10.0f);

    double p[spiral::XPad::numPads];
    spiral::XPad::positions (smooth, proc.hostBpm.load(), p);

    g.saveState();
    juce::Path clip; clip.addRoundedRectangle (r, 10.0f);
    g.reduceClipRegion (clip);
    g.setFont (uiFont (13.0f, true));
    const float w = r.getWidth();
    for (int j = 0; j < spiral::XPad::numPads; ++j)
    {
        const bool on = j == lit;
        if (! smooth)
        {
            const auto cell = juce::Rectangle<float> (w * j / 10.0f, 0, w / 10.0f, r.getHeight());
            if (on) { g.setColour (led); g.fillRect (cell); }
            if (j > 0) { g.setColour (juce::Colour (0xff24272d)); g.drawVerticalLine ((int) cell.getX(), 0, r.getHeight()); }
            g.setColour (on ? ledInk : (j == 0 ? led : dim));
            g.drawText (padLabels[j], cell, juce::Justification::centred);
        }
        else
        {
            const float x = (float) p[j] * w;
            const float tick = on ? 20.0f : 12.0f;
            g.setColour (on ? led : juce::Colour (0xff4a505a));
            g.fillRect (x - (on ? 1.0f : 0.5f), 0.0f, on ? 2.0f : 1.0f, tick);
            g.fillRect (x - (on ? 1.0f : 0.5f), r.getHeight() - tick, on ? 2.0f : 1.0f, tick);
            g.setColour (on || j == 0 ? led : dim);
            g.drawText (padLabels[j], juce::Rectangle<float> (x - 24, 0, 48, r.getHeight()), juce::Justification::centred);
        }
    }
    if (down)
    {
        const float x = pos->getValue() * w;
        const auto cur = juce::Rectangle<float> (x - 8, 6, 16, r.getHeight() - 12);
        g.setColour (led.withAlpha (0.35f)); g.fillRoundedRectangle (cur.expanded (8, 4), 12.0f);
        g.setColour (juce::Colour (0xfffff6c2)); g.fillRoundedRectangle (cur, 8.0f);
    }
    g.restoreState();
    g.setColour (down ? led : edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, down ? 1.5f : 1.0f);
}

//==============================================================================
SpiralEditor::SpiralEditor (SpiralProcessor& p)
    : AudioProcessorEditor (p), proc (p), strip (p)
{
    setLookAndFeel (&look);

    addAndMakeVisible (strip);
    for (auto* b : { &beatLeft, &beatRight, &layoutEqual, &layoutSmooth, &snapButton, &onButton, &freezeButton })
        addAndMakeVisible (b);
    for (auto& b : bandButtons) addAndMakeVisible (b);

    beatLeft.onClick  = [this] { stepBeat (-1); };
    beatRight.onClick = [this] { stepBeat (+1); };
    layoutEqual.onClick  = [this] { proc.setParam (ParamID::padLayout, 0.0f); };
    layoutSmooth.onClick = [this] { proc.setParam (ParamID::padLayout, 1.0f); };
    layoutSmooth.setTooltip ("Pads at their true distance: same slide = same pitch change");
    snapButton.onClick = [this] { toggle (ParamID::snap); };
    const char* bandIds[3] = { ParamID::low, ParamID::mid, ParamID::hi };
    for (int i = 0; i < 3; ++i) bandButtons[i].onClick = [this, id = bandIds[i]] { toggle (id); };

    onButton.onClick = [this]
    {
        const bool nowOn = param (ParamID::on) < 0.5f;
        proc.setParam (ParamID::on, nowOn ? 1.0f : 0.0f);   // while holding the X-Pad: latches
        if (! nowOn) proc.setParam (ParamID::freeze, 0.0f);
    };
    freezeButton.onClick = [this]
    {
        const bool nowFrozen = param (ParamID::freeze) < 0.5f;
        if (nowFrozen) proc.setParam (ParamID::on, 1.0f);
        proc.setParam (ParamID::freeze, nowFrozen ? 1.0f : 0.0f);
    };

    // Knobs
    for (auto* k : { &timeKnob, &depthKnob })
    {
        k->setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k->setRotaryParameters (juce::MathConstants<float>::pi * 1.235f, juce::MathConstants<float>::pi * 2.765f, true);
        k->setTextBoxStyle (juce::Slider::TextBoxBelow, true, 110, 22);
        k->setMouseDragSensitivity (180);
        k->setVelocityModeParameters (1.0, 1, 0.0, false, juce::ModifierKeys::shiftModifier);
        addAndMakeVisible (k);
    }
    timeKnob.setNormalisableRange ({ 10.0, 8000.0,
        [] (double a, double b, double x) { return a * std::pow (b / a, x); },
        [] (double a, double b, double v) { return std::log (v / a) / std::log (b / a); } });
    timeKnob.textFromValueFunction = [] (double v) { return formatMs (v); };
    timeKnob.setValue (proc.activeMs.load(), juce::dontSendNotification);
    timeKnob.setDoubleClickReturnValue (true, 242.0);
    timeKnob.onDragStart = [this]
    {
        timeKnobToFree();
        timeDragging = true;
        proc.apvts.getParameter (ParamID::time)->beginChangeGesture();
    };
    timeKnob.onValueChange = [this]
    {
        timeKnobToFree();
        auto* t = proc.apvts.getParameter (ParamID::time);
        if (timeDragging) t->setValueNotifyingHost (t->convertTo0to1 ((float) timeKnob.getValue()));
        else              proc.setParam (ParamID::time, (float) timeKnob.getValue());
    };
    timeKnob.onDragEnd = [this]
    {
        timeDragging = false;
        proc.apvts.getParameter (ParamID::time)->endChangeGesture();
    };
    depthAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamID::depth, depthKnob);
    depthKnob.setDoubleClickReturnValue (true, 60.0);

    // Fine tuning
    const char* fineIds[6]   = { ParamID::glide, ParamID::tail, ParamID::diffusion, ParamID::colour, ParamID::width, ParamID::volume };
    const char* fineNames[6] = { "Pitch speed", "Tail", "Diffusion", "Colour", "Width", "Volume" };
    const double fineDefaults[6] = { 180.0, 93.0, 50.0, 6466.0, 30.0, 85.0 };
    const char* fineTips[6] = { "The longer it is, the slower and more pronounced the pitch slide when you change Time.",
                                "Maximum feedback: how long the spiral lasts after OFF.",
                                "0 = clean echoes, 100 = reverb-like wash.",
                                "Filter inside the loop: each pass gets darker.",
                                "Left/right offset of the echoes.",
                                "Output volume." };
    for (int i = 0; i < 6; ++i)
    {
        auto& f = fine[i];
        f.label.setText (fineNames[i], juce::dontSendNotification);
        f.label.setFont (uiFont (14.0f));
        f.label.setColour (juce::Label::textColourId, dim);
        f.label.setJustificationType (juce::Justification::centredLeft);
        f.slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        f.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.235f, juce::MathConstants<float>::pi * 2.765f, true);
        f.slider.setMouseDragSensitivity (180);
        f.slider.setVelocityModeParameters (1.0, 1, 0.0, false, juce::ModifierKeys::shiftModifier);
        // Box next to the knob: click it and type an exact value (e.g. 72, 72 %, 350 ms, 4.5 kHz).
        f.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 66, 26);
        f.slider.setTooltip (fineTips[i]);
        f.label.setTooltip (fineTips[i]);
        f.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, fineIds[i], f.slider);
        f.slider.setDoubleClickReturnValue (true, fineDefaults[i]);
        addAndMakeVisible (f.label);
        addAndMakeVisible (f.slider);
    }

    setSize (980, 612);
    timerCallback();
    startTimerHz (30);
}

SpiralEditor::~SpiralEditor()
{
    setLookAndFeel (nullptr);
}

float SpiralEditor::param (const char* id) const
{
    return proc.apvts.getRawParameterValue (id)->load();
}

void SpiralEditor::toggle (const char* id)
{
    proc.setParam (id, param (id) > 0.5f ? 0.0f : 1.0f);
}

void SpiralEditor::timeKnobToFree()
{
    // Turning Time switches Beat to manual, starting from the time you hear now.
    if (juce::roundToInt (param (ParamID::beat)) != spiral::XPad::beatFree)
    {
        proc.setParam (ParamID::time, (float) proc.activeMs.load());
        proc.setParam (ParamID::beat, (float) spiral::XPad::beatFree);
    }
}

void SpiralEditor::stepBeat (int dir)
{
    using spiral::XPad;
    const int cur = juce::roundToInt (param (ParamID::beat));
    int idx = cur;
    if (cur == XPad::beatFree)
    {
        // From a manual time: jump to the nearest beat first (as in the prototype).
        const double ms = proc.activeMs.load(), bpm = proc.hostBpm.load();
        idx = 1;
        for (int b = 1; b < XPad::numBeatChoices; ++b)
            if (std::abs (std::log (XPad::beatToMs (b, bpm, ms) / ms)) < std::abs (std::log (XPad::beatToMs (idx, bpm, ms) / ms)))
                idx = b;
    }
    else idx += dir;
    proc.setParam (ParamID::beat, (float) juce::jlimit (1, XPad::numBeatChoices - 1, idx));
}

void SpiralEditor::timerCallback()
{
    const bool touching = param (ParamID::xpadTouch) > 0.5f;
    const bool fxOn = proc.effectOn.load(), fxParam = param (ParamID::on) > 0.5f, frozen = param (ParamID::freeze) > 0.5f;
    const double ms = proc.activeMs.load();
    const int pad = proc.activePad.load();

    if (! timeDragging && ! timeKnob.isMouseButtonDown())
        timeKnob.setValue (ms, juce::dontSendNotification);

    blink = (juce::Time::getMillisecondCounter() / 500) % 2 == 0;
    onButton.setToggleState (fxOn, juce::dontSendNotification);
    onButton.setColour (juce::TextButton::buttonOnColourId, blink ? red : red.darker (0.35f));
    onButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    freezeButton.setToggleState (frozen, juce::dontSendNotification);
    freezeButton.setColour (juce::TextButton::buttonOnColourId, ice);
    freezeButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff0b1a28));
    const char* bandIds[3] = { ParamID::low, ParamID::mid, ParamID::hi };
    for (int i = 0; i < 3; ++i) bandButtons[i].setToggleState (param (bandIds[i]) > 0.5f, juce::dontSendNotification);
    const bool smooth = param (ParamID::padLayout) > 0.5f, snap = param (ParamID::snap) > 0.5f;
    layoutEqual.setToggleState (! smooth, juce::dontSendNotification);
    layoutSmooth.setToggleState (smooth, juce::dontSendNotification);
    snapButton.setButtonText (snap ? "Snap: beats" : "Snap: free");
    snapButton.setToggleState (! snap, juce::dontSendNotification);

    juce::String h;
    if (touching)
        h = proc.momentary.load() ? "Holding: Spiral on. Lift to release, or press ON/OFF now to latch."
                                  : (fxParam ? "Holding: changing time only, FX stays on." : "Holding.");
    else
        h = fxParam ? "FX on: the X-Pad only changes the time, the effect stays on when you lift."
                    : "FX off: touch = Spiral while held, lift = release. Press ON/OFF while holding to latch.";

    const auto& m = proc.meter();
    const double st = 12.0 * std::log2 (juce::jmax (0.25, (double) m.rate.load()));
    const juce::String state = frozen ? "FREEZE" : fxOn ? "FX on" : (m.level.load() > 0.0005f ? juce::String::fromUTF8 ("release\xe2\x80\xa6") : "FX off");
    const auto dot = juce::String::fromUTF8 ("  \xc2\xb7  ");
    const auto s = juce::String ("pitch ") + (st >= 0 ? "+" : "") + juce::String (st, 1) + " st" + dot + state
                 + dot + juce::String (proc.hostBpm.load(), 1) + " BPM (Ableton)";
    const auto bt = beatLabel (pad, ms);
    const auto mt = juce::String (juce::roundToInt (m.ms.load()));

    if (h != hint || s != statusText || bt != beatText || mt != msText)
    {
        hint = h; statusText = s; beatText = bt; msText = mt;
        repaint (leftCard);
    }
    strip.repaint();
}

void SpiralEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    // header
    g.setColour (led);
    g.setFont (uiFont (28.0f, true));
    g.drawText ("SPIRAL", 20, 10, 200, 40, juce::Justification::centredLeft);
    g.setColour (dim);
    g.setFont (uiFont (13.0f));
    g.drawText (juce::String::fromUTF8 ("Phase 2 preview  \xc2\xb7  designed interface in phase 3"), getWidth() - 420, 10, 400, 40, juce::Justification::centredRight);

    for (auto c : { leftCard, rightCard, fineCard })
    {
        g.setColour (panel); g.fillRoundedRectangle (c.toFloat(), 14.0f);
        g.setColour (edge);  g.drawRoundedRectangle (c.toFloat().reduced (0.5f), 14.0f, 1.0f);
    }

    // readout (the Vortex screen replaces this in phase 3)
    g.setColour (juce::Colour (0xff050506));
    g.fillRoundedRectangle (readout.toFloat(), 10.0f);
    auto ro = readout.reduced (14, 6);
    g.setColour (led);
    g.setFont (uiFont (38.0f, true));
    g.drawText (beatText, ro.removeFromLeft (150), juce::Justification::centredLeft);
    g.drawText (msText, ro.removeFromRight (130).withTrimmedRight (34), juce::Justification::centredRight);
    g.setFont (uiFont (13.0f));
    g.setColour (juce::Colour (0xffc9a93a));
    g.drawText ("ms", readout.withTrimmedRight (14).withTrimmedTop (16), juce::Justification::centredRight);
    g.setColour (dim);
    g.drawText (statusText, ro, juce::Justification::centred);

    g.setColour (led);
    g.setFont (uiFont (20.0f, true));
    g.drawText (beatText, beatOut, juce::Justification::centred);
    g.setColour (edge);
    g.drawRoundedRectangle (beatOut.toFloat().reduced (0.5f), 8.0f, 1.0f);

    g.setColour (dim);
    g.setFont (uiFont (13.0f));
    g.drawText ("Beat", beatOut.withX (leftCard.getX() + 16).withWidth (60), juce::Justification::centredLeft);
    g.drawText ("X-Pad: touch and slide", xpadTitle, juce::Justification::centredLeft);
    g.drawText ("FX Frequency", bandsTitle, juce::Justification::centredLeft);
    g.drawFittedText (hint, hintArea, juce::Justification::topLeft, 2);
    g.drawText ("Time", timeKnob.getBounds().withTop (timeKnob.getBottom()).withHeight (18), juce::Justification::centred);
    g.drawText ("Level/Depth", depthKnob.getBounds().withTop (depthKnob.getBottom()).withHeight (18), juce::Justification::centred);

    g.setColour (ink);
    g.setFont (uiFont (18.0f, true));
    g.drawText ("Fine tuning", fineTitle, juce::Justification::centredLeft);
}

void SpiralEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (44);
    auto main = area.removeFromTop (368);
    area.removeFromTop (12);
    fineCard = area;

    leftCard = main.removeFromLeft (588);
    main.removeFromLeft (12);
    rightCard = main;

    // left card
    auto l = leftCard.reduced (16);
    readout = l.removeFromTop (74);
    l.removeFromTop (12);
    auto beatRow = l.removeFromTop (44);
    beatRow.removeFromLeft (70);
    beatLeft.setBounds (beatRow.removeFromLeft (52));
    beatRow.removeFromLeft (8);
    beatOut = beatRow.removeFromLeft (110);
    beatRow.removeFromLeft (8);
    beatRight.setBounds (beatRow.removeFromLeft (52));
    l.removeFromTop (12);
    auto xh = l.removeFromTop (34);
    snapButton.setBounds (xh.removeFromRight (120));
    xh.removeFromRight (10);
    layoutSmooth.setBounds (xh.removeFromRight (82));
    layoutEqual.setBounds (xh.removeFromRight (82));
    xpadTitle = xh;
    l.removeFromTop (8);
    strip.setBounds (l.removeFromTop (86));
    l.removeFromTop (8);
    hintArea = l;

    // right card
    auto r = rightCard.reduced (16);
    auto knobs = r.removeFromTop (172);
    const int kw = knobs.getWidth() / 2;
    timeKnob.setBounds (knobs.removeFromLeft (kw).withTrimmedBottom (20).reduced (8, 0));
    depthKnob.setBounds (knobs.withTrimmedBottom (20).reduced (8, 0));
    r.removeFromTop (10);
    bandsTitle = r.removeFromTop (20);
    auto bands = r.removeFromTop (44);
    const int bw = (bands.getWidth() - 16) / 3;
    for (int i = 0; i < 3; ++i) { bandButtons[i].setBounds (bands.removeFromLeft (bw)); bands.removeFromLeft (8); }
    r.removeFromTop (14);
    auto onRow = r.removeFromTop (64);
    freezeButton.setBounds (onRow.removeFromRight (100));
    onRow.removeFromRight (10);
    onButton.setBounds (onRow);

    // fine tuning: 6 knobs in a row, each with its value box to the right
    auto f = fineCard.reduced (16, 10);
    fineTitle = f.removeFromTop (28);
    const int colW = f.getWidth() / 6;
    for (int i = 0; i < 6; ++i)
    {
        auto col = f.withX (f.getX() + i * colW).withWidth (colW).reduced (4, 0);
        fine[i].label.setBounds (col.removeFromTop (20));
        fine[i].slider.setBounds (col.removeFromTop (juce::jmin (col.getHeight(), 86)));
    }
}
