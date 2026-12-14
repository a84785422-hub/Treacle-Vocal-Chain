#pragma once
#include "DspCore.h"

namespace tc
{
// =====================================================================================
// 01 TUNE : détection YIN + décaleur de hauteur à grains synchrones à la période (2 taps)
// =====================================================================================
class TuneModule : public Module
{
public:
    void prepare(double sampleRate, int) override
    {
        sr = sampleRate;
        dl[0].init((int) (0.2 * sr) + 64); dl[1].init((int) (0.2 * sr) + 64);
        D = std::max(1, (int) std::lround(sr / 12000.0));
        fsd = (float) (sr / D);
        hop = std::max(64, (int) (0.0053 * sr));
        reset();
    }
    void reset() override
    {
        dl[0].clear(); dl[1].clear();
        std::fill(dec.begin(), dec.end(), 0.f); dw = 0; decAcc = 0; decCnt = 0; hopCnt = 0;
        ratio = ratioT = 1.f; vSm = vT = 0.f; curTarget = -1; u = 0.f;
        G = Gt = (float) (0.029 * sr); mhist = { 0, 0, 0 }; mhn = 0;
    }
    bool alwaysRun() const override { return true; }
    int latency(double s) const override { return (int) std::lround(0.0145 * s); }

    void process(float* L, float* R, int n, const float* p, const Ctx& c) override
    {
        const int key = (int) p[pTune::key], scale = (int) p[pTune::scale];
        const float speed = p[pTune::speed], amount = p[pTune::amount] * 0.01f, human = p[pTune::human] * 0.01f;
        const float fine = p[pTune::fine], sens = p[pTune::sens];
        const int range = (int) p[pTune::range];
        const float mixT = c.active ? p[pTune::mix] * 0.01f : 0.f;
        const float tau = std::max(1.f, speed * (1.f + 3.f * human));
        const float rc = 1.f - tcCoef(tau, sr);
        float fmin = 70.f, fmax = 900.f;
        if (range == 1) { fmin = 65.f; fmax = 320.f; } else if (range == 2) { fmin = 100.f; fmax = 600.f; } else if (range == 3) { fmin = 180.f; fmax = 1000.f; }
        static const int sc[7][12] = {
            { 1,1,1,1,1,1,1,1,1,1,1,1 }, { 1,0,1,0,1,1,0,1,0,1,0,1 }, { 1,0,1,1,0,1,0,1,1,0,1,0 },
            { 1,0,1,0,1,0,0,1,0,1,0,0 }, { 1,0,0,1,0,1,0,1,0,0,1,0 }, { 1,0,1,1,0,1,0,1,0,1,1,0 }, { 1,0,1,1,0,1,0,1,1,0,0,1 } };
        const int* mask = sc[juce::jlimit(0, 6, scale)];
        const float Gmin = (float) (0.018 * sr);

        for (int i = 0; i < n; ++i)
        {
            const float x[2] = { L[i], R[i] };
            dl[0].push(x[0]); dl[1].push(x[1]);

            // décimation (moyenne par boîte) vers le buffer d'analyse
            decAcc += 0.5f * (x[0] + x[1]);
            if (++decCnt >= D) { dec[(size_t) (dw & 1023)] = decAcc / (float) D; ++dw; decAcc = 0; decCnt = 0; }

            if (++hopCnt >= hop)
            {
                hopCnt = 0;
                if (c.active) analyse(fmin, fmax, sens, key, mask, fine, amount);
                else { vT = 0.f; ratioT = 1.f; curTarget = -1; Gt = (float) (0.029 * sr); }
            }

            ratio += (ratioT - ratio) * rc;
            vSm += (vT - vSm) * 0.003f;
            const float dG = Gt - G, sg = 4e-5f * G;
            G += std::max(-sg, std::min(sg, dG));
            if (G < Gmin) G = Gmin;

            u += (1.f - ratio) / G;
            if (u >= 1.f) u -= 1.f; else if (u < 0.f) u += 1.f;
            float u2 = u + 0.5f; if (u2 >= 1.f) u2 -= 1.f;
            const float d0 = u * G + 1.f, d1 = u2 * G + 1.f;
            const float w0 = 0.5f - 0.5f * std::cos(2.f * kPi * u), w1 = 1.f - w0;
            const float dd = 0.5f * G + 1.f;

            float o[2];
            for (int ch = 0; ch < 2; ++ch)
            {
                const float dry = dl[ch].read(dd);
                const float sh = w0 * dl[ch].read(d0) + w1 * dl[ch].read(d1);
                const float wet = vSm * sh + (1.f - vSm) * dry;
                o[ch] = dry + (wet - dry) * mixT;
            }
            L[i] = o[0]; R[i] = o[1];
        }
    }

private:
    double sr = 44100.0;
    DelayLine dl[2];
    int D = 4; float fsd = 11025.f;
    std::array<float, 1024> dec {};
    int dw = 0, decCnt = 0, hop = 256, hopCnt = 0;
    float decAcc = 0.f;
    float ratio = 1.f, ratioT = 1.f, vSm = 0.f, vT = 0.f, u = 0.f, G = 1000.f, Gt = 1000.f;
    int curTarget = -1;
    std::array<float, 3> mhist { 0, 0, 0 }; int mhn = 0;

    void analyse(float fmin, float fmax, float sensDb, int key, const int* mask, float fineCt, float amount)
    {
        constexpr int W = 512;
        const int tMin = std::max(2, (int) (fsd / fmax));
        const int tMax = std::min((int) (fsd / fmin), 300);
        if (tMax <= tMin + 2) { vT = 0.f; return; }
        float x[W + 320];
        const int total = W + tMax + 1;
        for (int j = 0; j < total; ++j) x[j] = dec[(size_t) ((dw - total + j) & 1023)];
        // niveau
        double e = 0; for (int j = 0; j < W; ++j) e += (double) x[tMax + 1 + j] * x[tMax + 1 + j];
        const float lvl = lin2dB(std::sqrt((float) (e / W)));
        if (lvl < sensDb) { unvoiced(); return; }

        static thread_local float d[330], cm[330];
        d[0] = 0.f; cm[0] = 1.f;
        float run = 0.f;
        for (int tau = 1; tau <= tMax; ++tau)
        {
            float s = 0.f;
            for (int j = 0; j < W; ++j) { const float df = x[j] - x[j + tau]; s += df * df; }
            d[tau] = s; run += s;
            cm[tau] = run > 1e-12f ? s * (float) tau / run : 1.f;
        }
        int best = -1;
        for (int tau = tMin; tau < tMax; ++tau)
            if (cm[tau] < 0.15f) { while (tau + 1 < tMax && cm[tau + 1] < cm[tau]) ++tau; best = tau; break; }
        if (best < 0)
        {
            float m = 1e9f; int bi = -1;
            for (int tau = tMin; tau < tMax; ++tau) if (cm[tau] < m) { m = cm[tau]; bi = tau; }
            if (bi < 0 || m > 0.3f) { unvoiced(); return; }
            best = bi;
        }
        float tauF = (float) best;
        if (best > 1 && best < tMax)
        {
            const float a = cm[best - 1], b = cm[best], c2 = cm[best + 1], den = a - 2.f * b + c2;
            if (std::abs(den) > 1e-9f) tauF += 0.5f * (a - c2) / den;
        }
        const float f0 = fsd / tauF;
        if (f0 < fmin * 0.9f || f0 > fmax * 1.1f) { unvoiced(); return; }

        float midi = 69.f + 12.f * std::log2(f0 / (440.f * std::pow(2.f, fineCt / 1200.f)));
        mhist[(size_t) (mhn++ % 3)] = midi;
        std::array<float, 3> s = mhist; std::sort(s.begin(), s.end());
        midi = mhn >= 3 ? s[1] : midi;

        auto allowed = [&](int nn) { return mask[((nn - key) % 12 + 12) % 12] != 0; };
        int tgt = -1;
        if (curTarget >= 0 && std::abs(midi - (float) curTarget) < 0.62f && allowed(curTarget)) tgt = curTarget;
        else
        {
            float bd = 1e9f; const int c0 = (int) std::lround(midi);
            for (int nn = c0 - 4; nn <= c0 + 4; ++nn) if (allowed(nn)) { const float dd = std::abs(midi - (float) nn); if (dd < bd) { bd = dd; tgt = nn; } }
        }
        curTarget = tgt;
        ratioT = std::pow(2.f, ((float) tgt - midi) * amount / 12.f);
        ratioT = juce::jlimit(0.5f, 2.f, ratioT);
        vT = 1.f;
        // taille de fenêtre : multiple de 2 périodes, entre 18 et 40 ms
        const float P = (float) sr / f0;
        const int k = std::max(1, (int) std::ceil((0.018 * sr) / (2.0 * P)));
        Gt = std::min(2.f * k * P, (float) (0.040 * sr));
        Gt = std::max(Gt, (float) (0.018 * sr));
    }
    void unvoiced() { vT = 0.f; ratioT = 1.f; curTarget = -1; mhn = 0; }
};

// =====================================================================================
// 02 GATE : gate/expander avec hystérésis, hold, sidechain HPF
// =====================================================================================
class GateModule : public Module
{
public:
    void prepare(double s, int) override { sr = s; reset(); }
    void reset() override { hp.reset(); env = 0.f; open = false; holdCnt = 0; g = 1.f; }
    void process(float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const float thr = p[pGate::thresh], hyst = p[pGate::hyst];
        const float rangeLin = dB2lin(p[pGate::range]);
        const float aC = tcCoef(p[pGate::attack], sr), rC = tcCoef(p[pGate::release], sr);
        const int holdS = (int) (p[pGate::hold] * 0.001 * sr);
        const bool soft = (int) p[pGate::mode] == 0;
        const float mix = p[pGate::mix] * 0.01f;
        hp.set(BQ::HP, sr, p[pGate::sc], 0.7071);
        const float envR = tcCoef(40.f, sr), envA = tcCoef(0.3f, sr);
        for (int i = 0; i < n; ++i)
        {
            const float sc = hp.run(0, 0.5f * (L[i] + R[i]));
            const float a = std::abs(sc);
            env = a > env ? a + envA * (env - a) : a + envR * (env - a);
            const float lvl = lin2dB(env);
            if (!open) { if (lvl > thr) { open = true; holdCnt = holdS; } }
            else
            {
                if (lvl > thr - hyst) holdCnt = holdS;
                else if (holdCnt > 0) --holdCnt;
                else open = false;
            }
            float tgt = open ? 1.f : rangeLin;
            if (soft && !open)
            {
                float s = juce::jlimit(0.f, 1.f, (lvl - (thr - 12.f)) / 12.f);
                s = s * s * (3.f - 2.f * s);
                tgt = rangeLin + (1.f - rangeLin) * s;
            }
            g = tgt > g ? tgt + aC * (g - tgt) : tgt + rC * (g - tgt);
            const float gm = 1.f + (g - 1.f) * mix;
            L[i] *= gm; R[i] *= gm;
        }
        meter = lin2dB(g) * -1.f;
    }
private:
    double sr = 44100; BQ hp; float env = 0, g = 1; bool open = false; int holdCnt = 0;
};

// =====================================================================================
// 03 EQ : HPF, shelf bas, bell, shelf haut, air
// =====================================================================================
class EQModule : public Module
{
public:
    void prepare(double s, int) override { sr = s; reset(); }
    void reset() override { for (auto& b : bq) b.reset(); lastKey = -1.0; }
    void process(float* L, float* R, int n, const float* p, const Ctx&) override
    {
        double key = 0; for (int i = 0; i < pEQ::N; ++i) key = key * 1.0007 + (double) p[i] * (i + 1);
        if (key != lastKey)
        {
            lastKey = key;
            bq[0].set(BQ::HP, sr, p[pEQ::hpf], 0.7071);
            bq[1].set(BQ::HP, sr, p[pEQ::hpf], 0.7071);
            bq[2].set(BQ::LowShelf, sr, p[pEQ::lowf], 0.7071, p[pEQ::lowg]);
            bq[3].set(BQ::Peak, sr, p[pEQ::midf], p[pEQ::midq], p[pEQ::midg]);
            bq[4].set(BQ::HighShelf, sr, p[pEQ::highf], 0.7071, p[pEQ::highg]);
            bq[5].set(BQ::HighShelf, sr, 12000.0, 0.6, p[pEQ::air]);
        }
        const bool hpOn = p[pEQ::hpf] > 20.5f, two = (int) p[pEQ::slope] == 1;
        const float og = dB2lin(p[pEQ::out]), mix = p[pEQ::mix] * 0.01f;
        const float og0 = ogPrev; ogPrev = og;
        float* ch[2] = { L, R };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const float dry = ch[c][i];
                float x = dry;
                if (hpOn) { x = bq[0].run(c, x); if (two) x = bq[1].run(c, x); }
                x = bq[2].run(c, x); x = bq[3].run(c, x); x = bq[4].run(c, x); x = bq[5].run(c, x);
                x *= og0 + (og - og0) * (float) (i + 1) / (float) n;
                ch[c][i] = dry + (x - dry) * mix;
            }
    }
private:
    double sr = 44100; BQ bq[6]; double lastKey = -1; float ogPrev = 1.f;
};

// =====================================================================================
// 04 COMP : 3 caractères (Clean / FET / Opto), feed-forward, détection liée, soft knee
// =====================================================================================
class CompModule : public Module
{
public:
    void prepare(double s, int) override { sr = s; reset(); }
    void reset() override { env = 0.f; rms = 0.f; gr = 0.f; mem = 0.f; hpS[0] = hpS[1] = 0.f; }
    void process(float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const int mode = (int) p[pComp::mode];
        const float thr = p[pComp::thresh], R_ = std::max(1.f, p[pComp::ratio]);
        float att = p[pComp::attack], rel = p[pComp::release], knee = p[pComp::knee];
        if (mode == 1) { att *= 0.25f; knee = std::min(knee, 3.f); }
        else if (mode == 2) { att = std::max(att * 3.f, 8.f); knee = std::max(knee, 10.f); }
        const float aC = tcCoef(att, sr);
        float makeup = p[pComp::makeup];
        if (p[pComp::autog] > 0.5f) makeup += -thr * (1.f - 1.f / R_) * 0.4f;
        const float mg = dB2lin(makeup), mix = p[pComp::mix] * 0.01f;
        const float hpA = lpAlpha(p[pComp::sc], sr);
        const float pkR = tcCoef(mode == 1 ? 40.f : 3.f, sr), rmsC = tcCoef(mode == 2 ? 25.f : 12.f, sr), memC = tcCoef(600.f, sr);
        float minGr = 0.f;
        for (int i = 0; i < n; ++i)
        {
            hpS[0] += hpA * (L[i] - hpS[0]); hpS[1] += hpA * (R[i] - hpS[1]);   // HPF 1er ordre sur le détecteur
            const float s = std::max(std::abs(L[i] - hpS[0]), std::abs(R[i] - hpS[1]));
            env = s > env ? s : s + pkR * (env - s);
            rms = s * s + rmsC * (rms - s * s);
            float det;
            if (mode == 0) det = 0.5f * (env + std::sqrt(rms) * 1.41f);
            else if (mode == 1) det = env;
            else det = std::sqrt(rms) * 1.41f;
            const float lvl = lin2dB(det);
            const float over = lvl - thr;
            float tgt = 0.f;
            if (knee > 0.01f && 2.f * over > -knee && 2.f * over < knee) { const float t = over + knee * 0.5f; tgt = (1.f - 1.f / R_) * t * t / (2.f * knee); }
            else if (2.f * over >= knee) tgt = (1.f - 1.f / R_) * over;
            float rc;
            if (tgt > gr) rc = aC;
            else
            {
                float r2 = rel;
                if (mode == 1) r2 = rel * (1.f - 0.5f * std::min(1.f, tgt / 12.f));
                else if (mode == 2) r2 = rel * (0.4f + 2.6f * std::min(1.f, mem / 10.f));
                rc = tcCoef(r2, sr);
            }
            gr = tgt + rc * (gr - tgt);
            mem = gr + memC * (mem - gr);
            const float g = dB2lin(-gr) * mg;
            const float gm = 1.f + (g - 1.f) * mix;
            L[i] *= gm; R[i] *= gm;
            minGr = std::max(minGr, gr);
        }
        meter = minGr;
    }
private:
    double sr = 44100; float env = 0, rms = 0, gr = 0, mem = 0, hpS[2] {};
};

// =====================================================================================
// 05 DE-ESS : split-band / wide, détecteur passe-bande, écoute
// =====================================================================================
class DeessModule : public Module
{
public:
    void prepare(double s, int) override { sr = s; reset(); }
    void reset() override { det.reset(); band.reset(); env = 0.f; gr = 0.f; }
    void process(float* L, float* R, int n, const float* p, const Ctx&) override
    {
        det.set(BQ::BP, sr, p[pDeess::freq], p[pDeess::width]);
        band.set(BQ::BP, sr, p[pDeess::freq], p[pDeess::width] * 0.7);
        const float thr = p[pDeess::thresh], amt = p[pDeess::amount] * 0.01f;
        const float ratio = 1.f + amt * 9.f;
        const float aC = tcCoef(p[pDeess::attack], sr), rC = tcCoef(p[pDeess::release], sr);
        const bool wide = (int) p[pDeess::mode] == 1, listen = p[pDeess::listen] > 0.5f;
        const float og = dB2lin(p[pDeess::out]), mix = p[pDeess::mix] * 0.01f;
        float maxGr = 0.f;
        for (int i = 0; i < n; ++i)
        {
            const float s = det.run(0, 0.5f * (L[i] + R[i]));
            const float a = std::abs(s);
            env = a > env ? a + aC * (env - a) : a + rC * (env - a);
            const float over = lin2dB(env) - thr;
            const float tgt = over > 0.f ? std::min(24.f, over * (1.f - 1.f / ratio) * (1.f + amt)) : 0.f;
            gr = tgt > gr ? tgt + aC * (gr - tgt) : tgt + rC * (gr - tgt);
            const float g = dB2lin(-gr);
            const float in[2] = { L[i], R[i] };
            float out[2];
            for (int c = 0; c < 2; ++c)
            {
                const float bp = band.run(c, in[c]);
                if (listen) out[c] = bp;
                else
                {
                    const float proc = wide ? in[c] * g : in[c] - (1.f - g) * bp;
                    out[c] = (in[c] + (proc - in[c]) * mix) * og;
                }
            }
            L[i] = out[0]; R[i] = out[1];
            maxGr = std::max(maxGr, gr);
        }
        meter = maxGr;
    }
private:
    double sr = 44100; BQ det, band; float env = 0, gr = 0;
};

// =====================================================================================
// 06 DRIVE : saturation (Soft ADAA / Tube asym. ADAA / Hard / Fold), tilt, filtres
// =====================================================================================
class DriveModule : public Module
{
public:
    void prepare(double s, int) override { sr = s; reset(); }
    void reset() override { pre.reset(); lo.reset(); hi.reset(); post.reset(); xp[0] = xp[1] = 0.f; dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0.f; }
    void process(float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const int type = (int) p[pDrive::type];
        const float drv = p[pDrive::drive];
        const float tone = p[pDrive::tone];
        pre.set(BQ::HP, sr, p[pDrive::lowcut], 0.7071);
        lo.set(BQ::LowShelf, sr, 600.0, 0.7071, -tone * 0.06);
        hi.set(BQ::HighShelf, sr, 2500.0, 0.7071, tone * 0.06);
        post.set(BQ::LP, sr, p[pDrive::highcut], 0.7071);
        const float gin = dB2lin(drv);
        const float comp = p[pDrive::levcomp] > 0.5f ? dB2lin(-drv * 0.5f) : 1.f;
        const float og = dB2lin(p[pDrive::out]), mix = p[pDrive::mix] * 0.01f;
        const float dcR = 1.f - 2.f * kPi * 12.f / (float) sr;
        float* ch[2] = { L, R };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const float dry = ch[c][i];
                float x = pre.run(c, dry) * gin;
                float y;
                switch (type)
                {
                    case 0: y = adaa(c, x, 0.f); break;
                    case 1: { y = adaa(c, x + 0.35f, 0.f) - std::tanh(0.35f); y += 0.12f * y * y; break; }
                    case 2: { const float ax = std::abs(x); y = x / std::pow(1.f + ax * ax * ax * ax, 0.25f); break; }
                    default: y = std::sin(juce::jlimit(-6.f, 6.f, x) * 0.9f); break;
                }
                const float dcy = y - dcX[c] + dcR * dcY[c]; dcX[c] = y; dcY[c] = dcy; y = dcy;
                y = lo.run(c, y); y = hi.run(c, y); y = post.run(c, y);
                y *= comp * og;
                ch[c][i] = dry + (y - dry) * mix;
            }
    }
private:
    double sr = 44100; BQ pre, lo, hi, post; float xp[2] {}, dcX[2] {}, dcY[2] {};
    static inline float F(float x) { const float a = std::abs(x); return a + std::log1p(std::exp(-2.f * a)) - 0.69314718f; }
    inline float adaa(int c, float x, float) // tanh anti-aliasé (ADAA 1er ordre)
    {
        const float dx = x - xp[c]; float y;
        if (std::abs(dx) < 1e-4f) y = std::tanh(0.5f * (x + xp[c])); else y = (F(x) - F(xp[c])) / dx;
        xp[c] = x; return y;
    }
};
} // namespace tc
