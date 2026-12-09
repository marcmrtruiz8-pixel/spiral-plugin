#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace spiral::ui
{

// The three colour themes. Each layout has its own by default, but any combination works.
struct Theme
{
    juce::String name;
    juce::Colour bg, header, panel, panel2, edge, edgeHover, ink, dim;
    juce::Colour accent, accentInk, accentSoft;   // accentSoft: secondary readout text
    juce::Colour onColour, onInk, freeze, freezeInk;
    juce::Colour knobBody, knobTrack, knobCap, knobCapEdge, knobPointer;
    juce::Colour padBg, padLine, screen, valueBg;
    bool sketch = false;   // the plain "not designed yet" look: square, black and white, Arial
};

inline const Theme& theme (int index)
{
    using C = juce::Colour;
    static const Theme themes[4] = {
        { "Booth",
          C (0xff0b0c0e), C (0xff121418), C (0xff16181c), C (0xff1e2126), C (0xff2c3037), C (0xff4a505a), C (0xffefede8), C (0xffa0a5ad),
          C (0xffffd400), C (0xff1f1a00), C (0xffc9a93a),
          C (0xffd42a20), C (0xffffffff), C (0xffe9f4ff), C (0xff0b1a28),
          C (0xff0c0d0f), C (0xff2a2d33), C (0xff25282e), C (0xff3a3f47), C (0xffffffff),
          C (0xff111317), C (0xff24272d), C (0xff000000), C (0xff0a0a0b) },
        { "Daylight",
          C (0xfff3f1ec), C (0xffebe8e1), C (0xffffffff), C (0xfff0eee9), C (0xffd9d5cc), C (0xffb9b4a8), C (0xff1d1f23), C (0xff5c6169),
          C (0xffe8590c), C (0xff1a0b00), C (0xffb5743f),
          C (0xffc92a1e), C (0xffffffff), C (0xff1d3a57), C (0xffffffff),
          C (0xffe7e4dd), C (0xffd6d2c9), C (0xfffbfaf8), C (0xffc9c4b9), C (0xff1d1f23),
          C (0xfff7f6f2), C (0xffe1ddd4), C (0xff000000), C (0xfff7f6f2) },
        { "Midnight",
          C (0xff0b1222), C (0xff0f1830), C (0xff131c33), C (0xff1a2540), C (0xff26324f), C (0xff3d4d73), C (0xffe8eefc), C (0xff93a0bd),
          C (0xff38d6ff), C (0xff00222e), C (0xff3f9bb5),
          C (0xffe0337a), C (0xffffffff), C (0xffe9f4ff), C (0xff0b1a28),
          C (0xff0a1020), C (0xff24304d), C (0xff1c2742), C (0xff33436a), C (0xffffffff),
          C (0xff0e1629), C (0xff1f2a45), C (0xff000000), C (0xff081020) },
        { "Sketch",
          C (0xffffffff), C (0xffffffff), C (0xffffffff), C (0xffffffff), C (0xff000000), C (0xff555555), C (0xff000000), C (0xff222222),
          C (0xff000000), C (0xffffffff), C (0xff555555),
          C (0xff000000), C (0xffffffff), C (0xff000000), C (0xffffffff),
          C (0xffffffff), C (0xff000000), C (0xffffffff), C (0xff000000), C (0xff000000),
          C (0xffffffff), C (0xff000000), C (0xff000000), C (0xffffffff), true },
    };
    return themes[juce::jlimit (0, 3, index)];
}

// Michroma (displays, titles) + Manrope (text), embedded in the plugin.
class Fonts
{
public:
    Fonts();
    juce::Font display (float height) const;                 // Michroma
    juce::Font text (float height, int weight = 400) const;  // Manrope 400 / 600 / 700
    juce::Typeface::Ptr manropeRegular() const { return regular; }

private:
    juce::Typeface::Ptr michroma, regular, semibold, bold;
};

} // namespace spiral::ui
