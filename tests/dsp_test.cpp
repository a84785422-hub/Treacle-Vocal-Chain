// Tests DSP hors-ligne : valident chaque module avec des signaux synthétiques.
#include "Rack.h"
#include <cstdio>
#include <memory>
using namespace tc;

static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++fails; std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } else { std::printf("  ok  : "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

struct Harness
{
    std::vector<std::vector<std::unique_ptr<std::atomic<float>>>> pv;
    std::vector<std::unique_ptr<std::atomic<float>>> on;
    std::unique_ptr<std::atomic<float>> gin, gout, gmix, gby;
    RackEngine eng; double sr;
    Harness(double s = 48000.0, int block = 512) : sr(s)
    {
        for (int m = 0; m < NUM_MODS; ++m)
        {
            on.push_back(std::make_unique<std::atomic<float>>(0.f)); eng.params.on[(size_t) m] = on.back().get();
            pv.emplace_back();
            for (auto& d : getModules()[(size_t) m].params) { pv.back().push_back(std::make_unique<std::atomic<float>>(d.def)); eng.params.p[(size_t) m].push_back(pv.back().back().get()); }
        }
        gin = std::make_unique<std::atomic<float>>(0.f); gout = std::make_unique<std::atomic<float>>(0.f);
        gmix = std::make_unique<std::atomic<float>>(100.f); gby = std::make_unique<std::atomic<float>>(0.f);
        eng.params.gIn = gin.get(); eng.params.gOut = gout.get(); eng.params.gMix = gmix.get(); eng.params.gBypass = gby.get();
        eng.prepare(sr, block);
    }
    void set(int m, int p, float v) { pv[(size_t) m][(size_t) p]->store(v); }
    void enable(int m, bool e = true) { on[(size_t) m]->store(e ? 1.f : 0.f); }
    void run(std::vector<float>& L, std::vector<float>& R, double bpm = 120.0)
    {
        const int B = 512; const int n = (int) L.size();
        for (int i = 0; i < n; i += B) { const int k = std::min(B, n - i); eng.process(L.data() + i, R.data() + i, k, bpm); }
    }
};

static float rmsDb(const std::vector<float>& x, int a, int b)
{ double e = 0; for (int i = a; i < b; ++i) e += (double) x[(size_t) i] * x[(size_t) i]; return lin2dB((float) std::sqrt(e / std::max(1, b - a))); }
static bool finite(const std::vector<float>& x) { for (float v : x) if (!std::isfinite(v)) return false; return true; }
static float peak(const std::vector<float>& x, int a = 0) { float m = 0; for (size_t i = (size_t) a; i < x.size(); ++i) m = std::max(m, std::abs(x[i])); return m; }

// voix synthétique : série harmonique avec formants grossiers
static std::vector<float> voice(double sr, float f0, float secs, float amp = 0.3f, float vibCents = 0.f)
{
    const int n = (int) (secs * sr); std::vector<float> x((size_t) n); double ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr; const double f = f0 * std::pow(2.0, vibCents * std::sin(2 * 3.14159265 * 5.0 * t) / 1200.0);
        ph += 2 * 3.14159265358979 * f / sr; double s = 0;
        for (int h = 1; h <= 14; ++h) s += std::sin(h * ph) / h * (h * f < 3000 ? 1.0 : 0.3);
        x[(size_t) i] = (float) (s * amp);
    }
    return x;
}
// estimation de f0 par autocorrélation sur un segment
static float estF0(const std::vector<float>& x, double sr, int a, int len)
{
    int bl = 0; float bv = -1; const int tmin = (int) (sr / 900), tmax = (int) (sr / 70);
    std::vector<double> r((size_t) tmax + 2, 0.0);
    for (int tau = tmin; tau <= tmax; ++tau) { double s = 0; for (int j = 0; j < len; ++j) s += (double) x[(size_t) (a + j)] * x[(size_t) (a + j + tau)]; r[(size_t) tau] = s; }
    for (int tau = tmin + 1; tau < tmax; ++tau) if (r[(size_t) tau] > r[(size_t) tau - 1] && r[(size_t) tau] >= r[(size_t) tau + 1] && r[(size_t) tau] > bv) { bv = (float) r[(size_t) tau]; bl = tau; }
    (void) bv; // choisir le plus petit pic proche du max
    float best = 0; for (int tau = tmin + 1; tau < tmax; ++tau) if (r[(size_t) tau] > r[(size_t) tau - 1] && r[(size_t) tau] >= r[(size_t) tau + 1]) best = std::max(best, (float) r[(size_t) tau]);
    for (int tau = tmin + 1; tau < tmax; ++tau) if (r[(size_t) tau] > r[(size_t) tau - 1] && r[(size_t) tau] >= r[(size_t) tau + 1] && r[(size_t) tau] > 0.9f * best) { bl = tau; break; }
    const double a1 = r[(size_t) bl - 1], b1 = r[(size_t) bl], c1 = r[(size_t) bl + 1];
    const double d = a1 - 2 * b1 + c1; const double off = std::abs(d) > 1e-12 ? 0.5 * (a1 - c1) / d : 0.0;
    return (float) (sr / (bl + off));
}

int main()
{
    const double sr = 48000.0;
    std::printf("== Tune\n");
    {
        Harness h(sr);
        h.enable(TUNE); h.set(TUNE, pTune::key, 0); h.set(TUNE, pTune::scale, 1); h.set(TUNE, pTune::speed, 0); h.set(TUNE, pTune::range, 0);
        h.enable(LIMIT, false);
        const float fIn = 440.f * std::pow(2.f, -35.f / 1200.f);     // A4, 35 cents trop bas
        auto L = voice(sr, fIn, 2.5f), R = L;
        h.run(L, R);
        const float fOut = estF0(L, sr, (int) (1.5 * sr), 4096);
        const float cents = 1200.f * std::log2(fOut / 440.f);
        const float centsIn = 1200.f * std::log2(fIn / 440.f);
        CHECK(std::abs(cents) < 8.f, "note 35 ct trop basse corrigée : entrée %.1f ct -> sortie %.1f ct", centsIn, cents);
        CHECK(finite(L) && peak(L) < 2.f, "sortie finie, crête %.2f", peak(L));
        // gamme : Do majeur, entrée à D#4 (hors gamme) -> doit tomber sur D ou E
        Harness h2(sr); h2.enable(TUNE); h2.set(TUNE, pTune::key, 0); h2.set(TUNE, pTune::scale, 1); h2.set(TUNE, pTune::speed, 0);
        auto L2 = voice(sr, 311.13f, 2.5f), R2 = L2; h2.run(L2, R2);
        const float f2 = estF0(L2, sr, (int) (1.5 * sr), 4096); const float midi = 69.f + 12.f * std::log2(f2 / 440.f);
        CHECK(std::abs(midi - std::round(midi)) < 0.15f && (std::lround(midi) == 62 || std::lround(midi) == 64), "D#4 -> note de gamme (midi %.2f)", midi);
        // retune lent : ne corrige que partiellement vite
        Harness h3(sr); h3.enable(TUNE); h3.set(TUNE, pTune::speed, 400.f);
        h3.set(TUNE, pTune::scale, 0);
        auto L3 = voice(sr, fIn, 0.6f), R3 = L3; h3.run(L3, R3);
        CHECK(finite(L3), "retune lent stable");
        // vibrato + sans voix
        Harness h4(sr); h4.enable(TUNE); auto L4 = voice(sr, 220.f, 3.f, 0.3f, 40.f), R4 = L4; h4.run(L4, R4);
        CHECK(finite(L4) && peak(L4) < 3.f, "vibrato 40 ct stable (crête %.2f)", peak(L4));
        std::vector<float> noise(48000), nr; juce::Random rnd(7); for (auto& v : noise) v = (rnd.nextFloat() - 0.5f) * 0.2f; nr = noise;
        Harness h5(sr); h5.enable(TUNE); h5.run(noise, nr);
        CHECK(finite(noise) && peak(noise) < 0.5f, "bruit/consonnes sans explosion (crête %.2f)", peak(noise));
    }
    std::printf("== Gate\n");
    {
        Harness h(sr); h.enable(GATE); h.set(GATE, pGate::mode, 1);
        const int n = (int) (3 * sr); std::vector<float> L((size_t) n), R; juce::Random rnd(3);
        for (int i = 0; i < n; ++i) L[(size_t) i] = (rnd.nextFloat() - 0.5f) * 0.002f;          // bruit -60 dB
        auto v = voice(sr, 200.f, 1.f, 0.3f); for (int i = 0; i < (int) sr; ++i) L[(size_t) (i + (int) sr)] += v[(size_t) i];
        R = L; h.run(L, R);
        const float noiseOut = rmsDb(L, (int) (0.7 * sr), (int) (0.95 * sr)), noiseIn = -60.f - 4.77f;
        const float voiceOut = rmsDb(L, (int) (1.2 * sr), (int) (1.9 * sr));
        CHECK(noiseOut < noiseIn - 25.f, "bruit atténué : %.1f dB -> %.1f dB", noiseIn, noiseOut);
        CHECK(voiceOut > -20.f, "voix intacte : %.1f dB", voiceOut);
    }
    std::printf("== EQ\n");
    {
        Harness h(sr); h.enable(EQ); h.set(EQ, pEQ::midf, 1500.f); h.set(EQ, pEQ::midg, 6.f); h.set(EQ, pEQ::midq, 1.f);
        const int n = (int) sr; std::vector<float> L((size_t) n); for (int i = 0; i < n; ++i) L[(size_t) i] = 0.25f * std::sin(2 * 3.14159265 * 1500.0 * i / sr);
        auto R = L; const float before = rmsDb(L, 20000, 40000); h.run(L, R); const float after = rmsDb(L, 20000, 40000);
        CHECK(std::abs((after - before) - 6.f) < 0.3f, "bell +6 dB à 1,5 kHz : %.2f dB", after - before);
        Harness h2(sr); h2.enable(EQ); h2.set(EQ, pEQ::hpf, 300.f); h2.set(EQ, pEQ::slope, 1);
        std::vector<float> A((size_t) n); for (int i = 0; i < n; ++i) A[(size_t) i] = 0.25f * std::sin(2 * 3.14159265 * 60.0 * i / sr);
        auto B = A; h2.run(A, B); CHECK(rmsDb(A, 20000, 40000) < -45.f, "HPF 300 Hz 24 dB coupe 60 Hz : %.1f dB", rmsDb(A, 20000, 40000));
    }
    std::printf("== Comp\n");
    {
        for (int mode = 0; mode < 3; ++mode)
        {
            Harness h(sr); h.enable(COMP); h.set(COMP, pComp::mode, (float) mode); h.set(COMP, pComp::thresh, -20.f); h.set(COMP, pComp::ratio, 4.f);
            h.set(COMP, pComp::autog, 0.f); h.set(COMP, pComp::knee, 0.f); h.set(COMP, pComp::attack, 1.f);
            const int n = (int) (2 * sr); std::vector<float> L((size_t) n); for (int i = 0; i < n; ++i) L[(size_t) i] = 0.5f * std::sin(2 * 3.14159265 * 440.0 * i / sr);
            auto R = L; h.run(L, R);
            const float outDb = rmsDb(L, (int) (1.5 * sr), (int) (1.9 * sr)), inDb = rmsDb(R, 0, 0) ; (void) inDb;
            const float inRms = -6.02f - 3.01f;  // sinus 0.5
            const float red = inRms - outDb;
            std::printf("     mode %d : réduction %.1f dB (GR meter %.1f)\n", mode, red, h.eng.meter(COMP));
            CHECK(red > 4.f && red < 16.f && finite(L), "mode %d compresse de façon stable", mode);
        }
    }
    std::printf("== De-ess\n");
    {
        Harness h(sr); h.enable(DEESS); h.set(DEESS, pDeess::freq, 7000.f); h.set(DEESS, pDeess::thresh, -35.f); h.set(DEESS, pDeess::amount, 80.f);
        const int n = (int) sr; std::vector<float> L((size_t) n), M((size_t) n);
        for (int i = 0; i < n; ++i) { L[(size_t) i] = 0.3f * std::sin(2 * 3.14159265 * 7000.0 * i / sr); M[(size_t) i] = 0.3f * std::sin(2 * 3.14159265 * 400.0 * i / sr); }
        auto R = L, R2 = M; const float b1 = rmsDb(L, 30000, 40000), b2 = rmsDb(M, 30000, 40000); h.run(L, R);
        Harness h2(sr); h2.enable(DEESS); h2.set(DEESS, pDeess::thresh, -35.f); h2.set(DEESS, pDeess::amount, 80.f); h2.run(M, R2);
        CHECK(rmsDb(L, 30000, 40000) < b1 - 6.f, "sifflante 7 kHz réduite de %.1f dB", b1 - rmsDb(L, 30000, 40000));
        CHECK(std::abs(rmsDb(M, 30000, 40000) - b2) < 1.5f, "400 Hz préservé (%.2f dB)", rmsDb(M, 30000, 40000) - b2);
    }
    std::printf("== Drive\n");
    {
        for (int t = 0; t < 4; ++t)
        {
            Harness h(sr); h.enable(DRIVE); h.set(DRIVE, pDrive::type, (float) t); h.set(DRIVE, pDrive::drive, 24.f);
            const int n = (int) sr; std::vector<float> L((size_t) n); for (int i = 0; i < n; ++i) L[(size_t) i] = 0.3f * std::sin(2 * 3.14159265 * 220.0 * i / sr);
            auto R = L; h.run(L, R); double dc = 0; for (int i = 24000; i < 48000; ++i) dc += L[(size_t) i]; dc /= 24000;
            CHECK(std::abs(dc) < 0.01 && finite(L) && peak(L) < 3.f, "type %d : DC %.4f, crête %.2f", t, dc, peak(L));
        }
    }
    std::printf("== Double / Chorus\n");
    {
        Harness h(sr); h.enable(DOUBLE); h.set(DOUBLE, pDouble::voices, 1);
        auto L = voice(sr, 200.f, 2.f), R = L; auto L0 = L; h.run(L, R);
        double diff = 0, sum = 0; for (size_t i = 48000; i < L.size(); ++i) { diff += std::abs(L[i] - R[i]); sum += std::abs(L0[i]); }
        CHECK(diff / sum > 0.05 && finite(L) && peak(L) < 2.f, "Double élargit (écart G/D %.3f) et reste stable", diff / sum);
        Harness h2(sr); h2.enable(CHORUS); h2.set(CHORUS, pChorus::voices, 3); h2.set(CHORUS, pChorus::fb, 30.f);
        auto A = voice(sr, 200.f, 2.f), B = A; h2.run(A, B);
        CHECK(finite(A) && peak(A) < 2.f, "Chorus 4 voix + feedback stable (crête %.2f)", peak(A));
    }
    std::printf("== Delay\n");
    {
        Harness h(sr); h.enable(DELAY); h.set(DELAY, pDelay::sync, 1.f); h.set(DELAY, pDelay::div, 4.f); h.set(DELAY, pDelay::pingpong, 0.f);
        h.set(DELAY, pDelay::mix, 100.f); h.set(DELAY, pDelay::high, 20000.f); h.set(DELAY, pDelay::low, 20.f); h.set(DELAY, pDelay::duck, 0.f);
        const int n = (int) (1.5 * sr); std::vector<float> L((size_t) n, 0.f); L[(size_t) 2000] = 1.f; auto R = L; h.run(L, R, 120.0);
        int dry = -1; float pk = 0; for (int i = 1500; i < 6000; ++i) if (std::abs(L[(size_t) i]) > pk) { pk = std::abs(L[(size_t) i]); dry = i; }
        int idx = -1; pk = 0; for (int i = dry + 4000; i < n; ++i) if (std::abs(L[(size_t) i]) > pk) { pk = std::abs(L[(size_t) i]); idx = i; }
        std::printf("     son direct à %d, premier écho à %d (écart %.1f ms)\n", dry, idx, (idx - dry) * 1000.0 / sr);
        CHECK(std::abs((idx - dry) * 1000.0 / sr - 250.0) < 1.0, "1/8 à 120 BPM = 250 ms");
    }
    std::printf("== Verb\n");
    {
        for (int t = 0; t < 3; ++t)
        {
            Harness h(sr); h.enable(VERB); h.set(VERB, pVerb::type, (float) t); h.set(VERB, pVerb::mix, 100.f); h.set(VERB, pVerb::duck, 0.f);
            const int n = (int) (6 * sr); std::vector<float> L((size_t) n, 0.f); L[1000] = 0.5f; auto R = L; h.run(L, R);
            const float e1 = rmsDb(L, 3000, 9000), e2 = rmsDb(L, (int) (2 * sr), (int) (2 * sr) + 6000), e3 = rmsDb(L, (int) (5 * sr), (int) (5 * sr) + 6000);
            std::printf("     type %d : niveaux %.1f / %.1f / %.1f dB (0,1 s / 2 s / 5 s)\n", t, e1, e2, e3);
            CHECK(finite(L) && e1 > -60.f && e2 <= e1 && e3 <= e2, "type %d : queue décroissante, finie", t);
        }
    }
    {
        Harness h(sr); h.enable(VERB); h.set(VERB, pVerb::mix, 100.f); h.set(VERB, pVerb::duck, 0.f); h.set(VERB, pVerb::type, 2);
        auto L = voice(sr, 200.f, 3.f, 0.3f); auto R = L; const float inDb = rmsDb(L, 48000, 120000); h.run(L, R);
        const float o = rmsDb(L, 48000, 120000);
        CHECK(o - inDb > -3.f && o - inDb < 12.f, "niveau du Verb à 100%% : %.1f dB par rapport à l'entrée (sec + humide)", o - inDb);
    }
    std::printf("== Haze\n");
    {
        Harness h(sr); h.enable(HAZE); h.set(HAZE, pHaze::mix, 100.f);
        auto L = voice(sr, 200.f, 1.5f, 0.3f); L.resize((size_t) (5 * sr), 0.f); auto R = L; h.run(L, R);
        CHECK(finite(L) && peak(L) < 3.f && rmsDb(L, (int) (2.0 * sr), (int) (2.8 * sr)) > -70.f, "swell inversé présent après la phrase (%.1f dB), stable", rmsDb(L, (int) (2.0 * sr), (int) (2.8 * sr)));
    }
    std::printf("== Limit\n");
    {
        Harness h(sr); h.enable(LIMIT); h.set(LIMIT, pLimit::in, 18.f); h.set(LIMIT, pLimit::ceil, -3.f);
        auto L = voice(sr, 150.f, 2.f, 0.8f); juce::Random rnd(1); for (auto& v : L) v += (rnd.nextFloat() - 0.5f) * 0.5f; auto R = L; h.run(L, R);
        const float pk = peak(L, 5000), ceilLin = dB2lin(-3.f);
        CHECK(pk <= ceilLin + 1e-4f, "crête %.4f <= plafond %.4f (%.2f dBFS)", pk, ceilLin, lin2dB(pk));
        CHECK(h.eng.meter(LIMIT) > 3.f, "réduction de gain mesurée : %.1f dB", h.eng.meter(LIMIT));
    }
    std::printf("== Rack complet (tout activé, ordre inversé, 44,1 kHz, petits blocs)\n");
    for (double s2 : { 44100.0, 48000.0, 96000.0 })
    {
        Harness h(s2, 64); for (int m = 0; m < NUM_MODS; ++m) h.enable(m);
        for (int i = 0; i < NUM_MODS; ++i) h.eng.order[i] = NUM_MODS - 1 - i;
        auto L = voice(s2, 180.f, 4.f, 0.4f, 25.f); auto R = L; h.run(L, R);
        CHECK(finite(L) && finite(R) && peak(L) < 2.f, "sr %.0f : sortie finie, crête %.2f (%.1f dBFS)", s2, peak(L), lin2dB(peak(L)));
    }
    std::printf("== Latence / alignement\n");
    {
        Harness h(sr); // tout désactivé
        std::vector<float> L((size_t) 8000, 0.f); L[1000] = 1.f; auto R = L; h.run(L, R);
        int idx = 0; float pk = 0; for (size_t i = 0; i < L.size(); ++i) if (std::abs(L[i]) > pk) { pk = std::abs(L[i]); idx = (int) i; }
        std::printf("     latence rapportée %d, impulsion sortie à +%d\n", h.eng.latencySamples(), idx - 1000);
        CHECK(std::abs((idx - 1000) - h.eng.latencySamples()) <= 8, "chaîne neutre alignée sur la latence rapportée");
        Harness hb(sr); for (int m = 0; m < NUM_MODS; ++m) hb.enable(m); hb.gby->store(1.f);
        auto A = voice(sr, 200.f, 1.f); auto B = A; auto A0 = A; hb.run(A, B);
        const int lat = hb.eng.latencySamples(); double err = 0;  for (int i = 24000; i < 40000; ++i) err += std::abs(A[(size_t) i] - A0[(size_t) (i - lat)]);
        CHECK(err < 1e-3, "bypass global = signal sec retardé de la latence (erreur %.2e)", err);
    }
    std::printf("\n%s (%d échec(s))\n", fails ? "ÉCHEC" : "TOUS LES TESTS PASSENT", fails);
    return fails ? 1 : 0;
}
