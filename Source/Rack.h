#pragma once
#include "DspVoice.h"
#include "DspFx.h"
#include <memory>

namespace tc
{
struct RackParams
{
    std::array<std::atomic<float>*, NUM_MODS> on {};
    std::array<std::vector<std::atomic<float>*>, NUM_MODS> p;
    std::atomic<float>* gIn = nullptr; std::atomic<float>* gOut = nullptr;
    std::atomic<float>* gMix = nullptr; std::atomic<float>* gBypass = nullptr;
};

// Moteur : chaîne de 12 modules dans l'ordre du rack, bypass individuel/global, wet/dry, gains.
class RackEngine
{
public:
    std::atomic<int> order[NUM_MODS];
    std::atomic<int> presentMask { (1 << NUM_MODS) - 1 };
    RackParams params;
    std::atomic<float> inPk[2], outPk[2];

    RackEngine()
    {
        mods[TUNE] = std::make_unique<TuneModule>();   mods[GATE] = std::make_unique<GateModule>();
        mods[EQ] = std::make_unique<EQModule>();       mods[COMP] = std::make_unique<CompModule>();
        mods[DEESS] = std::make_unique<DeessModule>(); mods[DRIVE] = std::make_unique<DriveModule>();
        mods[DOUBLE] = std::make_unique<DoubleModule>(); mods[CHORUS] = std::make_unique<ChorusModule>();
        mods[DELAY] = std::make_unique<DelayModule>(); mods[VERB] = std::make_unique<VerbModule>();
        mods[HAZE] = std::make_unique<HazeModule>();   mods[LIMIT] = std::make_unique<LimitModule>();
        for (int i = 0; i < NUM_MODS; ++i) order[i] = i;
        for (auto& a : inPk) a = 0.f;
        for (auto& a : outPk) a = 0.f;
    }

    void prepare(double sampleRate, int maxBlock)
    {
        sr = sampleRate; maxN = maxBlock;
        for (auto& m : mods) m->prepare(sr, maxBlock);
        lat = mods[TUNE]->latency(sr) + mods[LIMIT]->latency(sr);
        for (auto& d : dryDl) d.init(lat + maxBlock + 8);
        tmp[0].assign((size_t) maxBlock, 0.f); tmp[1].assign((size_t) maxBlock, 0.f); fs.assign((size_t) maxBlock, 0.f);
        reset();
    }
    void reset()
    {
        for (auto& m : mods) m->reset();
        for (auto& d : dryDl) d.clear();
        for (int i = 0; i < NUM_MODS; ++i) { fade[i] = isOn(i) ? 1.f : 0.f; tail[i] = 0; }
        gInPrev = 1.f; gOutPrev = 1.f; mixS = -1.f;
    }
    int latencySamples() const { return lat; }
    float meter(int mod) const { return mods[(size_t) mod]->meter.load(); }

    void process(float* L, float* R, int n, double bpm)
    {
        if (n > maxN) { process(L, R, maxN, bpm); process(L + maxN, R + maxN, n - maxN, bpm); return; }
        // gain d'entrée
        const float gi = dB2lin(params.gIn->load());
        const float gi0 = gInPrev; gInPrev = gi;
        float pkL = 0.f, pkR = 0.f;
        for (int i = 0; i < n; ++i)
        {
            const float g = gi0 + (gi - gi0) * (float) (i + 1) / (float) n;
            L[i] *= g; R[i] *= g;
            pkL = std::max(pkL, std::abs(L[i])); pkR = std::max(pkR, std::abs(R[i]));
            dryDl[0].push(L[i]); dryDl[1].push(R[i]);
        }
        inPk[0] = std::max(inPk[0].load(), pkL); inPk[1] = std::max(inPk[1].load(), pkR);

        Ctx ctx; ctx.sr = sr; ctx.bpm = bpm;
        const int pm = presentMask.load();
        const float fstep = 1.f / (0.008f * (float) sr);
        float vals[40];
        for (int s = 0; s < NUM_MODS; ++s)
        {
            const int m = juce::jlimit(0, NUM_MODS - 1, order[s].load());
            Module& mod = *mods[(size_t) m];
            const int np = (int) params.p[(size_t) m].size();
            for (int i = 0; i < np && i < 40; ++i) vals[i] = params.p[(size_t) m][(size_t) i]->load();
            const bool en = ((pm >> m) & 1) != 0 && params.on[(size_t) m]->load() > 0.5f;

            if (mod.alwaysRun()) { ctx.active = en; mod.process(L, R, n, vals, ctx); continue; }
            ctx.active = true;
            const float tgt = en ? 1.f : 0.f;
            float f = fade[m];
            if (mod.isTail())
            {
                if (f == 0.f && !en && tail[m] <= 0) continue;
                for (int i = 0; i < n; ++i)
                {
                    if (f < tgt) f = std::min(tgt, f + fstep); else if (f > tgt) f = std::max(tgt, f - fstep);
                    fs[(size_t) i] = f; tmp[0][(size_t) i] = L[i] * f; tmp[1][(size_t) i] = R[i] * f;
                }
                mod.process(tmp[0].data(), tmp[1].data(), n, vals, ctx);
                for (int i = 0; i < n; ++i)
                {
                    L[i] = L[i] * (1.f - fs[(size_t) i]) + tmp[0][(size_t) i];
                    R[i] = R[i] * (1.f - fs[(size_t) i]) + tmp[1][(size_t) i];
                }
                tail[m] = (en || f > 0.f) ? (int) (8.0 * sr) : tail[m] - n;
                fade[m] = f;
                continue;
            }
            if (f == 0.f && !en) continue;
            if (f == 1.f && en) { mod.process(L, R, n, vals, ctx); continue; }
            std::copy(L, L + n, tmp[0].begin()); std::copy(R, R + n, tmp[1].begin());
            mod.process(tmp[0].data(), tmp[1].data(), n, vals, ctx);
            for (int i = 0; i < n; ++i)
            {
                if (f < tgt) f = std::min(tgt, f + fstep); else if (f > tgt) f = std::max(tgt, f - fstep);
                L[i] += (tmp[0][(size_t) i] - L[i]) * f; R[i] += (tmp[1][(size_t) i] - R[i]) * f;
            }
            fade[m] = f;
        }

        // wet/dry global + bypass + gain de sortie
        const float mixT = params.gBypass->load() > 0.5f ? 0.f : params.gMix->load() * 0.01f;
        if (mixS < 0.f) mixS = mixT;
        const float go = dB2lin(params.gOut->load()), go0 = gOutPrev; gOutPrev = go;
        const float mA = tcCoef(10.f, sr);
        float oL = 0.f, oR = 0.f;
        for (int i = 0; i < n; ++i)
        {
            mixS = mixT + mA * (mixS - mixT);
            const int back = lat + n - 1 - i;   // le bloc entier a déjà été écrit dans la ligne
            const float dL = dryDl[0].tap(back), dR = dryDl[1].tap(back);
            const float g = go0 + (go - go0) * (float) (i + 1) / (float) n;
            L[i] = (dL + (L[i] - dL) * mixS) * g; R[i] = (dR + (R[i] - dR) * mixS) * g;
            oL = std::max(oL, std::abs(L[i])); oR = std::max(oR, std::abs(R[i]));
        }
        outPk[0] = std::max(outPk[0].load(), oL); outPk[1] = std::max(outPk[1].load(), oR);
    }

private:
    bool isOn(int m) const { return params.on[(size_t) m] != nullptr && params.on[(size_t) m]->load() > 0.5f; }
    double sr = 44100.0; int maxN = 512, lat = 0;
    std::array<std::unique_ptr<Module>, NUM_MODS> mods;
    DelayLine dryDl[2];
    std::vector<float> tmp[2], fs;
    float fade[NUM_MODS] {}; int tail[NUM_MODS] {};
    float gInPrev = 1.f, gOutPrev = 1.f, mixS = -1.f;
};
} // namespace tc
