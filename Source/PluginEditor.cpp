#include "PluginEditor.h"

using spiral::XPad;
using Rect = juce::Rectangle<int>;

namespace
{
    const char* kLayoutNames[3] = { "A \xc2\xb7 Classic", "B \xc2\xb7 X-Pad top", "C \xc2\xb7 Screen centre" };
    const char* kLayoutProp  = "uiLayout";
    const char* kThemeProp   = "uiTheme";   // -1 = the layout's own theme
    const char* kScaleProp   = "uiScale";
    const char* kModulesNode = "ModuleLayouts";

    // Factory position of every module, per layout (design coordinates, 1200 x 560).
    // Order: Screen, X-Pad, Beat, Pad options, Knobs, Fine tuning, FX Frequency, ON / OFF.
    const Rect kDefaults[3][SpiralContent::numModules] = {
        { { 14, 66, 400, 480 }, { 428, 120, 534, 72 }, { 428, 66, 272, 40 }, { 712, 66, 250, 40 },
          { 428, 206, 534, 180 }, { 428, 394, 534, 152 }, { 976, 66, 210, 212 }, { 976, 320, 210, 226 } },
        { { 14, 168, 480, 378 }, { 176, 66, 720, 88 }, { 14, 66, 150, 88 }, { 908, 66, 96, 88 },
          { 508, 168, 230, 190 }, { 752, 168, 434, 378 }, { 508, 370, 230, 176 }, { 1016, 66, 170, 88 } },
        { { 278, 66, 664, 396 }, { 14, 474, 1172, 72 }, { 14, 66, 250, 40 }, { 956, 160, 230, 44 },
          { 14, 116, 250, 150 }, { 14, 276, 250, 186 }, { 956, 66, 230, 84 }, { 956, 282, 230, 180 } },
    };

    juce::String formatMs (double v)
    {
        return v < 1000.0 ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0, 2) + " s";
    }

    int snap8 (int v) { return juce::roundToInt (v / 8.0) * 8; }
}

//==============================================================================
void Module::paint (juce::Graphics& g)
{
    auto& look = spiral::ui::lookOf (*this);
    const auto& c = look.t();
    if (card)
    {
        g.setColour (c.panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);
        g.setColour (c.edge);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 12.0f, 1.0f);
    }
    if (label.isNotEmpty())
    {
        g.setColour (labelIsTitle ? c.ink : c.dim);
        g.setFont (labelIsTitle ? look.fonts().display (13.0f) : look.fonts().text (13.0f, 600));
        g.drawText (label, labelArea, juce::Justification::centredLeft);
    }
}

//==============================================================================
Module* LayoutEditor::hit (juce::Point<int> p, bool& corner) const
{
    for (int i = modules.size(); --i >= 0;)
    {
        auto* m = modules[i];
        auto r = m->getBounds();
        if (r.contains (p))
        {
            corner = p.x > r.getRight() - 22 && p.y > r.getBottom() - 22;
            return m;
        }
    }
    corner = false;
    return nullptr;
}

void LayoutEditor::paint (juce::Graphics& g)
{
    auto& look = spiral::ui::lookOf (*this);
    const auto& c = look.t();
    g.fillAll (c.bg.withAlpha (0.35f));
    for (auto* m : modules)
    {
        auto r = (m->getBounds() - getPosition()).toFloat().reduced (1.0f);
        g.setColour (c.accent.withAlpha (m == dragging ? 0.22f : 0.10f));
        g.fillRoundedRectangle (r, 10.0f);
        juce::Path outline;
        outline.addRoundedRectangle (r, 10.0f);
        juce::Path dashed;
        const float dashes[] = { 6.0f, 4.0f };
        juce::PathStrokeType (1.5f).createDashedStroke (dashed, outline, dashes, 2);
        g.setColour (c.accent);
        g.fillPath (dashed);

        // name tag
        g.setFont (look.fonts().text (12.5f, 700));
        const int tw = (int) juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), m->name) + 16;
        auto tag = juce::Rectangle<float> (r.getX() + 8, r.getY() + 8, (float) juce::jmin (tw, (int) r.getWidth() - 16), 22.0f);
        g.setColour (c.accent);
        g.fillRoundedRectangle (tag, 6.0f);
        g.setColour (c.accentInk);
        g.drawText (m->name, tag, juce::Justification::centred);

        // resize handle
        juce::Path h;
        const float x = r.getRight() - 4, y = r.getBottom() - 4;
        h.addTriangle (x, y - 16, x, y, x - 16, y);
        g.setColour (c.accent);
        g.fillPath (h);
    }
    g.setColour (c.ink);
    g.setFont (look.fonts().text (13.0f, 600));
    auto hint = getLocalBounds().removeFromBottom (30).withSizeKeepingCentre (640, 24);
    g.setColour (c.panel.withAlpha (0.9f));
    g.fillRoundedRectangle (hint.toFloat(), 8.0f);
    g.setColour (c.ink);
    g.drawText ("Drag a module to move it, drag its corner to resize. Click the lock when you are done.",
                hint, juce::Justification::centred);
}

void LayoutEditor::mouseMove (const juce::MouseEvent& e)
{
    bool corner = false;
    auto* m = hit (e.getPosition() + getPosition(), corner);
    setMouseCursor (m == nullptr ? juce::MouseCursor::NormalCursor
                                 : corner ? juce::MouseCursor::BottomRightCornerResizeCursor
                                          : juce::MouseCursor::DraggingHandCursor);
}

void LayoutEditor::mouseDown (const juce::MouseEvent& e)
{
    bool corner = false;
    dragging = hit (e.getPosition() + getPosition(), corner);
    resizing = corner;
    if (dragging != nullptr)
    {
        startRect = dragging->getBounds();
        modules.removeFirstMatchingValue (dragging);   // bring to front
        modules.add (dragging);
        dragging->toFront (false);
        toFront (false);
        repaint();
    }
}

void LayoutEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging == nullptr) return;
    const auto d = e.getOffsetFromDragStart();
    auto r = startRect;
    if (resizing)
    {
        const int w = juce::jlimit (dragging->minW, area.getRight() - r.getX(), snap8 (r.getWidth() + d.x));
        const int h = juce::jlimit (dragging->minH, area.getBottom() - r.getY(), snap8 (r.getHeight() + d.y));
        r.setSize (w, h);
    }
    else
    {
        r.setPosition (juce::jlimit (area.getX(), area.getRight() - r.getWidth(), snap8 (r.getX() + d.x)),
                       juce::jlimit (area.getY(), area.getBottom() - r.getHeight(), snap8 (r.getY() + d.y)));
    }
    dragging->setBounds (r);
    repaint();
}

void LayoutEditor::mouseUp (const juce::MouseEvent&)
{
    if (dragging != nullptr && onChanged) onChanged();
    dragging = nullptr;
    repaint();
}

//==============================================================================
NameDialog::NameDialog()
{
    setVisible (false);
    setWantsKeyboardFocus (true);
    addAndMakeVisible (editor);
    addAndMakeVisible (okButton);
    addAndMakeVisible (cancelButton);
    okButton.setToggleState (true, juce::dontSendNotification);
    okButton.onClick = [this] { close (true); };
    cancelButton.onClick = [this] { close (false); };
    editor.onReturnKey = [this] { close (true); };
    editor.onEscapeKey = [this] { close (false); };
}

void NameDialog::show (const juce::String& t, const juce::String& initial, bool withEditor, const juce::String& okText,
                       std::function<void (juce::String)> onOk)
{
    title = t; hasEditor = withEditor; done = std::move (onOk);
    okButton.setButtonText (okText);
    editor.setVisible (withEditor);
    editor.setText (initial, false);
    editor.selectAll();
    editor.setFont (spiral::ui::lookOf (*this).fonts().text (16.0f, 600));
    setVisible (true);
    toFront (true);
    resized();
    if (withEditor) editor.grabKeyboardFocus(); else grabKeyboardFocus();
}

void NameDialog::close (bool ok)
{
    setVisible (false);
    if (ok && done) done (editor.getText());
    done = nullptr;
}

bool NameDialog::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::returnKey) { close (true); return true; }
    if (k == juce::KeyPress::escapeKey) { close (false); return true; }
    return false;
}

void NameDialog::resized()
{
    box = getLocalBounds().withSizeKeepingCentre (380, hasEditor ? 176 : 132);
    auto in = box.reduced (20, 18);
    in.removeFromTop (28);
    if (hasEditor) { editor.setBounds (in.removeFromTop (36)); in.removeFromTop (16); }
    else in.removeFromTop (8);
    auto row = in.removeFromBottom (40);
    okButton.setBounds (row.removeFromRight (110));
    row.removeFromRight (10);
    cancelButton.setBounds (row.removeFromRight (100));
}

void NameDialog::paint (juce::Graphics& g)
{
    auto& look = spiral::ui::lookOf (*this);
    const auto& c = look.t();
    g.fillAll (juce::Colours::black.withAlpha (0.55f));
    g.setColour (c.panel);
    g.fillRoundedRectangle (box.toFloat(), 14.0f);
    g.setColour (c.edge);
    g.drawRoundedRectangle (box.toFloat().reduced (0.5f), 14.0f, 1.0f);
    g.setColour (c.ink);
    g.setFont (look.fonts().display (14.0f));
    g.drawText (title, box.reduced (20, 18).removeFromTop (24), juce::Justification::centredLeft);
}

//==============================================================================
void LockButton::paintButton (juce::Graphics& g, bool over, bool)
{
    auto& look = spiral::ui::lookOf (*this);
    const auto& c = look.t();
    const bool unlocked = getToggleState();
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (unlocked ? c.accent : c.panel2);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (unlocked ? c.accent : (over ? c.edgeHover : c.edge));
    g.drawRoundedRectangle (r, 7.0f, 1.0f);

    // padlock: body + shackle (open when unlocked)
    const auto ctr = r.getCentre();
    const auto ink = unlocked ? c.accentInk : c.ink;
    auto body = juce::Rectangle<float> (12.0f, 9.0f).withCentre ({ ctr.x, ctr.y + 3.5f });
    g.setColour (ink);
    g.fillRoundedRectangle (body, 1.5f);
    juce::Path shackle;
    const float sx = unlocked ? ctr.x + 3.0f : ctr.x, top = body.getY() - 7.0f;
    shackle.startNewSubPath (sx - 4.0f, body.getY() - (unlocked ? 3.0f : 0.0f));
    shackle.lineTo (sx - 4.0f, top + 3.5f);
    shackle.quadraticTo (sx - 4.0f, top, sx, top);
    shackle.quadraticTo (sx + 4.0f, top, sx + 4.0f, top + 3.5f);
    shackle.lineTo (sx + 4.0f, body.getY());
    g.strokePath (shackle, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

//==============================================================================
SpiralContent::SpiralContent (SpiralProcessor& p)
    : proc (p), vortex (p), strip (p)
{
    setLookAndFeel (&look);
    setSize (designW, designH);

    for (auto& m : modules) { moduleList.add (&m); addAndMakeVisible (m); }
    for (juce::Component* c : { (juce::Component*) &presetPrev, (juce::Component*) &presetNext, (juce::Component*) &presetBox,
                                (juce::Component*) &saveButton, (juce::Component*) &menuButton, (juce::Component*) &lockButton,
                                (juce::Component*) &resetButton })
        addAndMakeVisible (c);
    addChildComponent (layoutEditor);
    addChildComponent (dialog);

    // --- top bar: presets
    for (auto* b : { &presetPrev, &presetNext, &saveButton, &presetBox }) b->fontHeight = 13.0f;
    presetBox.fontHeight = 14.0f;
    presetPrev.setTooltip ("Previous preset");
    presetNext.setTooltip ("Next preset");
    presetBox.setTooltip ("Presets: load, save, rename, delete");
    saveButton.setTooltip ("Save the current preset (a factory preset is saved as a new one)");
    presetPrev.onClick = [this] { proc.presets.step (-1); };
    presetNext.onClick = [this] { proc.presets.step (+1); };
    presetBox.onClick  = [this] { showPresetMenu(); };
    saveButton.onClick = [this] { savePreset(); };

    menuButton.fontHeight = 12.5f;
    menuButton.setTooltip ("Layout, theme and window size");
    menuButton.onClick = [this] { showMenu(); };

    lockButton.setTooltip ("Unlock to move and resize the modules");
    lockButton.onClick = [this] { setEditing (lockButton.getToggleState()); };
    resetButton.fontHeight = 12.5f;
    resetButton.setTooltip ("Put every module back where this layout has it");
    resetButton.onClick = [this] { resetModuleRects(); };
    resetButton.setVisible (false);
    layoutEditor.onChanged = [this] { storeModuleRects(); };

    // --- beat, pads, bands, ON
    beat.left.onClick  = [this] { stepBeat (-1); };
    beat.right.onClick = [this] { stepBeat (+1); };
    layoutToggle.onClick = [this] { toggle (ParamID::padLayout); };
    layoutToggle.setTooltip ("Equal pads, or Smooth: pads at their true distance (same slide = same pitch change)");
    snapButton.onClick = [this] { toggle (ParamID::snap); };
    snapButton.setTooltip ("Snap the slide to beat values, or slide freely in ms");
    for (auto* b : { &layoutToggle, &snapButton }) b->fontHeight = 12.5f;

    const char* bandIds[3] = { ParamID::low, ParamID::mid, ParamID::hi };
    for (int i = 0; i < 3; ++i) bands[i].onClick = [this, id = bandIds[i]] { toggle (id); };

    onButton.displayFont = true;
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

    setupModules();
    applyTheme();
    timerCallback();
    startTimerHz (30);
}

SpiralContent::~SpiralContent()
{
    setLookAndFeel (nullptr);
}

void SpiralContent::setupModules()
{
    using Box = spiral::ui::Knob::Box;

    auto& screen = modules[mScreen];
    screen.addAndMakeVisible (vortex);
    screen.layout = [this] (Rect r)
    {
        vortex.setCompact (r.getHeight() < 390 && r.getWidth() < 560);
        vortex.setBounds (r);
    };

    auto& pad = modules[mStrip];
    pad.addAndMakeVisible (strip);
    pad.layout = [this] (Rect r)
    {
        strip.labelHeight = juce::jlimit (10.0f, 14.0f, r.getHeight() * 0.18f);
        strip.setBounds (r);
    };

    auto& bm = modules[mBeat];
    bm.addAndMakeVisible (beat);
    bm.layout = [this] (Rect r)
    {
        const bool stacked = r.getHeight() >= 70;
        beat.setStacked (stacked);
        beat.fontHeight = juce::jlimit (14.0f, 20.0f, (stacked ? r.getHeight() * 0.52f : (float) r.getHeight()) * 0.45f);
        beat.setBounds (r);
    };

    auto& po = modules[mPadOpts];
    po.addAndMakeVisible (layoutToggle);
    po.addAndMakeVisible (snapButton);
    po.layout = [this] (Rect r)
    {
        if (r.getHeight() > r.getWidth() * 0.55f)
        {
            layoutToggle.setBounds (r.removeFromTop ((r.getHeight() - 6) / 2));
            r.removeFromTop (6);
            snapButton.setBounds (r);
        }
        else
        {
            layoutToggle.setBounds (r.removeFromLeft ((r.getWidth() - 6) / 2));
            r.removeFromLeft (6);
            snapButton.setBounds (r);
        }
    };

    auto& kn = modules[mKnobs];
    kn.addAndMakeVisible (timeKnob);
    kn.addAndMakeVisible (depthKnob);
    kn.layout = [this] (Rect r)
    {
        auto in = r.reduced (12);
        const bool stacked = in.getHeight() > in.getWidth() * 1.8f;
        Rect a, b;
        if (stacked) { a = in.removeFromTop (in.getHeight() / 2); b = in; }
        else         { a = in.removeFromLeft (in.getWidth() / 2); b = in; }
        const int k = juce::jlimit (30, 130, juce::jmin (a.getWidth() - 16, a.getHeight() - 16 - 24 - 4));
        timeKnob.setBounds (a);
        depthKnob.setBounds (b);
        timeKnob.setBox (Box::below, k);
        depthKnob.setBox (Box::below, k);
    };

    auto& fm = modules[mFine];
    for (auto& k : fine) fm.addAndMakeVisible (k);
    fm.layout = [this] (Rect r)
    {
        auto& m = modules[mFine];
        struct Plan { int cols = 6; bool beside = false; float score = 0; int k = 24; bool title = false; };
        Plan best;
        auto in0 = r.reduced (12, 10);
        for (bool title : { true, false })
        {
            auto in = in0;
            if (title) { if (in.getHeight() < 130 || in.getWidth() < 180) continue; in.removeFromTop (26); }
            for (int cols : { 6, 3, 2, 1 })
            {
                const int rows = (6 + cols - 1) / cols;
                const int cw = in.getWidth() / cols, ch = in.getHeight() / rows;
                const int below = juce::jmin (90, juce::jmin (cw - 8, ch - 16 - 22 - 4));
                const int beside = juce::jmin (90, juce::jmin (cw - 76, ch - 16 - 2));
                // the value box beside the knob reads best: give it a small bonus; a title too
                for (bool bs : { false, true })
                {
                    const int k = bs ? beside : below;
                    const float score = (float) k * (bs ? 1.15f : 1.0f) * (title ? 1.08f : 1.0f);
                    if (k >= 24 && score > best.score) best = { cols, bs, score, k, title };
                }
            }
        }
        auto in = in0;
        m.label = best.title ? "Fine tuning" : juce::String();
        m.labelIsTitle = true;
        if (best.title) { m.labelArea = in.removeFromTop (20); in.removeFromTop (6); }
        const int rows = (6 + best.cols - 1) / best.cols;
        const int cw = in.getWidth() / best.cols, ch = in.getHeight() / rows;
        for (int i = 0; i < 6; ++i)
        {
            fine[i].setBounds (in.getX() + (i % best.cols) * cw, in.getY() + (i / best.cols) * ch, cw - 4, ch - 2);
            fine[i].setBox (best.beside ? Box::beside : Box::below, best.k);
        }
    };

    auto& bd = modules[mBands];
    for (auto& b : bands) bd.addAndMakeVisible (b);
    bd.label = "FX Frequency";
    bd.layout = [this] (Rect r)
    {
        auto& m = modules[mBands];
        m.labelArea = r.removeFromTop (18);
        r.removeFromTop (6);
        const bool vertical = r.getHeight() >= 3 * 40 + 12 && r.getWidth() < r.getHeight() * 1.1f + 24;
        if (vertical)
        {
            const int bh = juce::jmin (56, (r.getHeight() - 20) / 3);
            for (auto& b : bands) { b.setBounds (r.removeFromTop (bh)); r.removeFromTop (10); b.fontHeight = 15.0f; }
        }
        else
        {
            auto row = r.removeFromTop (juce::jmin (52, r.getHeight()));
            const int bw = (row.getWidth() - 12) / 3;
            for (auto& b : bands) { b.setBounds (row.removeFromLeft (bw)); row.removeFromLeft (6); b.fontHeight = 14.0f; }
        }
    };

    auto& oo = modules[mOnOff];
    oo.addAndMakeVisible (freezeButton);
    oo.addAndMakeVisible (onButton);
    oo.layout = [this] (Rect r)
    {
        if (r.getHeight() >= 120)
        {
            freezeButton.setBounds (r.removeFromTop (48));
            r.removeFromTop (10);
            onButton.setBounds (r);
        }
        else
        {
            freezeButton.setBounds (r.removeFromLeft (juce::jmax (64, r.getWidth() * 36 / 100)));
            r.removeFromLeft (8);
            onButton.setBounds (r);
        }
        onButton.fontHeight = juce::jlimit (14.0f, 20.0f, onButton.getWidth() / 9.0f);
    };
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

Rect SpiralContent::moduleRect (int l, int m) const
{
    const auto node = proc.apvts.state.getChildWithName (kModulesNode).getChildWithName ("L" + juce::String (l));
    if (node.isValid())
    {
        const auto parts = juce::StringArray::fromTokens (node.getProperty ("m" + juce::String (m)).toString(), " ", "");
        if (parts.size() == 4)
        {
            Rect r (parts[0].getIntValue(), parts[1].getIntValue(), parts[2].getIntValue(), parts[3].getIntValue());
            const Rect area (0, headerH, designW, designH - headerH);
            if (area.contains (r) && r.getWidth() >= modules[m].minW && r.getHeight() >= modules[m].minH) return r;
        }
    }
    return kDefaults[l][m];
}

void SpiralContent::storeModuleRects()
{
    auto all = proc.apvts.state.getOrCreateChildWithName (kModulesNode, nullptr);
    auto node = all.getOrCreateChildWithName ("L" + juce::String (layout()), nullptr);
    for (int m = 0; m < numModules; ++m)
    {
        const auto r = modules[m].getBounds();
        node.setProperty ("m" + juce::String (m), juce::String (r.getX()) + " " + juce::String (r.getY()) + " "
                                                 + juce::String (r.getWidth()) + " " + juce::String (r.getHeight()), nullptr);
    }
}

void SpiralContent::resetModuleRects()
{
    auto all = proc.apvts.state.getChildWithName (kModulesNode);
    if (all.isValid())
    {
        auto node = all.getChildWithName ("L" + juce::String (layout()));
        if (node.isValid()) all.removeChild (node, nullptr);
    }
    resized();
}

void SpiralContent::setEditing (bool e)
{
    editing = e;
    lockButton.setToggleState (e, juce::dontSendNotification);
    lockButton.setTooltip (e ? "Lock the layout" : "Unlock to move and resize the modules");
    resetButton.setVisible (e);
    layoutEditor.setVisible (e);
    if (e) layoutEditor.toFront (false);
    repaint();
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

void SpiralContent::savePreset()
{
    auto& pm = proc.presets;
    if (! pm.currentIsFactory() && pm.saveCurrent()) return;
    dialog.show ("Save preset as", pm.currentIsFactory() ? pm.currentName() + " 2" : pm.currentName(), true, "Save",
                 [this] (juce::String name) { proc.presets.saveAs (name); });
}

void SpiralContent::showPresetMenu()
{
    auto& pm = proc.presets;
    const auto list = pm.entries();
    const int cur = pm.currentIndex();

    juce::PopupMenu m;
    m.setLookAndFeel (&look);
    m.addSectionHeader ("Factory");
    bool userHeader = false;
    for (int i = 0; i < list.size(); ++i)
    {
        if (! list[i].factory && ! userHeader) { m.addSectionHeader ("Your presets"); userHeader = true; }
        m.addItem (1 + i, list[i].name, true, i == cur);
    }
    m.addSeparator();
    const bool user = ! pm.currentIsFactory();
    m.addItem (1001, "Save", user);
    m.addItem (1002, juce::String::fromUTF8 ("Save as\xe2\x80\xa6"));
    m.addItem (1003, juce::String::fromUTF8 ("Rename\xe2\x80\xa6"), user);
    m.addItem (1004, juce::String::fromUTF8 ("Delete\xe2\x80\xa6"), user);
    m.addSeparator();
    m.addItem (1005, "Show presets folder");

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBox),
        [safe = juce::Component::SafePointer<SpiralContent> (this), list] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& p = safe->proc.presets;
            if (r >= 1 && r <= list.size()) { p.load (list[r - 1]); return; }
            switch (r)
            {
                case 1001: p.saveCurrent(); break;
                case 1002:
                    safe->dialog.show ("Save preset as", p.currentName() + (p.currentIsFactory() ? " 2" : ""), true, "Save",
                                       [safe] (juce::String n) { if (safe != nullptr) safe->proc.presets.saveAs (n); });
                    break;
                case 1003:
                    safe->dialog.show ("Rename preset", p.currentName(), true, "Rename",
                                       [safe] (juce::String n) { if (safe != nullptr) safe->proc.presets.renameCurrent (n); });
                    break;
                case 1004:
                    safe->dialog.show ("Delete \"" + p.currentName() + "\"?", {}, false, "Delete",
                                       [safe] (juce::String) { if (safe != nullptr) safe->proc.presets.deleteCurrent(); });
                    break;
                case 1005:
                {
                    auto f = PresetManager::folder();
                    f.createDirectory();
                    f.startAsProcess();
                    break;
                }
                default: break;
            }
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
    const bool phaseBefore = onButton.blinkPhase;
    onButton.blinkPhase = (juce::Time::getMillisecondCounter() / 500) % 2 == 0;
    set (onButton, fxOn);
    if (fxOn && phaseBefore != onButton.blinkPhase) onButton.repaint();
    set (freezeButton, param (ParamID::freeze) > 0.5f);
    const char* bandIds[3] = { ParamID::low, ParamID::mid, ParamID::hi };
    for (int i = 0; i < 3; ++i) set (bands[i], param (bandIds[i]) > 0.5f);
    const bool smooth = param (ParamID::padLayout) > 0.5f, snap = param (ParamID::snap) > 0.5f;
    layoutToggle.setButtonText (smooth ? "Smooth" : "Equal");
    set (layoutToggle, true);
    snapButton.setButtonText (snap ? "Snap: beats" : "Snap: free");
    set (snapButton, ! snap);

    const auto& pm = proc.presets;
    presetBox.setButtonText (pm.currentName() + (pm.isDirty() ? "*" : "") + juce::String::fromUTF8 ("  \xe2\x96\xbe"));

    const auto t = juce::String (proc.hostBpm.load(), 2) + juce::String::fromUTF8 (" BPM \xc2\xb7 Live sync");
    if (t != bpmText) { bpmText = t; repaint (bpmArea); }
    strip.refreshIfChanged();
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
    if (! editing)
    {
        g.setColour (c.dim);
        g.setFont (f.display (11.5f));
        g.drawText (bpmText, bpmArea, layout() == 1 ? juce::Justification::centredLeft : juce::Justification::centredRight);
    }
}

// ◀ [preset] ▶ (Save) from x, returns the right edge.
static int placePresets (int x, spiral::ui::Pill& prev, spiral::ui::Pill& box, spiral::ui::Pill& next, spiral::ui::Pill* save)
{
    prev.setBounds (x, 10, 32, 32); x += 32 + 8;
    box.setBounds (x, 10, 210, 32);  x += 210 + 8;
    next.setBounds (x, 10, 32, 32); x += 32;
    if (save != nullptr) { x += 10; save->setBounds (x, 10, 64, 32); x += 64; }
    return x;
}

void SpiralContent::placeHeader()
{
    header = { 0, 0, designW, headerH };
    menuButton.setBounds (designW - 18 - 150, 10, 150, 32);
    lockButton.setBounds (menuButton.getX() - 10 - 32, 10, 32, 32);
    const int presetsW = 32 + 8 + 210 + 8 + 32 + 10 + 64;

    switch (layout())
    {
        case 1:   // SPIRAL, BPM | presets, lock, menu
            titleArea = { 18, 0, 170, headerH };
            bpmArea = { 180, 0, 230, headerH };
            placePresets (lockButton.getX() - 14 - presetsW, presetPrev, presetBox, presetNext, &saveButton);
            resetButton.setBounds (bpmArea.getX(), 10, 130, 32);
            break;
        case 2:   // presets | SPIRAL | BPM, Save, lock, menu
            placePresets (18, presetPrev, presetBox, presetNext, nullptr);
            titleArea = { 400, 0, 400, headerH };
            saveButton.setBounds (lockButton.getX() - 10 - 64, 10, 64, 32);
            bpmArea = { saveButton.getX() - 14 - 210, 0, 210, headerH };
            resetButton.setBounds (bpmArea.getRight() - 130, 10, 130, 32);
            break;
        default:  // SPIRAL | presets | BPM, lock, menu
            titleArea = { 18, 0, 180, headerH };
            placePresets (600 - presetsW / 2 - 20, presetPrev, presetBox, presetNext, &saveButton);
            bpmArea = { lockButton.getX() - 14 - 200, 0, 200, headerH };
            resetButton.setBounds (bpmArea.getRight() - 130, 10, 130, 32);
            break;
    }
}

void SpiralContent::resized()
{
    placeHeader();
    const int l = layout();
    for (int m = 0; m < numModules; ++m)
    {
        modules[m].setBounds (moduleRect (l, m));
        modules[m].resized();   // lay out its children even when its size did not change
    }
    layoutEditor.area = { 4, headerH + 4, designW - 8, designH - headerH - 8 };
    layoutEditor.setBounds (0, headerH, designW, designH - headerH);
    dialog.setBounds (getLocalBounds());
    if (editing) layoutEditor.toFront (false);
    if (dialog.isVisible()) dialog.toFront (false);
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
