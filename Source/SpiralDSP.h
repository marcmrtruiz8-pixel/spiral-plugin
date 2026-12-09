// Spiral DSP engine: C++ port of the validated web prototype (SpiralDSP class).
// Framework-free so it can be unit tested on any machine.
//
// Signal chain (per channel):
//   3-band split (LR4 at 250 Hz / 2.5 kHz) -> band send -> input gate (8 ms)
//   -> delay line (up to 8 s) read with a two-stage log glide of the delay time
//   -> 2 diffusion all-passes -> loop low-pass (Colour) -> loop high-pass 120 Hz
//   -> soft clip back into the line. Output = soft clip((dry*x + wet*loop) * vol).
//
// Improvements over the prototype (same character):
//   * 4-point Hermite (cubic) interpolation on the delay read (linear kept for tests)
//   * every continuous parameter is smoothed per sample (no zipper noise / clicks)
//   * band switches are crossfaded instead of hard switched
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace spiral
{

struct Params
{
    float timeMs     = 242.0f;   // 10 .. 8000
    float glideMs    = 180.0f;   // "Pitch speed" 20 .. 1500
    float depth      = 0.6f;     // 0 .. 1
    bool  on         = false;
    bool  freeze     = false;
    bool  bands[3]   = { true, true, true };
    float fbMax      = 0.93f;    // "Tail" 0.6 .. 0.995
    float diffusion  = 0.5f;     // 0 .. 1
    float colourHz   = 6466.0f;  // 1200 .. 16000 (prototype tone 0.65)
    float width      = 0.3f;     // 0 .. 1
    float volume     = 0.85f;    // 0 .. 1.2
};

// Live values for the visualiser (written by the audio thread).
struct Meter
{
    std::atomic<float> ms   { 242.0f };
    std::atomic<float> rate { 1.0f };
    std::atomic<float> level{ 0.0f };
    std::atomic<float> input{ 0.0f };   // RMS of the incoming audio (the visual spawns echoes from it)
};

class SpiralDSP
{
public:
    static constexpr double kMaxDelaySeconds = 8.0;

    bool cubic = true;      // false = prototype-exact linear interpolation (tests)
    bool smoothing = true;  // false = prototype-exact parameter jumps (tests)

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        N = (int) std::ceil (sr * (kMaxDelaySeconds + 0.5)) + 8;
        for (auto& b : buf) b.assign ((size_t) N, 0.0f);
        w = 0;

        for (int c = 0; c < 2; ++c)
        {
            xo[c][0] = makeBiquad (false, 250.0);
            xo[c][1] = makeBiquad (false, 250.0);
            xo[c][2] = makeBiquad (true, 2500.0);
            xo[c][3] = makeBiquad (true, 2500.0);
        }

        const double apMs[2][2] = { { 3.1, 4.7 }, { 3.6, 5.3 } };
        for (int c = 0; c < 2; ++c)
        {
            apLen[c] = 0;
            for (int k = 0; k < 2; ++k)
            {
                ap[c][k].b.assign ((size_t) std::lround (apMs[c][k] * sr / 1000.0), 0.0f);
                ap[c][k].i = 0;
                apLen[c] += (double) ap[c][k].b.size();
            }
        }

        const double d0 = p.timeMs * sr / 1000.0;
        for (int c = 0; c < 2; ++c)
        {
            cur[c] = d0;
            l1[c] = l2[c] = std::log (d0);
            lp[c] = hs[c] = 0.0;
        }
        gate = 0.0;
        snapSmoothers();
    }

    void reset()
    {
        for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f);
        for (int c = 0; c < 2; ++c)
        {
            for (auto& f : xo[c]) f.x1 = f.x2 = f.y1 = f.y2 = 0.0;
            for (auto& a : ap[c]) std::fill (a.b.begin(), a.b.end(), 0.0f);
            lp[c] = hs[c] = 0.0;
        }
        gate = 0.0;
    }

    void setParams (const Params& np) { p = np; }
    const Params& params() const { return p; }

    // Jump all smoothed values to their targets (use after prepare / state load).
    void snapSmoothers()
    {
        computeTargets();
        sDepthFb = tFb; sWet = tWet; sDry = tDry; sLpa = tLpa; sGap = tGap; sVol = tVol;
        for (int k = 0; k < 3; ++k) sBand[k] = p.bands[k] ? 1.0 : 0.0;
    }

    Meter meter;

    void process (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        computeTargets();

        const double a  = 1.0 - std::exp (-1.0 / std::max (1.0, p.glideMs * 0.5 * sr / 1000.0));
        const double gT = (p.on && ! p.freeze) ? 1.0 : 0.0;
        const double ga = 1.0 - std::exp (-1.0 / (0.008 * sr));
        const double hpa = 1.0 - std::exp (-2.0 * M_PI * 120.0 / sr);
        const double sa = smoothing ? 1.0 - std::exp (-1.0 / (0.02 * sr)) : 1.0; // 20 ms
        const double ba = smoothing ? ga : 1.0;                                     // 8 ms band fades

        const double base = (double) p.timeMs * sr / 1000.0;
        const double tgt[2] = { base, base * (1.0 + 0.035 * p.width) };
        const double lt[2]  = { std::log (std::min (tgt[0], (double) N - 4.0)),
                                std::log (std::min (tgt[1], (double) N - 4.0)) };
        const double c0 = cur[0];
        double lv = 0.0, wetSum = 0.0, inSum = 0.0;

        for (int i = 0; i < n; ++i)
        {
            gate += (gT - gate) * ga;
            sDepthFb += (tFb  - sDepthFb) * sa;
            sWet     += (tWet - sWet) * sa;
            sDry     += (tDry - sDry) * sa;
            sLpa     += (tLpa - sLpa) * sa;
            sGap     += (tGap - sGap) * sa;
            sVol     += (tVol - sVol) * sa;
            for (int k = 0; k < 3; ++k)
                sBand[k] += ((p.bands[k] ? 1.0 : 0.0) - sBand[k]) * ba;

            for (int c = 0; c < 2; ++c)
            {
                const double x = c ? inR[i] : inL[i];
                inSum += x * x;
                auto& f = xo[c];
                const double lo = run (f[1], run (f[0], x));
                const double hi = run (f[3], run (f[2], x));
                const double mi = x - lo - hi;
                const double send = sBand[0] * lo + sBand[1] * mi + sBand[2] * hi;

                l1[c] += (lt[c] - l1[c]) * a;
                l2[c] += (l1[c] - l2[c]) * a;
                double cu = cur[c];
                double st = std::exp (l2[c]) - cu;
                if (st > 0.75) st = 0.75;   // pitch never below x0.25
                if (st < -3.0) st = -3.0;   // pitch never above x4
                cu += st;
                cur[c] = cu;

                double rd = cu - apLen[c];
                if (rd < 3.0) rd = 3.0;
                double pos = (double) w - rd;
                if (pos < 0) pos += N;
                const int i0 = (int) pos;
                const double fr = pos - i0;
                const auto& bf = buf[(size_t) c];
                double y;
                if (cubic)
                {
                    const int im = (i0 - 1 + N) % N, i1 = (i0 + 1) % N, i2 = (i0 + 2) % N;
                    const double ym = bf[(size_t) im], y0 = bf[(size_t) i0], y1 = bf[(size_t) i1], y2 = bf[(size_t) i2];
                    const double c1 = 0.5 * (y1 - ym);
                    const double c2 = ym - 2.5 * y0 + 2.0 * y1 - 0.5 * y2;
                    const double c3 = 0.5 * (y2 - ym) + 1.5 * (y0 - y1);
                    y = ((c3 * fr + c2) * fr + c1) * fr + y0;
                }
                else
                {
                    const int i1 = (i0 + 1) % N;
                    y = bf[(size_t) i0] + (bf[(size_t) i1] - bf[(size_t) i0]) * fr;
                }

                for (auto& apf : ap[c])
                {
                    const double bv = apf.b[(size_t) apf.i];
                    const double o = -sGap * y + bv;
                    apf.b[(size_t) apf.i] = (float) (y + sGap * o);
                    if (++apf.i >= (int) apf.b.size()) apf.i = 0;
                    y = o;
                }

                lp[c] += (y - lp[c]) * sLpa;
                double t = lp[c];
                hs[c] += (t - hs[c]) * hpa;
                t -= hs[c];

                buf[(size_t) c][(size_t) w] = (float) (send * gate + softClip (t * sDepthFb));
                const double out = softClip ((sDry * x + sWet * t) * sVol);
                (c ? outR : outL)[i] = (float) out;
                lv += t * t;
            }
            wetSum += sWet;
            if (++w >= N) w = 0;
        }

        if (n > 0)
        {
            meter.ms.store ((float) (cur[0] / sr * 1000.0), std::memory_order_relaxed);
            meter.rate.store ((float) (1.0 - (cur[0] - c0) / n), std::memory_order_relaxed);
            meter.level.store ((float) (std::sqrt (lv / (2.0 * n)) * wetSum / n), std::memory_order_relaxed);
            meter.input.store ((float) std::sqrt (inSum / (2.0 * n)), std::memory_order_relaxed);
        }
    }

    double currentDelayMs (int ch = 0) const { return cur[ch] / sr * 1000.0; }

private:
    struct Biquad { double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
    struct AllPass { std::vector<float> b; int i = 0; };

    Biquad makeBiquad (bool hp, double fHz) const
    {
        const double wv = 2.0 * M_PI * fHz / sr, c = std::cos (wv);
        const double al = std::sin (wv) / (2.0 * M_SQRT1_2), a0 = 1.0 + al;
        const double b0 = hp ? (1.0 + c) / 2.0 : (1.0 - c) / 2.0;
        const double b1 = hp ? -(1.0 + c) : 1.0 - c;
        Biquad f;
        f.b0 = b0 / a0; f.b1 = b1 / a0; f.b2 = b0 / a0; f.a1 = -2.0 * c / a0; f.a2 = (1.0 - al) / a0;
        return f;
    }

    static inline double run (Biquad& f, double x)
    {
        const double y = f.b0 * x + f.b1 * f.x1 + f.b2 * f.x2 - f.a1 * f.y1 - f.a2 * f.y2;
        f.x2 = f.x1; f.x1 = x; f.y2 = f.y1; f.y1 = y;
        return y;
    }

    static inline double softClip (double x)
    {
        if (x > 3.0) return 1.0;
        if (x < -3.0) return -1.0;
        const double q = x * x;
        return x * (27.0 + q) / (27.0 + 9.0 * q);
    }

    void computeTargets()
    {
        const double d = p.depth;
        tFb  = p.freeze ? 1.0 : (0.2 + (p.fbMax - 0.2) * std::sqrt (d));
        tWet = p.freeze ? 1.0 : std::min (1.0, d * 1.4);
        tDry = 1.0 - 0.45 * d * d;
        tLpa = 1.0 - std::exp (-2.0 * M_PI * std::min ((double) p.colourHz, 0.45 * sr) / sr);
        tGap = 0.62 * p.diffusion;
        tVol = p.volume;
    }

    Params p;
    double sr = 44100.0;
    int N = 0, w = 0;
    std::array<std::vector<float>, 2> buf;
    Biquad xo[2][4] {};
    AllPass ap[2][2];
    double apLen[2] {};
    double cur[2] {}, l1[2] {}, l2[2] {}, lp[2] {}, hs[2] {};
    double gate = 0.0;

    double tFb = 0, tWet = 0, tDry = 1, tLpa = 0, tGap = 0, tVol = 0.85;
    double sDepthFb = 0, sWet = 0, sDry = 1, sLpa = 0, sGap = 0, sVol = 0.85;
    double sBand[3] { 1, 1, 1 };
};

} // namespace spiral
