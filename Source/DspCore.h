#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <atomic>
#include "Params.h"

namespace tc
{
constexpr float kPi = 3.14159265358979323846f;
inline float dB2lin(float d) { return std::pow(10.f, d * 0.05f); }
inline float lin2dB(float x) { return 20.f * std::log10(std::max(x, 1e-9f)); }
inline float tcCoef(float ms, double sr) { return ms <= 0.f ? 0.f : (float) std::exp(-1.0 / (0.001 * (double) ms * sr)); }
inline float lpAlpha(float fc, double sr) { return 1.f - std::exp(-2.f * kPi * std::min(fc, (float) (0.45 * sr)) / (float) sr); }
inline float flushDenormal(float x) { return std::abs(x) < 1e-20f ? 0.f : x; }

struct Ctx
{
    double sr = 44100.0;
    double bpm = 120.0;
    bool active = true;     // module activé (utilisé par les modules qui tournent toujours)
};

class Module
{
public:
    virtual ~Module() = default;
    virtual void prepare(double sampleRate, int maxBlock) = 0;
    virtual void reset() = 0;
    virtual void process(float* L, float* R, int n, const float* p, const Ctx& c) = 0;
    virtual bool alwaysRun() const { return false; }   // modules à latence : toujours dans le chemin
    virtual bool isTail() const { return false; }      // modules à queue (delay/verb/haze)
    virtual int latency(double /*sr*/) const { return 0; }
    std::atomic<float> meter { 0.f };                   // réduction de gain (dB, positif)
};

// ------------------------------------------------------------------ ligne à retard
struct DelayLine
{
    std::vector<float> b;
    int mask = 0, w = 0;
    void init(int minSize)
    {
        int n = 8;
        while (n < minSize + 8) n <<= 1;
        b.assign((size_t) n, 0.f); mask = n - 1; w = 0;
    }
    void clear() { std::fill(b.begin(), b.end(), 0.f); w = 0; }
    inline void push(float x) { b[(size_t) w] = x; w = (w + 1) & mask; }
    inline float tap(int d) const { return b[(size_t) ((w - 1 - d) & mask)]; }   // d>=0 entier, 0 = dernier
    inline float readLin(float d) const
    {
        d = std::max(d, 0.f);
        const int i = (int) d; const float f = d - (float) i;
        const float a = b[(size_t) ((w - 1 - i) & mask)], c = b[(size_t) ((w - 2 - i) & mask)];
        return a + (c - a) * f;
    }
    inline float read(float d) const   // Hermite cubique, d >= 1
    {
        d = std::max(d, 1.f);
        const int i = (int) d; const float t = d - (float) i;
        const float y0 = b[(size_t) ((w - i) & mask)];       // retard i-1
        const float y1 = b[(size_t) ((w - 1 - i) & mask)];   // retard i
        const float y2 = b[(size_t) ((w - 2 - i) & mask)];
        const float y3 = b[(size_t) ((w - 3 - i) & mask)];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }
};

// ------------------------------------------------------------------ biquad (RBJ)
struct BQ
{
    enum Type { LP, HP, BP, Peak, LowShelf, HighShelf };
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] = { 0, 0 }, z2[2] = { 0, 0 };
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    inline float run(int c, float x)
    {
        const double xd = x;
        const double y = b0 * xd + z1[c];
        z1[c] = b1 * xd - a1 * y + z2[c];
        z2[c] = b2 * xd - a2 * y;
        return (float) y;
    }
    void set(Type t, double sr, double f, double q, double gdb = 0.0)
    {
        f = std::min(std::max(f, 10.0), 0.49 * sr);
        q = std::max(q, 0.05);
        const double w0 = 2.0 * 3.14159265358979323846 * f / sr, cw = std::cos(w0), sw = std::sin(w0);
        const double al = sw / (2.0 * q), A = std::pow(10.0, gdb / 40.0);
        double B0, B1, B2, A0, A1, A2;
        switch (t)
        {
            case LP: B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = B0; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; break;
            case HP: B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = B0; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; break;
            case BP: B0 = al; B1 = 0; B2 = -al; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; break;
            case Peak: B0 = 1 + al * A; B1 = -2 * cw; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * cw; A2 = 1 - al / A; break;
            case LowShelf: {
                const double be = 2 * std::sqrt(A) * al;
                B0 = A * ((A + 1) - (A - 1) * cw + be); B1 = 2 * A * ((A - 1) - (A + 1) * cw); B2 = A * ((A + 1) - (A - 1) * cw - be);
                A0 = (A + 1) + (A - 1) * cw + be; A1 = -2 * ((A - 1) + (A + 1) * cw); A2 = (A + 1) + (A - 1) * cw - be; break; }
            default: {
                const double be = 2 * std::sqrt(A) * al;
                B0 = A * ((A + 1) + (A - 1) * cw + be); B1 = -2 * A * ((A - 1) + (A + 1) * cw); B2 = A * ((A + 1) + (A - 1) * cw - be);
                A0 = (A + 1) - (A - 1) * cw + be; A1 = 2 * ((A - 1) - (A + 1) * cw); A2 = (A + 1) - (A - 1) * cw - be; break; }
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
};

// lisseur linéaire simple
struct Ramp
{
    float cur = 0.f, tgt = 0.f, step = 0.f;
    void snap(float v) { cur = tgt = v; step = 0.f; }
    void setTarget(float v, int samples)
    {
        tgt = v;
        step = samples > 0 ? (tgt - cur) / (float) samples : (cur = tgt, 0.f);
    }
    inline float next()
    {
        if (step != 0.f) { cur += step; if ((step > 0.f && cur >= tgt) || (step < 0.f && cur <= tgt)) { cur = tgt; step = 0.f; } }
        return cur;
    }
};
} // namespace tc
