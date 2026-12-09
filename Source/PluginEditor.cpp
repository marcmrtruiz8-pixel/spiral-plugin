#include "PluginEditor.h"

using spiral::XPad;
using Rect = juce::Rectangle<int>;

namespace
{
    const char* kLayoutNames[3] = { "A \xc2\xb7 Classic", "B \xc2\xb7 X-Pad top", "C \xc2\xb7 Screen centre" };
    const char* kLayoutProp = "uiLayout";
    const char* kThemeProp  = "uiTheme";   // -1 = the layout's own theme
    const char* kScaleProp  = "uiScale";

    juce::String formatMs (double v)
    {
        return v < 1000.0 ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0, 2) + " s";
    }
}

//==============================================================================
SpiralContent::SpiralContent (SpiralProcessor& p)
    : proc (p), vortex (p), strip (p)
{
    setLookAndFeel (&look);
    setSize (designW, designH);

    for (juce::Component* c : { (juce::Component*) &vortex, (juce::Component*) &strip, (juce::Component*) &beat,
                                (juce::Component*) &timeKnob, (juce::Component*) &depthKnob,
                                (juce::Component*) &onButton, (juce::Component*) &freezeButton,
                                (juce::Component*) &segEqual, (juce::Component*) &segSmooth,
                                (juce::Component*) &layoutToggle, (juce::Component*) &snapButton,
                                (juce::Component*) &presetPrev, (juce::Component*) &presetNext, (juce::Component*) &presetBox,
                                (juce::Component*) &saveButton, (juce::Component*) &menuButton })
        addAndMakeVisible (c);
    for (auto& k : fine) addAndMakeVisible (k);
    for (auto& b : bands) addAndMakeVisible (b);

    // --- top bar (presets arrive in phase 4)
    for (auto* b : { &presetPrev, &presetNext, &presetBox, &saveButton })
    {
        b->setEnabled (false);
        b->setTooltip ("Presets arrive in phase 4");
        b->fontHeight = 13.0f;
    }
    presetBox.fontHeight = 14.0f;
    menuButton.fontHeight = 12.5f;
    menuButton.setTooltip ("Layout, theme and window size");
    menuButton.onClick = [this] { showMenu(); };

    // --- beat, pads, bands, ON
    beat.left.onClick  = [this] { stepBeat (-1); };
    beat.right.onClick = [this] { stepBeat (+1); };
    segEqual.onClick  = [this] { proc.setParam (ParamID::padLayout, 0.0f); };
    segSmooth.onClick = [this] { proc.setParam (ParamID::padLayout, 1.0f); };
    layoutToggle.onClick = [this] { toggle (ParamID::padLayout); };
    segSmooth.setTooltip ("Pads at their true distance: same slide = same pitch change");
    layoutToggle.setTooltip ("Equal pads, or Smooth: pads at their true distance (same slide = same pitch change)");
    snapButton.onClick = [this] { toggle (ParamID::snap); };
    snapButton.setTooltip ("Snap the slide to beat values, or slide freely in ms");
    for (auto* b : { &segEqual, &segSmooth, &layoutToggle, &snapButton }) b->fontHeight = 12.5f;

    const char* bandIds[3] = { ParamID::low, ParamID::mid, ParamID::hi };
    for (int i = 0; i < 3; ++i) bands[i].onClick = [this, id = bandIds[i]] { toggle (id); };

    onButton.displayFont = true;
    onButton.fontHeight = 19.0f;
    onButton.onClick = [this]
    {
        const bool nowOn = param (ParamID::on) < 0.5f;
        proc.setParam (ParamID::on, nowOn ? 1.0f : 0.0f);   // while holding the X-Pad: latches
        if (! nowOn) proc.setParam (ParamID::freeze, 0.0f);
    };
    freezeButton.setTooltip ("Freeze the spiral in a loop");
    freezeButton.onClick = [this]
    {
        const bool nowFrozen = param (ParamID::freeze) < 0.5f;
        if (nowFrozen) proc.setParam (ParamID::on, 1.0f);
        proc.setParam (ParamID::freeze, nowFrozen ? 1.0f : 0.0f);
    };

    // --- Time knob: shows the time you hear; turning it (or typing) switches Beat to manual
    auto& ts = timeKnob.slider;
    ts.setNormalisableRange ({ 10.0, 8000.0,
        [] (double a, double b, double x) { return a * std::pow (b / a, x); },
        [] (double a, double b, double v) { return std::log (v / a) / std::log (b / a); } });
    ts.textFromValueFunction = [] (double v) { return formatMs (v); };
    ts.valueFromTextFunction = [] (const juce::String& t)
    {
        auto s = t.trim().toLowerCase();
        const double v = s.getDoubleValue();
        return (s.endsWith ("s") && ! s.endsWith ("ms")) ? v * 1000.0 : v;
    };
    ts.setValue (proc.activeMs.load(), juce::dontSendNotification);
    ts.setDoubleClickReturnValue (true, 242.0);
    ts.onDragStart = [this]
    {
        timeKnobToFree();
        timeDragging = true;
        proc.apvts.getParameter (ParamID::time)->beginChangeGesture();
    };
    ts.onValueChange = [this]
    {
        timeKnobToFree();
        auto* t = proc.apvts.getParameter (ParamID::time);
        if (timeDragging) t->setValueNotifyingHost (t->convertTo0to1 ((float) timeKnob.slider.getValue()));
        else              proc.setParam (ParamID::time, (float) timeKnob.slider.getValue());
    };
    ts.onDragEnd = [this]
    {
        timeDragging = false;
        proc.apvts.getParameter (ParamID::time)->endChangeGesture();
    };

    depthAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamID::depth, depthKnob.slider);
    depthKnob.slider.setDoubleClickReturnValue (true, 60.0);

    const char* fineIds[6] = { ParamID::glide, ParamID::tail, ParamID::diffusion, ParamID::colour, ParamID::width, ParamID::volume };
    const double fineDefaults[6] = { 180.0, 93.0, 50.0, 6466.0, 30.0, 85.0 };
    const char* fineTips[6] = { "How fast the pitch slides when Time changes: longer = slower, smoother slide.",
                                "Maximum feedback: how long the spiral lasts after OFF.",
                                "0 = clean echoes, 100 = reverb-like wash.",
                                "Filter inside the loop: each pass gets darker.",
                                "Left/right offset of the echoes.",
                                "Output volume." };
    for (int i = 0; i < 6; ++i)
    {
        fineAttach[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, fineIds[i], fine[i].slider);
        fine[i].slider.setDoubleClickReturnValue (true, fineDefaults[i]);
        fine[i].slider.setTooltip (fineTips[i]);
    }

    applyTheme();
    timerCallback();
    startTimerHz (30);
}

SpiralContent::~SpiralContent()
{
    setLookAndFeel (nullptr);
}

int SpiralContent::layout() const
{
    return juce::jlimit (0, 2, (int) proc.apvts.state.getProperty (kLayoutProp, 0));
}

int SpiralContent::themeIndex() const
{
    const int t = (int) proc.apvts.state.getProperty (kThemeProp, -1);
    return t < 0 ? layout() : juce::jlimit (0, 2, t);
}

void SpiralContent::applyTheme()
{
    appliedTheme = themeIndex();
    look.setTheme (appliedTheme);
    menuButton.setButtonText (juce::String::fromUTF8 (kLayoutNames[layout()]).upToFirstOccurrenceOf (" ", false, false)
                              + juce::String::fromUTF8 (" \xc2\xb7 ") + spiral::ui::theme (appliedTheme).name
                              + juce::String::fromUTF8 (" \xe2\x96\xbe"));
    sendLookAndFeelChange();
    resized();
    repaint();
}

float SpiralContent::param (const char* id) const
{
    return proc.apvts.getRawParameterValue (id)->load();
}

void SpiralContent::toggle (const char* id)
{
    proc.setParam (id, param (id) > 0.5f ? 0.0f : 1.0f);
}

void SpiralContent::timeKnobToFree()
{
    // Turning Time switches Beat to manual, starting from the time you hear now.
    if (juce::roundToInt (param (ParamID::beat)) != XPad::beatFree)
    {
        proc.setParam (ParamID::time, (float) proc.activeMs.load());
        proc.setParam (ParamID::beat, (float) XPad::beatFree);
    }
}

void SpiralContent::stepBeat (int dir)
{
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

void SpiralContent::showMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (&look);
    m.addSectionHeader ("Layout");
    for (int i = 0; i < 3; ++i) m.addItem (100 + i, juce::String::fromUTF8 (kLayoutNames[i]), true, layout() == i);
    m.addSectionHeader ("Theme");
    const int tp = (int) proc.apvts.state.getProperty (kThemeProp, -1);
    m.addItem (199, "Layout's own (" + spiral::ui::theme (layout()).name + ")", true, tp < 0);
    for (int i = 0; i < 3; ++i) m.addItem (200 + i, spiral::ui::theme (i).name, true, tp == i);
    m.addSectionHeader ("Window size");
    const float sc = (float) proc.apvts.state.getProperty (kScaleProp, 1.0f);
    const int sizes[] = { 75, 100, 125, 150, 175, 200 };
    for (int s : sizes) m.addItem (300 + s, juce::String (s) + " %", true, std::abs (sc * 100.0f - (float) s) < 1.0f);

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&menuButton),
        [safe = juce::Component::SafePointer<SpiralContent> (this)] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& st = safe->proc.apvts.state;
            if (r >= 100 && r < 103) st.setProperty (kLayoutProp, r - 100, nullptr);
            else if (r == 199)       st.setProperty (kThemeProp, -1, nullptr);
            else if (r >= 200 && r < 203) st.setProperty (kThemeProp, r - 200, nullptr);
            else if (r >= 300)
            {
                if (safe->onScaleChosen) safe->onScaleChosen ((float) (r - 300) / 100.0f);
                return;
            }
            safe->applyTheme();
        });
}

void SpiralContent::timerCallback()
{
    if (themeIndex() != appliedTheme) applyTheme();   // e.g. state restored by the host

    const bool fxOn = proc.effectOn.load();
    const double ms = proc.activeMs.load();
    const int pad = proc.activePad.load();

    bool editingTime = false;
    for (auto* ch : timeKnob.slider.getChildren())
        if (auto* l = dynamic_cast<juce::Label*> (ch)) editingTime = editingTime || l->isBeingEdited();
    if (! timeDragging && ! editingTime && ! timeKnob.slider.isMouseButtonDown())
        timeKnob.slider.setValue (ms, juce::dontSendNotification);

    static const char* labels[XPad::numPads] = { "RES", "1/16", "1/8", "1/4", "1/2", "3/4", "1", "2", "4", "8" };
    beat.setText (pad >= 0 ? juce::String (labels[pad]) : (std::abs (ms - 10.0) < 0.5 ? juce::String ("RES") : juce::String::fromUTF8 ("\xe2\x80\x94")));

    auto set = [] (juce::Button& b, bool v) { if (b.getToggleState() != v) b.setToggleState (v, juce::dontSendNotification); };
    onButton.blinkPhase = (juce::Time::getMillisecondCounter() / 500) % 2 == 0;
    set (onButton, fxOn);
    if (fxOn) onButton.repaint();
    set (freezeButton, param (ParamID::freeze) > 0.5f);
    const char* bandIds[3] = { ParamID::low, ParamID::mid, ParamID::hi };
    for (int i = 0; i < 3; ++i) set (bands[i], param (bandIds[i]) > 0.5f);
    const bool smooth = param (ParamID::padLayout) > 0.5f, snap = param (ParamID::snap) > 0.5f;
    set (segEqual, ! smooth);
    set (segSmooth, smooth);
    layoutToggle.setButtonText (smooth ? "Smooth" : "Equal");
    set (layoutToggle, true);
    snapButton.setButtonText (snap ? "Snap: beats" : "Snap: free");
    set (snapButton, ! snap);

    const auto t = juce::String (proc.hostBpm.load(), 2) + juce::String::fromUTF8 (" BPM \xc2\xb7 Live sync");
    if (t != bpmText) { bpmText = t; repaint (bpmArea); }
    strip.repaint();
}

//==============================================================================
void SpiralContent::paint (juce::Graphics& g)
{
    const auto& c = look.t();
    const auto& f = look.fonts();
    g.fillAll (c.bg);

    g.setColour (c.header);
    g.fillRect (header);
    g.setColour (c.edge);
    g.fillRect (header.getX(), header.getBottom() - 1, header.getWidth(), 1);

    g.setColour (c.accent);
    g.setFont (f.display (18.0f));
    g.drawText ("S P I R A L", titleArea, layout() == 2 ? juce::Justification::centred : juce::Justification::centredLeft);
    g.setColour (c.dim);
    g.setFont (f.display (11.5f));
    g.drawText (bpmText, bpmArea, juce::Justification::centredRight);

    for (auto r : cards)
    {
        g.setColour (c.panel);
        g.fillRoundedRectangle (r.toFloat(), 12.0f);
        g.setColour (c.edge);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 12.0f, 1.0f);
    }
    g.setColour (c.edge);
    for (auto r : dividers) g.fillRect (r);

    g.setColour (c.dim);
    g.setFont (f.text (13.0f, 600));
    if (! beatLabelArea.isEmpty()) g.drawText ("Beat", beatLabelArea, juce::Justification::centredLeft);
    if (! bandsLabelArea.isEmpty()) g.drawText ("FX Frequency", bandsLabelArea, juce::Justification::centredLeft);
    if (! fineTitleArea.isEmpty())
    {
        g.setColour (c.ink);
        g.setFont (f.display (13.0f));
        g.drawText ("Fine tuning", fineTitleArea, juce::Justification::centredLeft);
    }
}

void SpiralContent::resized()
{
    cards.clear(); dividers.clear();
    beatLabelArea = bandsLabelArea = fineTitleArea = {};
    header = { 0, 0, designW, 52 };
    for (auto* c : { &segEqual, &segSmooth, &layoutToggle }) c->setVisible (true);

    switch (layout())
    {
        case 1:  layoutB(); break;
        case 2:  layoutC(); break;
        default: layoutA(); break;
    }
}

// Shared top-bar pieces: ◀ [preset] ▶ Save at x, returns the right edge.
static int placePresets (int x, spiral::ui::Pill& prev, spiral::ui::Pill& box, spiral::ui::Pill& next, spiral::ui::Pill* save)
{
    prev.setBounds (x, 10, 32, 32); x += 32 + 8;
    box.setBounds (x, 10, 200, 32);  x += 200 + 8;
    next.setBounds (x, 10, 32, 32); x += 32;
    if (save != nullptr) { x += 10; save->setBounds (x, 10, 64, 32); x += 64; }
    return x;
}

void SpiralContent::layoutA()
{
    // top bar: SPIRAL | presets (centred) | BPM, menu
    titleArea = { 18, 0, 180, 52 };
    placePresets (600 - (32 + 8 + 200 + 8 + 32 + 10 + 64) / 2, presetPrev, presetBox, presetNext, &saveButton);
    menuButton.setBounds (designW - 18 - 150, 10, 150, 32);
    bpmArea = { menuButton.getX() - 14 - 200, 0, 200, 52 };

    // body: screen | controls | bands + ON
    const int y0 = 66, h = 480;
    vortex.setBounds (14, y0, 400, h);
    vortex.setCompact (false);

    const int x2 = 428, w2 = 534;
    beatLabelArea = { x2, y0, 44, 40 };
    beat.setStacked (false);
    beat.setBounds (x2 + 50, y0, 222, 40);
    segEqual.setBounds (x2 + 282, y0 + 1, 66, 38);
    segSmooth.setBounds (x2 + 348, y0 + 1, 74, 38);
    snapButton.setBounds (x2 + 432, y0, w2 - 432, 40);
    layoutToggle.setVisible (false);
    strip.setBounds (x2, y0 + 54, w2, 72);
    strip.labelHeight = 11.0f;

    auto card = Rect (x2, y0 + 140, w2, h - 140);
    cards.add (card);
    auto in = card.reduced (14, 14);
    auto bigRow = in.removeFromTop (150);
    timeKnob.setBounds (bigRow.removeFromLeft (bigRow.getWidth() / 2).reduced (20, 0));
    depthKnob.setBounds (bigRow.reduced (20, 0));
    timeKnob.setBox (spiral::ui::Knob::Box::below, 100);
    depthKnob.setBox (spiral::ui::Knob::Box::below, 100);
    in.removeFromTop (14);
    dividers.add (in.removeFromTop (1));
    in.removeFromTop (14);
    const int cw = in.getWidth() / 6;
    for (int i = 0; i < 6; ++i)
    {
        fine[i].setBounds (in.getX() + i * cw, in.getY(), cw, juce::jmin (in.getHeight(), 100));
        fine[i].setBox (spiral::ui::Knob::Box::below, 56);
    }

    const int x3 = 976, w3 = 210;
    bandsLabelArea = { x3, y0, w3, 18 };
    for (int i = 0; i < 3; ++i) { bands[i].setBounds (x3, y0 + 24 + i * 62, w3, 52); bands[i].fontHeight = 15.0f; }
    onButton.setBounds (x3, y0 + h - 110, w3, 110);
    freezeButton.setBounds (x3, onButton.getY() - 10 - 48, w3, 48);
}

void SpiralContent::layoutB()
{
    // top bar: SPIRAL, BPM | presets, menu
    titleArea = { 18, 0, 170, 52 };
    bpmArea = { 180, 0, 210, 52 };
    menuButton.setBounds (designW - 18 - 150, 10, 150, 32);
    placePresets (menuButton.getX() - 14 - (32 + 8 + 200 + 8 + 32 + 10 + 64), presetPrev, presetBox, presetNext, &saveButton);
    bpmArea.setX (180); bpmArea.setWidth (210);

    // row 1: beat | X-Pad | layout + snap | ON
    const int y0 = 66;
    beat.setStacked (true);
    beat.setBounds (14, y0, 150, 88);
    onButton.setBounds (designW - 14 - 170, y0, 170, 88);
    layoutToggle.setBounds (onButton.getX() - 12 - 96, y0, 96, 41);
    snapButton.setBounds (layoutToggle.getX(), y0 + 47, 96, 41);
    segEqual.setVisible (false);
    segSmooth.setVisible (false);
    strip.setBounds (176, y0, layoutToggle.getX() - 12 - 176, 88);
    strip.labelHeight = 13.0f;

    // row 2: screen | knobs + bands | fine tuning
    const int y1 = y0 + 88 + 14, h1 = 546 - y1;
    vortex.setBounds (14, y1, 480, h1);
    vortex.setCompact (true);

    auto mid = Rect (508, y1, 230, h1);
    cards.add (mid);
    auto in = mid.reduced (12, 12);
    auto knobs = in.removeFromTop (136);
    timeKnob.setBounds (knobs.removeFromLeft (knobs.getWidth() / 2));
    depthKnob.setBounds (knobs);
    timeKnob.setBox (spiral::ui::Knob::Box::below, 84);
    depthKnob.setBox (spiral::ui::Knob::Box::below, 84);
    in.removeFromTop (12);
    bandsLabelArea = in.removeFromTop (18);
    in.removeFromTop (6);
    auto bandRow = in.removeFromTop (44);
    const int bw = (bandRow.getWidth() - 12) / 3;
    for (int i = 0; i < 3; ++i) { bands[i].setBounds (bandRow.removeFromLeft (bw)); bandRow.removeFromLeft (6); bands[i].fontHeight = 14.0f; }
    freezeButton.setBounds (in.removeFromBottom (44));

    auto right = Rect (752, y1, designW - 14 - 752, h1);
    cards.add (right);
    auto fin = right.reduced (16, 14);
    fineTitleArea = fin.removeFromTop (22);
    fin.removeFromTop (8);
    const int colW = fin.getWidth() / 2, rowH = fin.getHeight() / 3;
    for (int i = 0; i < 6; ++i)
    {
        fine[i].setBounds (fin.getX() + (i % 2) * colW, fin.getY() + (i / 2) * rowH, colW - 8, rowH - 6);
        fine[i].setBox (spiral::ui::Knob::Box::beside, 64);
    }
}

void SpiralContent::layoutC()
{
    // top bar: presets | SPIRAL (centred) | BPM, Save, menu
    placePresets (18, presetPrev, presetBox, presetNext, nullptr);
    titleArea = { 400, 0, 400, 52 };
    menuButton.setBounds (designW - 18 - 150, 10, 150, 32);
    saveButton.setBounds (menuButton.getX() - 10 - 64, 10, 64, 32);
    bpmArea = { saveButton.getX() - 14 - 210, 0, 210, 52 };

    const int y0 = 66, rowH = 396;

    // left card: beat, Time + Depth, fine knobs
    auto left = Rect (14, y0, 250, rowH);
    cards.add (left);
    auto in = left.reduced (12, 10);
    beat.setStacked (false);
    beat.setBounds (in.removeFromTop (38));
    beat.fontHeight = 16.0f;
    in.removeFromTop (8);
    auto knobs = in.removeFromTop (122);
    timeKnob.setBounds (knobs.removeFromLeft (knobs.getWidth() / 2));
    depthKnob.setBounds (knobs);
    timeKnob.setBox (spiral::ui::Knob::Box::below, 78);
    depthKnob.setBox (spiral::ui::Knob::Box::below, 78);
    in.removeFromTop (8);
    dividers.add (in.removeFromTop (1));
    in.removeFromTop (8);
    const int cw = in.getWidth() / 3, ch = juce::jmin (100, in.getHeight() / 2);
    for (int i = 0; i < 6; ++i)
    {
        fine[i].setBounds (in.getX() + (i % 3) * cw, in.getY() + (i / 3) * ch, cw, ch - 2);
        fine[i].setBox (spiral::ui::Knob::Box::below, 46);
    }

    // centre: the screen
    vortex.setBounds (278, y0, designW - 14 - 230 - 14 - 278, rowH);
    vortex.setCompact (false);

    // right column: bands, pad layout + snap, Freeze, ON
    const int x3 = designW - 14 - 230, w3 = 230;
    bandsLabelArea = { x3, y0, w3, 18 };
    const int bw = (w3 - 12) / 3;
    for (int i = 0; i < 3; ++i) { bands[i].setBounds (x3 + i * (bw + 6), y0 + 24, bw, 48); bands[i].fontHeight = 14.0f; }
    layoutToggle.setBounds (x3, y0 + 82, (w3 - 6) / 2, 44);
    snapButton.setBounds (x3 + (w3 - 6) / 2 + 6, y0 + 82, (w3 - 6) / 2, 44);
    segEqual.setVisible (false);
    segSmooth.setVisible (false);
    onButton.setBounds (x3, y0 + rowH - 120, w3, 120);
    freezeButton.setBounds (x3, onButton.getY() - 10 - 48, w3, 48);

    // X-Pad across the bottom
    strip.setBounds (14, y0 + rowH + 12, designW - 28, 72);
    strip.labelHeight = 14.0f;
}

//==============================================================================
SpiralEditor::SpiralEditor (SpiralProcessor& p)
    : AudioProcessorEditor (p), proc (p), content (p)
{
    const float s = juce::jlimit (0.75f, 2.0f, (float) proc.apvts.state.getProperty (kScaleProp, 1.0f));
    addAndMakeVisible (content);
    content.onScaleChosen = [this] (float sc)
    {
        setSize (juce::roundToInt (SpiralContent::designW * sc), juce::roundToInt (SpiralContent::designH * sc));
    };

    setResizable (true, true);
    setResizeLimits (SpiralContent::designW * 3 / 4, SpiralContent::designH * 3 / 4,
                     SpiralContent::designW * 2, SpiralContent::designH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) SpiralContent::designW / SpiralContent::designH);

    setSize (juce::roundToInt (SpiralContent::designW * s), juce::roundToInt (SpiralContent::designH * s));
    ready = true;
}

void SpiralEditor::resized()
{
    const float s = (float) getWidth() / (float) SpiralContent::designW;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, SpiralContent::designW, SpiralContent::designH);
    if (ready) proc.apvts.state.setProperty (kScaleProp, s, nullptr);   // remembered with the project
}
