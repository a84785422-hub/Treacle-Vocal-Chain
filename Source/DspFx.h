#pragma once
#include "DspCore.h"
#include <random>

namespace tc
{
// ------------------------------------------------------------------ allpass de diffusion
struct Allpass
{
    std::vector<float> buf; int idx = 0; float g = 0.6f;
    void init(int len, float gain) { buf.assign((size_t) std::max(len, 1), 0.f); idx = 0; g = gain; }
    void clear() { std::fill(buf.begin(), buf.end(), 0.f); idx = 0; }
    inline float run(float x)
    {
        const float d = buf[(size_t) idx];
        const float w = x + g * d;
        buf[(size_t) idx] = w;
        if (++idx >= (int) buf.size()) idx = 0;
        return -g * w + d;
    }
};

// ------------------------------------------------------------------ réseau à retards rétroactifs (8 lignes, matrice de Householder)
class FDN
{
public:
    static constexpr int N = 8;
    void prepare(double sampleRate)
    {
        sr = sampleRate;
        for (auto& d : dl) d.init((int) (0.45 * sr));
        apL[0].init((int) (0.0043 * sr), 0.6f); apL[1].init((int) (0.0079 * sr), 0.6f);
        apR[0].init((int) (0.0051 * sr), 0.6f); apR[1].init((int) (0.0091 * sr), 0.6f);
        reset();
        set(1.f, 2.f, 0.5f, true);
    }
    void reset()
    {
        for (auto& d : dl) d.clear();
        for (auto& a : apL) a.clear();
        for (auto& a : apR) a.clear();
        for (int i = 0; i < N; ++i) { lp[i] = 0.f; ph[i] = (float) i * 0.7f; }
    }
    void set(float sizeScale, float rt60, float damp01, bool snap = false)
    {
        static const float base[N] = { 23.1f, 29.7f, 37.3f, 43.9f, 53.1f, 61.7f, 71.3f, 83.9f };
        for (int i = 0; i < N; ++i)
        {
            tgtLen[i] = std::max(8.f, base[i] * 0.001f * (float) sr * sizeScale);
            if (snap) curLen[i] = tgtLen[i];
            const float sec = tgtLen[i] / (float) sr;
            g[i] = std::min(0.9995f, std::pow(10.f, -3.f * sec / std::max(0.05f, rt60)));
        }
        dampA = lpAlpha(14000.f - 12800.f * std::pow(juce::jlimit(0.f, 1.f, damp01), 0.8f), sr);
    }
    inline void process(float inL, float inR, float& outL, float& outR)
    {
        float dL = inL, dR = inR;
        for (auto& a : apL) dL = a.run(dL);
        for (auto& a : apR) dR = a.run(dR);
        float y[N], f[N], sum = 0.f;
        const float depth = 0.00018f * (float) sr;
        for (int i = 0; i < N; ++i)
        {
            curLen[i] += (tgtLen[i] - curLen[i]) * 0.0015f;
            ph[i] += (0.11f + 0.037f * (float) i) / (float) sr; if (ph[i] > 1.f) ph[i] -= 1.f;
            const float d = curLen[i] + depth * std::sin(2.f * kPi * ph[i]);
            float v = dl[i].read(d);
            lp[i] += dampA * (v - lp[i]); lp[i] = flushDenormal(lp[i]);
            y[i] = lp[i];
            f[i] = g[i] * y[i];
            sum += f[i];
        }
        const float k = 2.f / (float) N * sum;
        float oL = 0.f, oR = 0.f;
        static const float sL[N] = { 1, -1, 1, -1, 1, -1, 1, -1 }, sR[N] = { 1, 1, -1, -1, 1, 1, -1, -1 };
        for (int i = 0; i < N; ++i)
        {
            const float in = ((i & 1) ? dR : dL) * 0.5f;
            dl[i].push(flushDenormal(in + f[i] - k));
            oL += sL[i] * y[i]; oR += sR[i] * y[i];
        }
        outL = oL * 0.35f; outR = oR * 0.35f;
    }
private:
    double sr = 44100;
    DelayLine dl[N]; Allpass apL[2], apR[2];
    float lp[N] {}, g[N] {}, curLen[N] {}, tgtLen[N] {}, ph[N] {}, dampA = 0.5f;
};

// =====================================================================================
// 07 DOUBLE : voix artificielles décalées/modulées, panoramiquées
// =====================================================================================
class DoubleModule : public Module
{
public:
    void prepare(double s, int) override { sr = s; dl.init((int) (0.12 * sr)); reset(); }
    void reset() override { dl.clear(); for (auto& v : rnd) v = 0.f; for (auto& v : rnd2) v = 0.f; ph[0] = 0.f; ph[1] = 0.31f; ph[2] = 0.57f; ph[3] = 0.83f; }
    void process(float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const int V = ((int) p[pDouble::voices] == 0) ? 2 : 4;
        const float amt = p[pDouble::amount] * 0.01f, tms = p[pDouble::timing];
        const float cents = p[pDouble::pitch], wid = p[pDouble::width] * 0.01f, hum = p[pDouble::human] * 0.01f;
        const bool mono = p[pDouble::mono] > 0.5f;
        static const float fr[4] = { 0.37f, 0.51f, 0.43f, 0.61f };
        static const float fac2[2] = { 0.8f, 1.f }, fac4[4] = { 0.7f, 0.8f, 0.9f, 1.f };
        const float rA = lpAlpha(1.5f, sr);
        float gl[4], gr[4], baseD[4], modA[4];
        for (int v = 0; v < V; ++v)
        {
            baseD[v] = tms * 0.001f * (float) sr * (V == 2 ? fac2[v] : fac4[v]);
            modA[v] = (cents * 0.000578f) * (float) sr / (2.f * kPi * fr[v]);
            float pan = ((v & 1) ? 1.f : -1.f) * wid * (V == 4 && v >= 2 ? 0.55f : 1.f);
            const float a = (pan + 1.f) * kPi * 0.25f;
            gl[v] = std::cos(a); gr[v] = std::sin(a);
        }
        const float vg = amt * 0.9f / std::sqrt((float) V * 0.5f);
        for (int i = 0; i < n; ++i)
        {
            dl.push(0.5f * (L[i] + R[i]));
            float wl = 0.f, wr = 0.f;
            for (int v = 0; v < V; ++v)
            {
                rnd[v] += rA * ((rng() - 0.5f) * 2.f - rnd[v]);
                rnd2[v] += rA * ((rng() - 0.5f) * 2.f - rnd2[v]);
                ph[v] += fr[v] / (float) sr; if (ph[v] >= 1.f) ph[v] -= 1.f;
                const float d = baseD[v] + modA[v] * std::sin(2.f * kPi * ph[v]) + hum * 0.0012f * (float) sr * rnd[v] * 2.f;
                const float lev = 1.f - 0.2f * hum * (0.5f + rnd2[v]);
                const float x = dl.read(std::max(d, 4.f)) * lev;
                wl += x * gl[v]; wr += x * gr[v];
            }
            wl *= vg; wr *= vg;
            if (mono) { const float m = 0.5f * (wl + wr); wl = wr = m; }
            L[i] += wl; R[i] += wr;
        }
    }
private:
    double sr = 44100; DelayLine dl; float rnd[4] {}, rnd2[4] {}, ph[4] { 0, 0.31f, 0.57f, 0.83f };
    uint32_t seed = 12345u;
    inline float rng() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) * (1.f / 16777216.f); }
};

// =====================================================================================
// 08 CHORUS
// =====================================================================================
class ChorusModule : public Module
{
public:
    void prepare(double s, int) override { sr = s; for (auto& d : dl) d.init((int) (0.08 * sr)); reset(); }
    void reset() override { for (auto& d : dl) d.clear(); ph = 0.f; lpS[0] = lpS[1] = 0.f; last[0] = last[1] = 0.f; }
    void process(float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const float rate = p[pChorus::rate], depth = p[pChorus::depth] * 0.01f, dms = p[pChorus::delay];
        const int V = 1 + (int) p[pChorus::voices];
        const float wid = p[pChorus::width] * 0.01f, fb = p[pChorus::fb] * 0.01f, mix = p[pChorus::mix] * 0.01f;
        const float og = dB2lin(p[pChorus::out]), tA = lpAlpha(p[pChorus::tone], sr);
        const float base = dms * 0.001f * (float) sr;
        const float norm = 1.f / std::sqrt((float) V);
        for (int i = 0; i < n; ++i)
        {
            ph += rate / (float) sr; if (ph >= 1.f) ph -= 1.f;
            const float in[2] = { L[i], R[i] };
            float w[2] = { 0.f, 0.f };
            for (int c = 0; c < 2; ++c)
            {
                dl[c].push(in[c] + fb * last[c]);
                for (int v = 0; v < V; ++v)
                {
                    float phv = ph + (float) v / (float) V + (c ? 0.25f * wid : 0.f);
                    phv -= std::floor(phv);
                    const float d = base * (1.f + 0.2f * (float) v) * (1.f + depth * 0.9f * std::sin(2.f * kPi * phv));
                    w[c] += dl[c].read(std::max(d, 2.f)) * norm;
                }
                lpS[c] += tA * (w[c] - lpS[c]); lpS[c] = flushDenormal(lpS[c]);
                w[c] = lpS[c]; last[c] = w[c];
            }
            const float m = 0.5f * (w[0] + w[1]), s = 0.5f * (w[0] - w[1]) * wid;
            const float wl = (m + s) * og, wr = (m - s) * og;
            L[i] = in[0] + (wl - in[0]) * mix;
            R[i] = in[1] + (wr - in[1]) * mix;
        }
    }
private:
    double sr = 44100; DelayLine dl[2]; float ph = 0.f, lpS[2] {}, last[2] {};
};

// =====================================================================================
// 09 DELAY : synchronisé tempo, ping-pong, filtres de feedback, ducking
// =====================================================================================
class DelayModule : public Module
{
public:
    void prepare(double s, int) override { sr = s; for (auto& d : dl) d.init((int) (2.6 * sr)); reset(); curD[0] = curD[1] = 0.25f * (float) sr; }
    void reset() override { for (auto& d : dl) d.clear(); for (int c = 0; c < 2; ++c) { lpf[c] = lpr[c] = lpf2[c] = lpr2[c] = 0.f; } duckEnv = 0.f; }
    bool isTail() const override { return true; }
    void process(float* L, float* R, int n, const float* p, const Ctx& ctx) override
    {
        float tl, tr;
        if (p[pDelay::sync] > 0.5f)
        {
            float sec = divisionBeats((int) p[pDelay::div]) * 60.f / (float) std::max(30.0, ctx.bpm);
            while (sec > 2.4f) sec *= 0.5f;
            tl = tr = sec * (float) sr;
        }
        else { tl = p[pDelay::timel] * 0.001f * (float) sr; tr = p[pDelay::timer] * 0.001f * (float) sr; }
        tl = juce::jlimit(8.f, 2.45f * (float) sr, tl); tr = juce::jlimit(8.f, 2.45f * (float) sr, tr);
        const float fb = p[pDelay::fb] * 0.01f, wid = p[pDelay::width] * 0.01f, duck = p[pDelay::duck] * 0.01f;
        const bool pp = p[pDelay::pingpong] > 0.5f;
        const float mix = p[pDelay::mix] * 0.01f * dB2lin(p[pDelay::out]);
        const float hA = lpAlpha(p[pDelay::high], sr), lA = lpAlpha(p[pDelay::low], sr);
        const float slew = 1.f - tcCoef(40.f, sr);
        const float dA = tcCoef(8.f, sr), dR = tcCoef(180.f, sr);
        for (int i = 0; i < n; ++i)
        {
            curD[0] += (tl - curD[0]) * slew; curD[1] += (tr - curD[1]) * slew;
            const float inL = L[i], inR = R[i];
            const float a = std::abs(0.5f * (inL + inR));
            duckEnv = a > duckEnv ? a + dA * (duckEnv - a) : a + dR * (duckEnv - a);
            const float wl = dl[0].read(std::max(curD[0], 1.f)), wr = dl[1].read(std::max(curD[1], 1.f));
            // filtres sur les répétitions : passe-bas puis passe-haut (HP = x - LP)
            lpf[0] += hA * (wl - lpf[0]); lpf[1] += hA * (wr - lpf[1]);
            lpr[0] += lA * (lpf[0] - lpr[0]); lpr[1] += lA * (lpf[1] - lpr[1]);
            lpf[0] = flushDenormal(lpf[0]); lpf[1] = flushDenormal(lpf[1]); lpr[0] = flushDenormal(lpr[0]); lpr[1] = flushDenormal(lpr[1]);
            const float fl = lpf[0] - lpr[0], fr = lpf[1] - lpr[1];
            if (pp) { dl[0].push(0.5f * (inL + inR) + fb * fr); dl[1].push(fb * fl); }
            else { dl[0].push(inL + fb * fl); dl[1].push(inR + fb * fr); }
            const float m = 0.5f * (fl + fr), sd = 0.5f * (fl - fr) * wid;
            const float dg = 1.f - duck * std::min(1.f, duckEnv * 4.f);
            L[i] = inL + (m + sd) * mix * dg;
            R[i] = inR + (m - sd) * mix * dg;
        }
    }
private:
    double sr = 44100; DelayLine dl[2]; float curD[2] {}, lpf[2] {}, lpr[2] {}, lpf2[2] {}, lpr2[2] {}, duckEnv = 0.f;
};

// =====================================================================================
// 10 VERB : Room / Plate / Hall (FDN + réflexions précoces + pré-delay + filtres + ducking)
// =====================================================================================
class VerbModule : public Module
{
public:
    void prepare(double s, int) override
    {
        sr = s; fdn.prepare(sr);
        for (auto& d : pre) d.init((int) (0.25 * sr));
        er.init((int) (0.15 * sr)); reset();
    }
    void reset() override { fdn.reset(); for (auto& d : pre) d.clear(); er.clear(); hp.reset(); lp.reset(); duckEnv = 0.f; }
    bool isTail() const override { return true; }
    void process(float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const int type = (int) p[pVerb::type];
        static const float tscale[3] = { 0.55f, 0.9f, 1.5f }, rlo[3] = { 0.15f, 0.4f, 0.8f }, rhi[3] = { 1.6f, 3.5f, 7.f };
        const float sz = tscale[type] * (0.6f + 0.9f * p[pVerb::size] * 0.01f);
        const float dec = p[pVerb::decay] * 0.01f;
        const float rt = rlo[type] * std::pow(rhi[type] / rlo[type], dec);
        fdn.set(std::min(sz, 2.4f), rt, p[pVerb::damp] * 0.01f);
        hp.set(BQ::HP, sr, p[pVerb::low], 0.7071); lp.set(BQ::LP, sr, p[pVerb::high], 0.7071);
        const float preS = p[pVerb::pre] * 0.001f * (float) sr;
        const float early = p[pVerb::early] * 0.01f, wid = p[pVerb::width] * 0.01f, duck = p[pVerb::duck] * 0.01f;
        const float mix = p[pVerb::mix] * 0.01f * dB2lin(p[pVerb::out]) * 1.6f;
        const float dA = tcCoef(8.f, sr), dR = tcCoef(200.f, sr);
        static const float etap[6] = { 7.3f, 11.9f, 17.3f, 23.9f, 31.7f, 41.3f }, eg[6] = { 0.8f, 0.7f, 0.6f, 0.5f, 0.4f, 0.3f };
        const float es = std::max(0.4f, sz);
        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i];
            const float a = std::abs(0.5f * (inL + inR));
            duckEnv = a > duckEnv ? a + dA * (duckEnv - a) : a + dR * (duckEnv - a);
            pre[0].push(inL); pre[1].push(inR);
            const float pl = pre[0].readLin(preS), pr = pre[1].readLin(preS);
            er.push(0.5f * (pl + pr));
            float eL = 0.f, eR = 0.f;
            for (int k = 0; k < 6; ++k) { const float t = er.readLin(etap[k] * 0.001f * (float) sr * es); if (k & 1) eR += eg[k] * t; else eL += eg[k] * t; }
            float oL, oR; fdn.process(pl, pr, oL, oR);
            float wl = oL + early * 0.5f * eL, wr = oR + early * 0.5f * eR;
            wl = lp.run(0, hp.run(0, wl)); wr = lp.run(1, hp.run(1, wr));
            const float m = 0.5f * (wl + wr), sd = 0.5f * (wl - wr) * wid;
            const float dg = 1.f - duck * std::min(1.f, duckEnv * 4.f);
            L[i] = inL + (m + sd) * mix * dg;
            R[i] = inR + (m - sd) * mix * dg;
        }
    }
private:
    double sr = 44100; FDN fdn; DelayLine pre[2], er; BQ hp, lp; float duckEnv = 0.f;
};

// =====================================================================================
// 11 HAZE : gonflements inversés (reverse swells) + nuage de réverbération
// =====================================================================================
class HazeModule : public Module
{
public:
    void prepare(double s, int) override
    {
        sr = s; int sz = 1; while (sz < (int) (7.0 * sr)) sz <<= 1;
        for (auto& b : buf) b.assign((size_t) sz, 0.f);
        mask = sz - 1; cloud.prepare(sr); reset();
    }
    void reset() override
    {
        for (auto& b : buf) std::fill(b.begin(), b.end(), 0.f);
        w = 0; Tcur = (int) (0.8 * sr); a[0] = 0; a[1] = Tcur / 2; s[0] = s[1] = 0; T[0] = T[1] = Tcur;
        env = 0.f; holdCnt = 0; act = 0.f; cloud.reset(); lp.reset();
    }
    bool isTail() const override { return true; }
    void process(float* L, float* R, int n, const float* p, const Ctx& ctx) override
    {
        const int sy = (int) p[pHaze::sync];
        float tSamp;
        if (sy == 0) tSamp = p[pHaze::time] * 0.001f * (float) sr;
        else { static const float beats[5] = { 0, 0.5f, 1.f, 2.f, 4.f }; tSamp = beats[sy] * 60.f / (float) std::max(30.0, ctx.bpm) * (float) sr; }
        Tcur = juce::jlimit((int) (0.08 * sr), (int) (3.3 * sr), (int) tSamp);
        const float dens = p[pHaze::density] * 0.01f, trig = p[pHaze::trig], cl = p[pHaze::cloud] * 0.01f, wid = p[pHaze::width] * 0.01f;
        const float mix = p[pHaze::mix] * 0.01f;
        lp.set(BQ::LP, sr, p[pHaze::filter], 0.7071);
        cloud.set(1.2f, 2.6f, 0.55f);
        const int fade = (int) (0.004 * sr);
        const float eA = tcCoef(0.5f, sr), eR = tcCoef(30.f, sr), sm = tcCoef(8.f, sr);
        const float norm = 1.6f / std::sqrt(1.f + dens * dens);
        for (int i = 0; i < n; ++i)
        {
            buf[0][(size_t) (w & mask)] = L[i]; buf[1][(size_t) (w & mask)] = R[i];
            const float aa = std::abs(0.5f * (L[i] + R[i]));
            env = aa > env ? aa + eA * (env - aa) : aa + eR * (env - aa);
            if (lin2dB(env) > trig) holdCnt = Tcur;
            else if (holdCnt > 0) --holdCnt;
            const float tgt = holdCnt > 0 ? 1.f : 0.f;
            act = tgt + sm * (act - tgt);
            float o[2] = { 0.f, 0.f };
            for (int k = 0; k < 2; ++k)
            {
                if (a[k] >= T[k]) { a[k] = 0; s[k] = w; T[k] = Tcur; }
                const float x = (float) a[k] / (float) T[k];
                float win = x * x;
                const int rest = T[k] - a[k];
                if (rest < fade) win *= (float) rest / (float) fade;
                const float lev = (k == 0 ? 1.f : dens) * win * norm;
                const size_t pos = (size_t) ((s[k] - a[k]) & mask);
                o[0] += buf[0][pos] * lev; o[1] += buf[1][pos] * lev;
                ++a[k];
            }
            ++w;
            float wl = lp.run(0, o[0]) * act, wr = lp.run(1, o[1]) * act;
            float cl_, cr_; cloud.process(wl, wr, cl_, cr_);
            wl += cl * cl_ * 1.5f; wr += cl * cr_ * 1.5f;
            const float m = 0.5f * (wl + wr), sd = 0.5f * (wl - wr) * wid;
            L[i] += (m + sd) * mix; R[i] += (m - sd) * mix;
        }
    }
private:
    double sr = 44100; std::vector<float> buf[2]; int mask = 0, w = 0, Tcur = 0, a[2] {}, s[2] {}, T[2] {}, holdCnt = 0;
    float env = 0.f, act = 0.f; FDN cloud; BQ lp;
};

// =====================================================================================
// 12 LIMIT : limiteur lookahead (5 ms), estimation inter-échantillons optionnelle
// =====================================================================================
class LimitModule : public Module
{
public:
    void prepare(double s, int) override
    {
        sr = s; N = std::max(8, (int) std::lround(0.005 * sr));
        dl[0].init(N + 16); dl[1].init(N + 16);
        minRing.assign((size_t) N + 1, 1.f); envRing.assign((size_t) N, 1.f);
        reset();
    }
    void reset() override
    {
        dl[0].clear(); dl[1].clear(); std::fill(minRing.begin(), minRing.end(), 1.f); std::fill(envRing.begin(), envRing.end(), 1.f);
        mi = 0; bi = 0; sum = (double) N; e = 1.f; gs = 1.f; for (auto& r : h) for (auto& v : r) v = 0.f;
    }
    bool alwaysRun() const override { return true; }
    int latency(double s) const override { return std::max(8, (int) std::lround(0.005 * s)); }
    void process(float* L, float* R, int n, const float* p, const Ctx& c) override
    {
        const float gin = c.active ? dB2lin(p[pLimit::in]) : 1.f;
        const bool tp = p[pLimit::truepeak] > 0.5f;
        float ceilL = dB2lin(p[pLimit::ceil]); if (tp) ceilL *= 0.98f;
        const float relC = tcCoef(p[pLimit::rel], sr), sC = tcCoef(10.f, sr);
        float worst = 1.f;
        for (int i = 0; i < n; ++i)
        {
            gs = gin + sC * (gs - gin);
            const float x[2] = { L[i] * gs, R[i] * gs };
            float pk = std::max(std::abs(x[0]), std::abs(x[1]));
            for (int ch = 0; ch < 2; ++ch)
            {
                float* hh = h[ch];
                hh[0] = hh[1]; hh[1] = hh[2]; hh[2] = hh[3]; hh[3] = x[ch];
                if (tp) pk = std::max(pk, std::abs((-hh[0] + 9.f * hh[1] + 9.f * hh[2] - hh[3]) * (1.f / 16.f)));
            }
            float t = (c.active && pk > ceilL) ? ceilL / pk : 1.f;
            minRing[(size_t) mi] = t; if (++mi > N) mi = 0;
            float gMin = 1.f; for (float v : minRing) gMin = std::min(gMin, v);
            e = std::min(gMin, e + (1.f - e) * (1.f - relC));
            sum += (double) e - (double) envRing[(size_t) bi]; envRing[(size_t) bi] = e; if (++bi >= N) bi = 0;
            const float g = (float) (sum / N);
            dl[0].push(x[0]); dl[1].push(x[1]);
            L[i] = dl[0].tap(N) * g; R[i] = dl[1].tap(N) * g;
            worst = std::min(worst, g);
        }
        if (c.active) meter = -lin2dB(worst); else meter = 0.f;
    }
private:
    double sr = 44100; int N = 240, mi = 0, bi = 0; DelayLine dl[2]; std::vector<float> minRing, envRing; double sum = 0; float e = 1.f, gs = 1.f; float h[2][4] {};
};
} // namespace tc
