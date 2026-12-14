#pragma once
// Définition déclarative de tous les modules et paramètres (source unique de vérité).
#include <juce_core/juce_core.h>
#include <vector>

namespace tc
{
enum Kind { Knob = 0, Choice = 1, Toggle = 2 };

struct PDef
{
    juce::String id, name;
    Kind kind;
    float mn, mx, def, mid;
    juce::String unit;
    juce::StringArray choices;
};

struct ModDef
{
    juce::String id, name;
    juce::StringArray cats;
    bool defOn;
    std::vector<PDef> params;
};

enum ModIdx { TUNE = 0, GATE, EQ, COMP, DEESS, DRIVE, DOUBLE, CHORUS, DELAY, VERB, HAZE, LIMIT, NUM_MODS };

// Indices des paramètres (ordre identique aux tables ci-dessous)
namespace pTune   { enum { key, scale, speed, amount, human, fine, sens, range, mix, N }; }
namespace pGate   { enum { thresh, range, attack, hold, release, hyst, sc, mode, mix, N }; }
namespace pEQ     { enum { hpf, slope, lowf, lowg, midf, midg, midq, highf, highg, air, out, mix, N }; }
namespace pComp   { enum { mode, thresh, ratio, attack, release, knee, makeup, autog, mix, sc, N }; }
namespace pDeess  { enum { freq, width, thresh, amount, attack, release, mode, listen, out, mix, N }; }
namespace pDrive  { enum { type, drive, tone, lowcut, highcut, levcomp, out, mix, N }; }
namespace pDouble { enum { voices, amount, timing, pitch, width, human, mono, N }; }
namespace pChorus { enum { rate, depth, delay, voices, width, fb, tone, mix, out, N }; }
namespace pDelay  { enum { sync, div, timel, timer, fb, pingpong, width, low, high, duck, mix, out, N }; }
namespace pVerb   { enum { type, size, decay, pre, damp, early, low, high, width, duck, mix, out, N }; }
namespace pHaze   { enum { time, sync, density, trig, cloud, filter, width, mix, N }; }
namespace pLimit  { enum { in, ceil, rel, truepeak, N }; }

inline PDef K(const char* id, const char* name, float mn, float mx, float def, const char* unit = "", float mid = 0.f)
{ return { id, name, Knob, mn, mx, def, mid, unit, {} }; }
inline PDef C(const char* id, const char* name, juce::StringArray ch, int def = 0)
{ return { id, name, Choice, 0.f, (float) ch.size() - 1.f, (float) def, 0.f, "", ch }; }
inline PDef T(const char* id, const char* name, bool def)
{ return { id, name, Toggle, 0.f, 1.f, def ? 1.f : 0.f, 0.f, "", {} }; }

inline const juce::StringArray& delayDivisions()
{
    static const juce::StringArray d { "1/2", "1/4", "1/4D", "1/4T", "1/8", "1/8D", "1/8T", "1/16", "1/16T" };
    return d;
}
inline float divisionBeats(int i)
{
    static const float b[] = { 2.f, 1.f, 1.5f, 2.f / 3.f, 0.5f, 0.75f, 1.f / 3.f, 0.25f, 1.f / 6.f };
    return b[juce::jlimit(0, 8, i)];
}

inline const std::vector<ModDef>& getModules()
{
    static const std::vector<ModDef> m = {
        { "tune", "TUNE", { "Voice" }, false, {
            C("key", "Key", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0),
            C("scale", "Scale", { "Chromatic", "Major", "Minor", "Pent Maj", "Pent Min", "Dorian", "Harm Min" }, 1),
            K("speed", "Retune", 0.f, 400.f, 25.f, "ms", 60.f),
            K("amount", "Amount", 0.f, 100.f, 100.f, "%"),
            K("human", "Humanize", 0.f, 100.f, 0.f, "%"),
            K("fine", "Fine", -100.f, 100.f, 0.f, "ct"),
            K("sens", "Tracking", -70.f, -20.f, -50.f, "dB"),
            C("range", "Range", { "Auto", "Low", "Mid", "High" }, 0),
            K("mix", "Mix", 0.f, 100.f, 100.f, "%") } },
        { "gate", "GATE", { "Dyn" }, false, {
            K("thresh", "Threshold", -80.f, 0.f, -45.f, "dB"),
            K("range", "Range", -80.f, 0.f, -40.f, "dB"),
            K("attack", "Attack", 0.05f, 50.f, 1.f, "ms", 5.f),
            K("hold", "Hold", 0.f, 500.f, 60.f, "ms", 60.f),
            K("release", "Release", 5.f, 1000.f, 150.f, "ms", 100.f),
            K("hyst", "Hysteresis", 0.f, 12.f, 4.f, "dB"),
            K("sc", "SC HPF", 20.f, 2000.f, 100.f, "Hz", 150.f),
            C("mode", "Mode", { "Soft", "Hard" }, 0),
            K("mix", "Mix", 0.f, 100.f, 100.f, "%") } },
        { "eq", "EQ", { "EQ" }, false, {
            K("hpf", "HPF", 20.f, 500.f, 20.f, "Hz", 80.f),
            C("slope", "Slope", { "12 dB", "24 dB" }, 0),
            K("lowf", "Low Freq", 40.f, 400.f, 120.f, "Hz", 120.f),
            K("lowg", "Low Gain", -12.f, 12.f, 0.f, "dB"),
            K("midf", "Mid Freq", 200.f, 8000.f, 1500.f, "Hz", 1500.f),
            K("midg", "Mid Gain", -12.f, 12.f, 0.f, "dB"),
            K("midq", "Mid Q", 0.3f, 8.f, 1.f, "", 1.f),
            K("highf", "High Freq", 2000.f, 16000.f, 7000.f, "Hz", 6000.f),
            K("highg", "High Gain", -12.f, 12.f, 0.f, "dB"),
            K("air", "Air", -12.f, 12.f, 0.f, "dB"),
            K("out", "Output", -12.f, 12.f, 0.f, "dB"),
            K("mix", "Mix", 0.f, 100.f, 100.f, "%") } },
        { "comp", "COMP", { "Dyn" }, false, {
            C("mode", "Character", { "Clean", "FET", "Opto" }, 0),
            K("thresh", "Threshold", -60.f, 0.f, -18.f, "dB"),
            K("ratio", "Ratio", 1.f, 20.f, 4.f, ":1", 4.f),
            K("attack", "Attack", 0.02f, 100.f, 5.f, "ms", 5.f),
            K("release", "Release", 5.f, 1500.f, 120.f, "ms", 120.f),
            K("knee", "Knee", 0.f, 24.f, 6.f, "dB"),
            K("makeup", "Makeup", -12.f, 24.f, 0.f, "dB"),
            T("auto", "Auto Gain", true),
            K("mix", "Mix", 0.f, 100.f, 100.f, "%"),
            K("sc", "SC HPF", 20.f, 500.f, 30.f, "Hz", 100.f) } },
        { "deess", "DE-ESS", { "Dyn", "Voice" }, false, {
            K("freq", "Frequency", 3000.f, 14000.f, 7000.f, "Hz", 7000.f),
            K("width", "Width", 0.5f, 4.f, 1.5f, "Q", 1.5f),
            K("thresh", "Threshold", -60.f, 0.f, -28.f, "dB"),
            K("amount", "Amount", 0.f, 100.f, 50.f, "%"),
            K("attack", "Attack", 0.05f, 20.f, 1.f, "ms", 2.f),
            K("release", "Release", 5.f, 200.f, 40.f, "ms", 40.f),
            C("mode", "Mode", { "Split", "Wide" }, 0),
            T("listen", "Listen", false),
            K("out", "Output", -12.f, 12.f, 0.f, "dB"),
            K("mix", "Mix", 0.f, 100.f, 100.f, "%") } },
        { "drive", "DRIVE", { "Color" }, false, {
            C("type", "Type", { "Soft", "Tube", "Hard", "Fold" }, 0),
            K("drive", "Drive", 0.f, 36.f, 6.f, "dB"),
            K("tone", "Tone", -100.f, 100.f, 0.f, ""),
            K("lowcut", "Pre HPF", 20.f, 800.f, 20.f, "Hz", 100.f),
            K("highcut", "Post LPF", 2000.f, 20000.f, 20000.f, "Hz", 8000.f),
            T("levcomp", "Level Comp", true),
            K("out", "Output", -12.f, 12.f, 0.f, "dB"),
            K("mix", "Mix", 0.f, 100.f, 100.f, "%") } },
        { "double", "DOUBLE", { "Voice", "Mod" }, false, {
            C("voices", "Voices", { "2", "4" }, 0),
            K("amount", "Amount", 0.f, 100.f, 50.f, "%"),
            K("timing", "Timing", 5.f, 45.f, 20.f, "ms"),
            K("pitch", "Pitch Var", 0.f, 30.f, 8.f, "ct"),
            K("width", "Width", 0.f, 100.f, 80.f, "%"),
            K("human", "Humanize", 0.f, 100.f, 40.f, "%"),
            T("mono", "Mono Check", false) } },
        { "chorus", "CHORUS", { "Mod" }, false, {
            K("rate", "Rate", 0.05f, 5.f, 0.6f, "Hz", 0.6f),
            K("depth", "Depth", 0.f, 100.f, 40.f, "%"),
            K("delay", "Delay", 4.f, 30.f, 12.f, "ms"),
            C("voices", "Voices", { "1", "2", "3", "4" }, 1),
            K("width", "Width", 0.f, 100.f, 80.f, "%"),
            K("fb", "Feedback", -50.f, 50.f, 0.f, "%"),
            K("tone", "Tone", 1000.f, 20000.f, 12000.f, "Hz", 6000.f),
            K("mix", "Mix", 0.f, 100.f, 30.f, "%"),
            K("out", "Output", -12.f, 12.f, 0.f, "dB") } },
        { "delay", "DELAY", { "Space" }, false, {
            T("sync", "Sync", true),
            C("div", "Division", delayDivisions(), 4),
            K("timel", "Time L", 1.f, 2000.f, 350.f, "ms", 350.f),
            K("timer", "Time R", 1.f, 2000.f, 350.f, "ms", 350.f),
            K("fb", "Feedback", 0.f, 95.f, 35.f, "%"),
            T("pingpong", "Ping-Pong", true),
            K("width", "Width", 0.f, 100.f, 100.f, "%"),
            K("low", "Low Cut", 20.f, 2000.f, 200.f, "Hz", 300.f),
            K("high", "High Cut", 1000.f, 20000.f, 6000.f, "Hz", 6000.f),
            K("duck", "Ducking", 0.f, 100.f, 40.f, "%"),
            K("mix", "Mix", 0.f, 100.f, 20.f, "%"),
            K("out", "Output", -12.f, 12.f, 0.f, "dB") } },
        { "verb", "VERB", { "Space" }, false, {
            C("type", "Type", { "Room", "Plate", "Hall" }, 0),
            K("size", "Size", 0.f, 100.f, 50.f, "%"),
            K("decay", "Decay", 0.f, 100.f, 50.f, "%"),
            K("pre", "Pre-Delay", 0.f, 200.f, 15.f, "ms"),
            K("damp", "Damping", 0.f, 100.f, 50.f, "%"),
            K("early", "Early", 0.f, 100.f, 30.f, "%"),
            K("low", "Low Cut", 20.f, 1000.f, 200.f, "Hz", 150.f),
            K("high", "High Cut", 1000.f, 20000.f, 9000.f, "Hz", 6000.f),
            K("width", "Width", 0.f, 100.f, 100.f, "%"),
            K("duck", "Ducking", 0.f, 100.f, 30.f, "%"),
            K("mix", "Mix", 0.f, 100.f, 18.f, "%"),
            K("out", "Output", -12.f, 12.f, 0.f, "dB") } },
        { "haze", "HAZE", { "Space", "Color" }, false, {
            K("time", "Swell Time", 100.f, 3000.f, 800.f, "ms", 700.f),
            C("sync", "Sync", { "Free", "1/8", "1/4", "1/2", "1 bar" }, 0),
            K("density", "Density", 0.f, 100.f, 60.f, "%"),
            K("trig", "Trigger", -60.f, -10.f, -40.f, "dB"),
            K("cloud", "Cloud", 0.f, 100.f, 40.f, "%"),
            K("filter", "Filter", 1000.f, 20000.f, 8000.f, "Hz", 6000.f),
            K("width", "Width", 0.f, 100.f, 80.f, "%"),
            K("mix", "Mix", 0.f, 100.f, 30.f, "%") } },
        { "limit", "LIMIT", { "Dyn" }, true, {
            K("in", "Input", 0.f, 24.f, 0.f, "dB"),
            K("ceil", "Ceiling", -12.f, 0.f, -1.f, "dB"),
            K("rel", "Release", 10.f, 500.f, 100.f, "ms", 100.f),
            T("truepeak", "True Peak", true) } },
    };
    return m;
}

inline juce::String paramID(int mod, int p) { return getModules()[(size_t) mod].id + "_" + getModules()[(size_t) mod].params[(size_t) p].id; }
inline juce::String onID(int mod) { return getModules()[(size_t) mod].id + "_on"; }
inline int findModule(const juce::String& id)
{
    for (int i = 0; i < NUM_MODS; ++i) if (getModules()[(size_t) i].id == id) return i;
    return -1;
}
} // namespace tc
