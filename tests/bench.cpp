// CPU benchmark: how many times faster than real time the engine runs (stereo, 48 kHz, worst case settings).
#include "../Source/SpiralDSP.h"
#include <chrono>
#include <cstdio>
#include <vector>
int main()
{
    const double sr = 48000; const int B = 128, seconds = 60;
    spiral::SpiralDSP d; spiral::Params p; p.on = true; p.depth = 1.0f; p.diffusion = 1.0f; p.fbMax = 0.995f;
    d.setParams (p); d.prepare (sr);
    std::vector<float> in (B), out1 (B), out2 (B);
    unsigned s = 1;
    const auto t0 = std::chrono::steady_clock::now();
    const int blocks = (int) (sr * seconds / B);
    for (int b = 0; b < blocks; ++b)
    {
        for (auto& x : in) { s = s * 1664525u + 1013904223u; x = (float) ((s >> 9) / 4194304.0 - 1.0) * 0.3f; }
        if (b % 200 == 0) { p.timeMs = p.timeMs > 100 ? 31.25f : 2000.0f; d.setParams (p); }   // constant pitch slides
        d.process (in.data(), in.data(), out1.data(), out2.data(), B);
    }
    const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    const double rt = seconds / secs;
    printf ("DSP: %d s of stereo audio in %.3f s = %.0fx real time (%.2f %% of one core)\n", seconds, secs, rt, 100.0 / rt);
    return rt > 20 ? 0 : 1;   // fail if the engine would use more than 5 % of a core
}
