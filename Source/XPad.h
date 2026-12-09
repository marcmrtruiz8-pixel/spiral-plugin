// X-Pad behaviour, ported from the web prototype. Framework-free (unit tested).
//
// Strip of 10 pads: pad 0 = RES (10 ms), pads 1..9 = 1/16, 1/8, 1/4, 1/2, 3/4, 1, 2, 4, 8 beats.
// Layout "Equal": same-size boxes. Layout "Smooth": each pad at its true log position, so the
// same finger distance always gives the same pitch change.
// Snap on: the finger jumps to the nearest pad. Snap off: log glide between neighbouring pads.
//
// Touch rules (as on the mixer):
//   FX off -> touching switches the Spiral on while held, lifting releases it (tail rings out).
//   FX on  -> the X-Pad only changes the time; the effect stays on after lifting.
//   Pressing ON/OFF while holding a momentary touch latches it (stays on after lifting).
//   The time chosen on the pad stays after lifting (committed to Beat/Time).
#pragma once

#include <algorithm>
#include <cmath>

namespace spiral
{

struct XPad
{
    static constexpr int numPads = 10;
    static constexpr double margin = 0.045;  // Smooth layout: free space at both ends

    // Beat parameter choices: 0 Free, 1 RES, 2.. = 1/16 .. 8 (same order as the pads).
    static constexpr int beatFree = 0, beatRes = 1, numBeatChoices = 11;

    static double beatsOfChoice (int beatIndex)
    {
        static const double b[] = { 0, 0, 1.0 / 16, 1.0 / 8, 1.0 / 4, 1.0 / 2, 3.0 / 4, 1, 2, 4, 8 };
        return (beatIndex >= 2 && beatIndex < numBeatChoices) ? b[beatIndex] : 0.0;
    }

    static double beatToMs (int beatIndex, double bpm, double freeMs)
    {
        if (beatIndex == beatRes) return 10.0;
        if (beatIndex < 2 || beatIndex >= numBeatChoices) return std::clamp (freeMs, 10.0, 8000.0);
        return std::clamp (beatsOfChoice (beatIndex) * 60000.0 / std::max (1.0, bpm), 10.0, 8000.0);
    }

    static int padToBeat (int pad) { return pad == 0 ? beatRes : pad + 1; }
    static int beatToPad (int beatIndex) { return beatIndex == beatRes ? 0 : (beatIndex >= 2 ? beatIndex - 1 : -1); }
    static double padMs (int pad, double bpm) { return beatToMs (padToBeat (pad), bpm, 0.0); }

    // Centre of each pad across the strip, 0..1.
    static void positions (bool smooth, double bpm, double out[numPads])
    {
        if (! smooth)
        {
            for (int j = 0; j < numPads; ++j) out[j] = (j + 0.5) / numPads;
            return;
        }
        const double a = std::log (padMs (0, bpm)), b = std::log (padMs (numPads - 1, bpm));
        for (int j = 0; j < numPads; ++j)
            out[j] = margin + (1.0 - 2.0 * margin) * (std::log (padMs (j, bpm)) - a) / std::max (1e-9, b - a);
    }

    static int nearestPad (double f, const double pos[numPads])
    {
        int best = 0;
        for (int j = 1; j < numPads; ++j)
            if (std::abs (pos[j] - f) < std::abs (pos[best] - f)) best = j;
        return best;
    }

    struct Result { double ms; int pad; };  // pad = -1 when between pads (free slide)

    static Result at (double f, bool snap, bool smooth, double bpm)
    {
        double pos[numPads];
        positions (smooth, bpm, pos);
        f = std::clamp (f, 0.0, 1.0);
        if (snap)
        {
            const int j = nearestPad (f, pos);
            return { padMs (j, bpm), j };
        }
        int j0 = 0;
        while (j0 < numPads - 2 && f > pos[j0 + 1]) ++j0;
        const int j1 = j0 + 1;
        const double t = std::clamp ((f - pos[j0]) / (pos[j1] - pos[j0]), 0.0, 1.0);
        if (t < 0.002) return { padMs (j0, bpm), j0 };
        if (t > 0.998) return { padMs (j1, bpm), j1 };
        return { std::exp (std::log (padMs (j0, bpm)) * (1 - t) + std::log (padMs (j1, bpm)) * t), -1 };
    }
};

// Per-block X-Pad state machine (runs on the audio thread).
class XPadLogic
{
public:
    struct In
    {
        bool onParam = false, touch = false, snap = true, smooth = false;
        double pos = 0.5, bpm = 120.0;
        int beat = 5;
        double timeMs = 242.0;
    };
    struct Out
    {
        bool effectOn = false;  // what the DSP gets as ON
        bool momentary = false; // held without latch
        double ms = 242.0;      // delay time the DSP gets
        int pad = -1;           // highlighted pad (-1 none)
        bool commit = false;    // touch just ended: write these to Beat/Time
        int commitBeat = 0;
        double commitTime = 0.0;
    };

    Out step (const In& in)
    {
        Out o;
        if (in.touch && ! prevTouch) { momentary = ! in.onParam; sticky = false; }

        if (in.touch)
        {
            const auto r = XPad::at (in.pos, in.snap, in.smooth, in.bpm);
            lastMs = r.ms; lastPad = r.pad;
            o.ms = r.ms; o.pad = r.pad;
        }
        else
        {
            if (prevTouch)
            {
                o.commit = true;
                o.commitBeat = lastPad >= 0 ? XPad::padToBeat (lastPad) : XPad::beatFree;
                o.commitTime = lastPad >= 0 ? in.timeMs : lastMs;
                const bool same = o.commitBeat == in.beat && (lastPad >= 0 || std::abs (o.commitTime - in.timeMs) < 0.01);
                if (! same) { sticky = true; stickyBeat = in.beat; stickyTime = in.timeMs; }
                momentary = false;
            }
            else if (sticky && (in.beat != stickyBeat || std::abs (in.timeMs - stickyTime) > 0.01))
            {
                sticky = false;  // Beat/Time changed (our commit or the user): params rule again
            }

            if (sticky) { o.ms = lastMs; o.pad = lastPad; }
            else        { o.ms = XPad::beatToMs (in.beat, in.bpm, in.timeMs); o.pad = XPad::beatToPad (in.beat); }
        }

        if (o.pad < 0 && std::abs (o.ms - 10.0) < 0.5) o.pad = 0;
        o.effectOn = in.onParam || (in.touch && momentary);
        o.momentary = in.touch && momentary && ! in.onParam;
        prevTouch = in.touch;
        return o;
    }

private:
    bool prevTouch = false, momentary = false, sticky = false;
    int lastPad = -1, stickyBeat = 0;
    double lastMs = 242.0, stickyTime = 0.0;
};

} // namespace spiral
