// X-Pad tests: maths vs. the prototype, and the touch / latch / commit rules.
#include "../Source/XPad.h"
#include <cstdio>
#include <cstdlib>
using namespace spiral;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
int main (int argc, char** argv)
{
    FILE* f = fopen (argv[1], "r"); double bpm, fr, ms; int sm, sn, n = 0; double worst = 0;
    while (fscanf (f, "%lf %d %d %lf %lf", &bpm, &sm, &sn, &fr, &ms) == 5)
    { auto r = XPad::at (fr, sn, sm, bpm); worst = std::max (worst, std::abs (r.ms - ms) / ms); ++n; }
    printf ("X-Pad maths: %d points vs prototype, worst relative diff %.2g\n", n, worst);
    CHECK (n > 1000 && worst < 1e-9);

    XPadLogic x; XPadLogic::In in; in.bpm = 120; in.beat = 5; in.timeMs = 242;
    auto o = x.step (in);                       CHECK (! o.effectOn && std::abs (o.ms - 250) < 1e-9 && o.pad == 4);
    // momentary touch while FX off
    in.touch = true; in.pos = 0.95; o = x.step (in);   CHECK (o.effectOn && o.momentary && o.pad == 9 && std::abs (o.ms - 4000) < 1e-9);
    in.touch = false; o = x.step (in);                 CHECK (! o.effectOn && o.commit && o.commitBeat == 10);
    CHECK (std::abs (o.ms - 4000) < 1e-9);             // time stays where the finger left
    in.beat = 10; o = x.step (in);                     CHECK (! o.commit && std::abs (o.ms - 4000) < 1e-9 && o.pad == 9);
    // latch: ON pressed while holding
    in.touch = true; in.pos = 0.05; o = x.step (in);   CHECK (o.effectOn && o.momentary && o.pad == 0 && o.ms == 10);
    in.onParam = true; o = x.step (in);                CHECK (o.effectOn && ! o.momentary);
    in.touch = false; o = x.step (in);                 CHECK (o.effectOn && o.commit && o.commitBeat == XPad::beatRes);
    // FX on: touching only changes time
    in.beat = 1; x.step (in);
    in.touch = true; in.pos = 0.35; o = x.step (in);   CHECK (o.effectOn && ! o.momentary && o.pad == 3);
    in.touch = false; o = x.step (in);                 CHECK (o.effectOn);
    // free slide commits Free + ms
    in.snap = false; in.touch = true; in.pos = 0.40; o = x.step (in); CHECK (o.pad == -1 && o.ms > 125 && o.ms < 250);
    double held = o.ms; in.touch = false; o = x.step (in);
    CHECK (o.commit && o.commitBeat == XPad::beatFree && std::abs (o.commitTime - held) < 1e-9);
    // tempo follows: beat 1/2 at 124 BPM
    in.beat = 5; in.bpm = 124; in.timeMs = held; o = x.step (in); CHECK (std::abs (o.ms - 30000.0 / 124) < 1e-9);
    printf (fails ? "X-Pad logic: %d FAILED\n" : "X-Pad logic: all checks passed\n", fails);
    return fails ? 1 : 0;
}
