#include "Presets.h"
#include <map>

namespace tc
{
using IL = std::initializer_list<std::pair<const char*, float>>;
static ValueList V(IL l) { ValueList v; for (auto& p : l) v.emplace_back(p.first, p.second); return v; }

juce::StringArray presetCategories()
{
    return { "Clean vocal", "Rap/Trap", "Melodic rap", "Aggressive rap", "Pop vocal", "Bright vocal", "Dark vocal",
             "Wide vocal", "Doubled/ad-libs", "Radio/telephone", "Lo-fi", "Ambient", "Performance live", "Spoken word/podcast" };
}

const std::vector<PresetDef>& factoryPresets()
{
    static const std::vector<PresetDef> p = {
        { "INIT", "Clean vocal", "Chaîne neutre : tous les modules désactivés, limiteur de sécurité actif.", V({ { "limit_on", 1 } }), {} },
        { "Clean Lead", "Clean vocal", "Voix lead naturelle, propre et présente.", V({
            { "eq_on", 1 }, { "eq_hpf", 80 }, { "eq_midf", 3200 }, { "eq_midg", 1.5f }, { "eq_air", 2 },
            { "comp_on", 1 }, { "comp_mode", 0 }, { "comp_thresh", -20 }, { "comp_ratio", 3 },
            { "deess_on", 1 }, { "deess_amount", 40 }, { "verb_on", 1 }, { "verb_type", 1 }, { "verb_mix", 9 }, { "limit_on", 1 } }), {} },
        { "Trap Core", "Rap/Trap", "Voix rap serrée, présente, avec double et écho discrets.", V({
            { "gate_on", 1 }, { "gate_thresh", -42 }, { "tune_on", 1 }, { "tune_speed", 45 }, { "tune_scale", 2 },
            { "eq_on", 1 }, { "eq_hpf", 90 }, { "eq_midf", 3000 }, { "eq_midg", 2 }, { "eq_air", 2.5f },
            { "comp_on", 1 }, { "comp_mode", 1 }, { "comp_thresh", -24 }, { "comp_ratio", 5 }, { "comp_attack", 8 }, { "comp_release", 90 },
            { "deess_on", 1 }, { "deess_amount", 50 }, { "drive_on", 1 }, { "drive_type", 1 }, { "drive_drive", 5 }, { "drive_mix", 40 },
            { "double_on", 1 }, { "double_amount", 32 }, { "delay_on", 1 }, { "delay_div", 4 }, { "delay_mix", 12 }, { "delay_duck", 60 },
            { "verb_on", 1 }, { "verb_type", 0 }, { "verb_mix", 10 }, { "limit_on", 1 }, { "limit_in", 3 } }), {} },
        { "Melodic Float", "Melodic rap", "Chant mélodique tunné, large et aérien.", V({
            { "tune_on", 1 }, { "tune_speed", 15 }, { "tune_scale", 2 }, { "eq_on", 1 }, { "eq_hpf", 100 }, { "eq_air", 3.5f }, { "eq_highg", 1.5f },
            { "comp_on", 1 }, { "comp_mode", 2 }, { "comp_thresh", -20 }, { "comp_ratio", 3 }, { "deess_on", 1 },
            { "double_on", 1 }, { "double_amount", 40 }, { "chorus_on", 1 }, { "chorus_mix", 14 },
            { "delay_on", 1 }, { "delay_div", 2 }, { "delay_mix", 18 }, { "delay_fb", 42 },
            { "verb_on", 1 }, { "verb_type", 1 }, { "verb_mix", 20 }, { "haze_on", 1 }, { "haze_mix", 14 }, { "limit_on", 1 } }), {} },
        { "Rage Grit", "Aggressive rap", "Voix agressive saturée, compressée à fond.", V({
            { "gate_on", 1 }, { "gate_mode", 1 }, { "eq_on", 1 }, { "eq_hpf", 120 }, { "eq_midf", 2800 }, { "eq_midg", 3 }, { "eq_air", 1.5f },
            { "comp_on", 1 }, { "comp_mode", 1 }, { "comp_thresh", -28 }, { "comp_ratio", 8 }, { "comp_attack", 4 }, { "comp_release", 60 },
            { "deess_on", 1 }, { "deess_amount", 60 }, { "drive_on", 1 }, { "drive_type", 2 }, { "drive_drive", 14 }, { "drive_mix", 70 },
            { "double_on", 1 }, { "double_amount", 45 }, { "delay_on", 1 }, { "delay_mix", 8 }, { "verb_on", 1 }, { "verb_mix", 10 },
            { "limit_on", 1 }, { "limit_in", 5 } }), {} },
        { "Pop Gloss", "Pop vocal", "Voix pop brillante, large et lissée.", V({
            { "tune_on", 1 }, { "tune_speed", 22 }, { "tune_scale", 1 }, { "eq_on", 1 }, { "eq_hpf", 90 }, { "eq_highg", 2 }, { "eq_air", 4 },
            { "comp_on", 1 }, { "comp_mode", 0 }, { "comp_thresh", -22 }, { "comp_ratio", 3.5f }, { "deess_on", 1 }, { "deess_amount", 60 },
            { "chorus_on", 1 }, { "chorus_mix", 12 }, { "double_on", 1 }, { "double_amount", 35 },
            { "verb_on", 1 }, { "verb_type", 1 }, { "verb_mix", 16 }, { "limit_on", 1 } }), {} },
        { "Bright Air", "Bright vocal", "Haut du spectre ouvert, sifflantes maîtrisées.", V({
            { "eq_on", 1 }, { "eq_hpf", 110 }, { "eq_highg", 4 }, { "eq_highf", 6500 }, { "eq_air", 5 }, { "eq_midf", 3500 }, { "eq_midg", 1.5f },
            { "comp_on", 1 }, { "comp_mode", 0 }, { "deess_on", 1 }, { "deess_thresh", -32 }, { "deess_amount", 70 },
            { "verb_on", 1 }, { "verb_type", 1 }, { "verb_high", 14000 }, { "verb_mix", 12 }, { "limit_on", 1 } }), {} },
        { "Dark Velvet", "Dark vocal", "Voix sombre et chaude, aigus adoucis.", V({
            { "eq_on", 1 }, { "eq_lowg", 2.5f }, { "eq_highg", -3 }, { "eq_highf", 5000 }, { "eq_air", -2 },
            { "comp_on", 1 }, { "comp_mode", 2 }, { "comp_thresh", -20 }, { "comp_ratio", 3 },
            { "drive_on", 1 }, { "drive_type", 1 }, { "drive_drive", 6 }, { "drive_mix", 50 }, { "drive_highcut", 9000 },
            { "verb_on", 1 }, { "verb_type", 2 }, { "verb_high", 5000 }, { "verb_mix", 20 }, { "limit_on", 1 } }), {} },
        { "Wide Stack", "Wide vocal", "Empilement large type chœur, mono-compatible.", V({
            { "eq_on", 1 }, { "eq_hpf", 100 }, { "eq_air", 3 }, { "comp_on", 1 }, { "deess_on", 1 },
            { "double_on", 1 }, { "double_voices", 1 }, { "double_amount", 65 }, { "double_width", 100 },
            { "chorus_on", 1 }, { "chorus_voices", 2 }, { "chorus_mix", 25 }, { "verb_on", 1 }, { "verb_type", 1 }, { "verb_mix", 15 }, { "limit_on", 1 } }), {} },
        { "Ad-lib Spray", "Doubled/ad-libs", "Ad-libs diffus : écho pointé, hall et reverse swell.", V({
            { "eq_on", 1 }, { "eq_hpf", 160 }, { "eq_air", 3 }, { "comp_on", 1 }, { "comp_mode", 1 },
            { "double_on", 1 }, { "double_amount", 55 }, { "delay_on", 1 }, { "delay_div", 5 }, { "delay_mix", 28 }, { "delay_fb", 45 },
            { "verb_on", 1 }, { "verb_type", 2 }, { "verb_mix", 25 }, { "haze_on", 1 }, { "haze_mix", 22 }, { "limit_on", 1 } }), {} },
        { "Radio Call", "Radio/telephone", "Bande étroite façon téléphone/radio.", V({
            { "eq_on", 1 }, { "eq_hpf", 450 }, { "eq_slope", 1 }, { "eq_highf", 3400 }, { "eq_highg", -10 }, { "eq_midf", 1500 }, { "eq_midg", 4 }, { "eq_midq", 1.4f },
            { "comp_on", 1 }, { "comp_mode", 1 }, { "comp_thresh", -30 }, { "comp_ratio", 8 }, { "drive_on", 1 }, { "drive_type", 0 }, { "drive_drive", 10 }, { "drive_mix", 55 },
            { "limit_on", 1 } }), {} },
        { "Lo-fi Tape", "Lo-fi", "Voix sourde, saturée, chorus lent façon cassette.", V({
            { "eq_on", 1 }, { "eq_hpf", 200 }, { "eq_highf", 4000 }, { "eq_highg", -6 }, { "eq_air", -4 },
            { "comp_on", 1 }, { "comp_mode", 2 }, { "drive_on", 1 }, { "drive_type", 1 }, { "drive_drive", 12 }, { "drive_mix", 80 },
            { "chorus_on", 1 }, { "chorus_rate", 0.3f }, { "chorus_depth", 60 }, { "chorus_mix", 40 }, { "verb_on", 1 }, { "verb_type", 0 }, { "verb_mix", 12 }, { "limit_on", 1 } }), {} },
        { "Dream Haze", "Ambient", "Ambiance éthérée : swells inversés, hall long, écho.", V({
            { "tune_on", 1 }, { "tune_speed", 40 }, { "eq_on", 1 }, { "eq_hpf", 120 }, { "eq_air", 3 }, { "comp_on", 1 }, { "comp_mode", 2 }, { "deess_on", 1 },
            { "chorus_on", 1 }, { "chorus_mix", 20 }, { "delay_on", 1 }, { "delay_div", 1 }, { "delay_mix", 25 }, { "delay_fb", 50 },
            { "verb_on", 1 }, { "verb_type", 2 }, { "verb_decay", 80 }, { "verb_mix", 35 }, { "haze_on", 1 }, { "haze_time", 1200 }, { "haze_mix", 35 }, { "limit_on", 1 } }), {} },
        { "Live Stage", "Performance live", "Prise live : gate doux, compression franche, petite salle.", V({
            { "gate_on", 1 }, { "gate_thresh", -46 }, { "eq_on", 1 }, { "eq_hpf", 120 }, { "eq_midf", 3000 }, { "eq_midg", 2 },
            { "comp_on", 1 }, { "comp_mode", 1 }, { "comp_thresh", -22 }, { "comp_ratio", 4 }, { "deess_on", 1 },
            { "verb_on", 1 }, { "verb_type", 0 }, { "verb_decay", 35 }, { "verb_mix", 15 }, { "limit_on", 1 } }), {} },
        { "Podcast Voice", "Spoken word/podcast", "Voix parlée claire et régulière, sans effets d'espace.", V({
            { "gate_on", 1 }, { "gate_thresh", -42 }, { "gate_range", -30 }, { "eq_on", 1 }, { "eq_hpf", 90 }, { "eq_lowg", -2 }, { "eq_midf", 3500 }, { "eq_midg", 2.5f },
            { "comp_on", 1 }, { "comp_mode", 0 }, { "comp_thresh", -24 }, { "comp_ratio", 3.5f }, { "deess_on", 1 }, { "deess_amount", 60 },
            { "limit_on", 1 }, { "limit_ceil", -1.5f } }), {} },
        { "Hard Tune Robot", "Pop vocal", "Correction instantanée, effet robotique.", V({
            { "tune_on", 1 }, { "tune_speed", 0 }, { "tune_scale", 0 }, { "eq_on", 1 }, { "eq_hpf", 100 }, { "eq_air", 2 },
            { "comp_on", 1 }, { "comp_mode", 1 }, { "deess_on", 1 }, { "verb_on", 1 }, { "verb_mix", 8 }, { "limit_on", 1 } }), {} },
    };
    return p;
}

const std::vector<ModPreset>& modulePresets()
{
    static const std::vector<ModPreset> p = {
        { TUNE, "Natural", V({ { "tune_speed", 80 }, { "tune_amount", 70 }, { "tune_human", 40 } }) },
        { TUNE, "Hard (instant)", V({ { "tune_speed", 0 }, { "tune_amount", 100 } }) },
        { TUNE, "Slow Glide", V({ { "tune_speed", 200 }, { "tune_amount", 90 } }) },
        { GATE, "Soft Breath", V({ { "gate_thresh", -48 }, { "gate_range", -25 }, { "gate_mode", 0 }, { "gate_release", 220 } }) },
        { GATE, "Tight", V({ { "gate_thresh", -38 }, { "gate_range", -70 }, { "gate_mode", 1 }, { "gate_hold", 30 }, { "gate_release", 80 } }) },
        { EQ, "Presence", V({ { "eq_hpf", 80 }, { "eq_midf", 3500 }, { "eq_midg", 3 }, { "eq_highg", 1.5f }, { "eq_air", 3 } }) },
        { EQ, "Warm", V({ { "eq_hpf", 70 }, { "eq_lowg", 2.5f }, { "eq_highg", -2 } }) },
        { EQ, "Telephone", V({ { "eq_hpf", 450 }, { "eq_slope", 1 }, { "eq_highf", 3500 }, { "eq_highg", -9 }, { "eq_midf", 1500 }, { "eq_midg", 4 } }) },
        { COMP, "Smooth Leveler", V({ { "comp_mode", 0 }, { "comp_thresh", -22 }, { "comp_ratio", 3 } }) },
        { COMP, "Punchy FET", V({ { "comp_mode", 1 }, { "comp_ratio", 6 }, { "comp_thresh", -24 }, { "comp_attack", 8 }, { "comp_release", 70 } }) },
        { COMP, "Opto Glue", V({ { "comp_mode", 2 }, { "comp_ratio", 3 }, { "comp_thresh", -18 }, { "comp_release", 300 } }) },
        { DEESS, "Gentle", V({ { "deess_thresh", -30 }, { "deess_amount", 35 } }) },
        { DEESS, "Strong", V({ { "deess_thresh", -36 }, { "deess_amount", 75 }, { "deess_freq", 6500 } }) },
        { DRIVE, "Warm Tube", V({ { "drive_type", 1 }, { "drive_drive", 8 }, { "drive_tone", -20 }, { "drive_mix", 70 } }) },
        { DRIVE, "Crunch", V({ { "drive_type", 2 }, { "drive_drive", 16 }, { "drive_mix", 60 } }) },
        { DRIVE, "Fold Fuzz", V({ { "drive_type", 3 }, { "drive_drive", 14 }, { "drive_mix", 40 } }) },
        { DOUBLE, "Subtle", V({ { "double_voices", 0 }, { "double_amount", 30 }, { "double_timing", 14 } }) },
        { DOUBLE, "Wide Quad", V({ { "double_voices", 1 }, { "double_amount", 60 }, { "double_width", 100 } }) },
        { CHORUS, "Shimmer", V({ { "chorus_rate", 0.8f }, { "chorus_depth", 35 }, { "chorus_mix", 25 }, { "chorus_voices", 2 } }) },
        { CHORUS, "Slow Wide", V({ { "chorus_rate", 0.25f }, { "chorus_depth", 55 }, { "chorus_delay", 18 }, { "chorus_mix", 35 } }) },
        { DELAY, "Eighth Bounce", V({ { "delay_sync", 1 }, { "delay_div", 4 }, { "delay_fb", 35 } }) },
        { DELAY, "Slap", V({ { "delay_sync", 0 }, { "delay_timel", 95 }, { "delay_timer", 95 }, { "delay_fb", 8 }, { "delay_pingpong", 0 } }) },
        { DELAY, "Dotted Dream", V({ { "delay_div", 5 }, { "delay_fb", 45 }, { "delay_high", 4500 } }) },
        { VERB, "Small Room", V({ { "verb_type", 0 }, { "verb_size", 35 }, { "verb_decay", 30 } }) },
        { VERB, "Bright Plate", V({ { "verb_type", 1 }, { "verb_size", 55 }, { "verb_decay", 45 }, { "verb_high", 12000 } }) },
        { VERB, "Big Hall", V({ { "verb_type", 2 }, { "verb_size", 80 }, { "verb_decay", 75 }, { "verb_pre", 30 } }) },
        { HAZE, "Soft Swell", V({ { "haze_time", 800 }, { "haze_mix", 22 } }) },
        { HAZE, "Long Bloom", V({ { "haze_time", 1800 }, { "haze_cloud", 60 }, { "haze_mix", 30 } }) },
        { LIMIT, "Safe", V({ { "limit_in", 0 }, { "limit_ceil", -1 } }) },
        { LIMIT, "Loud", V({ { "limit_in", 6 }, { "limit_ceil", -0.5f }, { "limit_rel", 60 } }) },
    };
    return p;
}

// ==================================================================================== Dino
namespace
{
juce::String fold(const juce::String& s)
{
    juce::String r = s.toLowerCase();
    const char* from = "\xC3\xA9\xC3\xA8\xC3\xAA\xC3\xAB\xC3\xA0\xC3\xA2\xC3\xAE\xC3\xAF\xC3\xB4\xC3\xB9\xC3\xBB\xC3\xA7";
    juce::ignoreUnused(from);
    r = r.replace(juce::CharPointer_UTF8("\xC3\xA9"), "e").replace(juce::CharPointer_UTF8("\xC3\xA8"), "e")
         .replace(juce::CharPointer_UTF8("\xC3\xAA"), "e").replace(juce::CharPointer_UTF8("\xC3\xAB"), "e")
         .replace(juce::CharPointer_UTF8("\xC3\xA0"), "a").replace(juce::CharPointer_UTF8("\xC3\xA2"), "a")
         .replace(juce::CharPointer_UTF8("\xC3\xAE"), "i").replace(juce::CharPointer_UTF8("\xC3\xAF"), "i")
         .replace(juce::CharPointer_UTF8("\xC3\xB4"), "o").replace(juce::CharPointer_UTF8("\xC3\xB9"), "u")
         .replace(juce::CharPointer_UTF8("\xC3\xBB"), "u").replace(juce::CharPointer_UTF8("\xC3\xA7"), "c");
    return r;
}
}

juce::StringArray dinoSuggestions()
{
    return { "Voix brillante, large et aérienne façon pop",
             "Trap sombre et agressif avec un peu d'écho",
             "Naturelle et propre pour un podcast",
             "Autotune dur avec réverbe hall et delay",
             "Rêveuse, ambiante, avec des swells inversés" };
}

DinoResult dinoBuild(const juce::String& promptIn, juce::AudioProcessorValueTreeState& apvts, int lockMask)
{
    DinoResult res;
    const juce::String t = " " + fold(promptIn) + " ";
    if (t.trim().isEmpty()) { res.message = "Décris le son voulu (ex. « voix brillante et large avec un peu de reverb »)."; return res; }

    auto has = [&](std::initializer_list<const char*> ws) { for (auto w : ws) if (t.contains(w)) return true; return false; };
    float I = 1.f;
    if (has({ "leger", "subtil", "light", "subtle", "doux ", "soft", "un peu", "slight", "discret" })) I = 0.55f;
    if (has({ "tres ", "extreme", "heavy", "beaucoup", "intense", "very ", "max", "enorme", "massive" })) I = 1.5f;

    // valeurs de travail : départ = défauts des modules non verrouillés, valeurs actuelles pour les verrouillés
    std::map<juce::String, float> nv;
    for (int m = 0; m < NUM_MODS; ++m)
    {
        const auto& md = getModules()[(size_t) m];
        const bool lk = ((lockMask >> m) & 1) != 0;
        auto cur = [&](const juce::String& id, float def) { if (!lk) return def; auto* p = apvts.getParameter(id); return p ? p->convertFrom0to1(p->getValue()) : def; };
        nv[onID(m)] = cur(onID(m), md.defOn ? 1.f : 0.f);
        for (auto& pd : md.params) nv[md.id + "_" + pd.id] = cur(md.id + "_" + pd.id, pd.def);
    }
    auto S = [&](const char* id, float v) {
        const juce::String ids(id); const int m = findModule(ids.upToFirstOccurrenceOf("_", false, false));
        if (m < 0 || ((lockMask >> m) & 1)) return;
        const juce::String sub = ids.fromFirstOccurrenceOf("_", false, false);
        if (sub != "on") for (auto& pd : getModules()[(size_t) m].params) if (pd.id == sub) v = juce::jlimit(pd.mn, pd.mx, v);
        nv[ids] = v;
    };
    auto lerp = [](float a, float b, float x) { return a + (b - a) * x; };

    int matched = 0;
    auto note = [&](const juce::String& s) { res.notes.add(s); ++matched; };

    // base : une chaîne de vocale raisonnable
    S("eq_on", 1); S("eq_hpf", 80); S("comp_on", 1); S("comp_mode", 0); S("comp_thresh", -20); S("comp_ratio", 3);
    S("deess_on", 1); S("deess_amount", 40); S("limit_on", 1);

    const bool pop = has({ "pop", "melodi", "chant", "sing", "ballad" });
    const bool trap = has({ "trap", "rap", "hiphop", "hip-hop", "drill", "rage" });
    if (trap) { note("Rap/Trap : gate, compresseur FET, double discret"); S("gate_on", 1); S("gate_thresh", -42); S("comp_mode", 1); S("comp_ratio", 5); S("comp_thresh", -24);
                S("double_on", 1); S("double_amount", 32 * I); S("eq_air", 2.5f); S("eq_midg", 2); S("eq_midf", 3000); }
    if (pop) { note("Mélodique/pop : compresseur Opto, tune doux, chorus léger"); S("comp_mode", 2); S("tune_on", 1); S("tune_speed", 30); S("tune_scale", 1); S("chorus_on", 1); S("chorus_mix", 10 * I);
               S("eq_air", 3); S("verb_on", 1); S("verb_type", 1); S("verb_mix", 14 * I); }
    if (has({ "bright", "brillan", "aerien", "air", "clair", "crisp", "presence", "ouvert" })) {
        note("Brillance : haut du spectre et air relevés, de-esser renforcé");
        S("eq_highg", 3 * I); S("eq_highf", 6500); S("eq_air", 4 * I); S("eq_midf", 3200); S("eq_midg", 1.5f * I); S("deess_amount", 60); S("deess_thresh", -32); }
    if (has({ "dark", "sombre", "sourd", "mat ", "grave" })) {
        note("Son sombre : aigus adoucis, bas renforcés"); S("eq_highg", -3 * I); S("eq_highf", 5000); S("eq_lowg", 2 * I); S("eq_air", -2 * I); S("verb_high", 5000); }
    if (has({ "warm", "chaud", "rond", "velours", "velvet", "analog" })) {
        note("Chaleur : bas médium + saturation tube douce"); S("eq_lowg", 2 * I); S("eq_lowf", 150); S("drive_on", 1); S("drive_type", 1); S("drive_drive", 6 * I); S("drive_mix", 55); }
    if (has({ "aggress", "dirty", "sale", "sature", "distor", "gritty", "grain", "crunch", "punch", "hard core", "violent" })) {
        note("Agressif : saturation, compresseur FET rapide, gate"); S("drive_on", 1); S("drive_type", 2); S("drive_drive", 11 * I); S("drive_mix", 65);
        S("comp_mode", 1); S("comp_ratio", 7); S("comp_thresh", -26); S("comp_attack", 5); S("gate_on", 1); S("eq_midf", 2800); S("eq_midg", 2.5f); }
    if (has({ "propre", "clean", "naturel", "natural", "transparent", "pur " })) {
        note("Propre/naturel : pas de saturation, compression douce"); S("drive_on", 0); S("comp_mode", 0); S("comp_ratio", 2.5f); S("tune_amount", 70); }
    if (has({ "wide", "large", "stereo", "elargi", "spacieu", "spacious", "empile", "chorus" })) {
        note("Largeur : double + chorus"); S("double_on", 1); S("double_amount", 45 + 15 * I); S("double_width", 100); S("chorus_on", 1); S("chorus_mix", 15 * I); S("chorus_voices", 2); }
    if (has({ "double", "adlib", "ad-lib", "ad lib", "back", "choeur", "choir" })) {
        note("Doublage : voix artificielles + écho + reverb"); S("double_on", 1); S("double_amount", 55); S("double_voices", 1);
        S("delay_on", 1); S("delay_div", 4); S("delay_mix", 14); S("verb_on", 1); S("verb_mix", 16); }
    if (has({ "autotune", "auto-tune", "auto tune", "robot", "t-pain", "tpain", "hard tune", "tune dur", "dur" })) {
        note("Autotune dur : Tune instantané (choisis la tonalité dans Tune)"); S("tune_on", 1); S("tune_speed", 3); S("tune_amount", 100); S("tune_scale", has({ "mineur", "minor" }) ? 2.f : 1.f); }
    else if (has({ "tune", "pitch", "justesse", "correction", "faux" })) {
        note("Correction de hauteur modérée"); S("tune_on", 1); S("tune_speed", has({ "naturel", "natural", "subtil" }) ? 80.f : 30.f); S("tune_amount", 85); }
    if (has({ "reverb", "verb", "espace", "hall", "room", "plate", "ambian", "atmosph", "salle", "cathedr", "cathed" })) {
        const bool hall = has({ "hall", "cathed", "grande", "big", "huge", "enorme", "ambian", "atmosph" });
        const bool room = has({ "room", "studio", "salle", "petite", "small" });
        note(juce::String("Réverbération ") + (hall ? "Hall" : room ? "Room" : "Plate"));
        S("verb_on", 1); S("verb_type", hall ? 2.f : room ? 0.f : 1.f); S("verb_mix", 8 + 14 * I); S("verb_decay", hall ? 70.f : 45.f); S("verb_size", hall ? 75.f : 50.f); }
    if (has({ "delay", "echo", "slap", "ping" })) {
        note("Delay synchronisé"); S("delay_on", 1); S("delay_mix", 8 + 12 * I);
        if (has({ "slap" })) { S("delay_sync", 0); S("delay_timel", 95); S("delay_timer", 95); S("delay_fb", 8); S("delay_pingpong", 0); }
        else { S("delay_sync", 1); S("delay_div", has({ "1/4", "noire", "quarter" }) ? 1.f : 4.f); S("delay_fb", 35); S("delay_duck", 55); } }
    if (has({ "haze", "reverse", "swell", "inverse", "reve", "dream", "ambient", "ethere" })) {
        note("Haze : gonflements inversés"); S("haze_on", 1); S("haze_mix", 18 + 14 * I); S("haze_cloud", 45); S("verb_on", 1); S("verb_mix", 18); S("verb_type", 2); }
    if (has({ "radio", "telephone", "phone", "talkie", "megaphone" })) {
        note("Radio/téléphone : bande étroite + saturation"); S("eq_hpf", 450); S("eq_slope", 1); S("eq_highf", 3400); S("eq_highg", -10); S("eq_midf", 1500); S("eq_midg", 4);
        S("drive_on", 1); S("drive_type", 0); S("drive_drive", 9); S("drive_mix", 55); S("comp_mode", 1); S("comp_ratio", 8); S("verb_on", 0); }
    if (has({ "lofi", "lo-fi", "cassette", "tape", "vintage" })) {
        note("Lo-fi : filtre, saturation, chorus lent"); S("eq_hpf", 200); S("eq_highf", 4000); S("eq_highg", -6); S("drive_on", 1); S("drive_type", 1); S("drive_drive", 12); S("drive_mix", 80);
        S("chorus_on", 1); S("chorus_rate", 0.3f); S("chorus_depth", 60); S("chorus_mix", 35); }
    if (has({ "podcast", "parle", "spoken", "speech", "narrat", "voix off", "interview" })) {
        note("Voix parlée : gate, compression régulière, présence"); S("gate_on", 1); S("gate_thresh", -42); S("gate_range", -30); S("eq_hpf", 90); S("eq_lowg", -2); S("eq_midf", 3500); S("eq_midg", 2.5f);
        S("comp_mode", 0); S("comp_ratio", 3.5f); S("comp_thresh", -24); S("deess_amount", 60); S("verb_on", 0); S("delay_on", 0); S("tune_on", 0); S("drive_on", 0); }
    if (has({ "sibil", "sifflant", "harsh", "agressif dans les aigus", " s trop" })) {
        note("Sifflantes : de-esser renforcé"); S("deess_on", 1); S("deess_thresh", -34); S("deess_amount", 75); }
    if (has({ "bruit", "noise", "silence", "souffle", "respiration", "gate" })) {
        note("Bruit : gate doux"); S("gate_on", 1); S("gate_thresh", -42); S("gate_mode", 0); S("gate_range", -35); }
    if (has({ "loud", "fort ", "puissant", "devant", "forward", "upfront", "present", "serre", "dense" })) {
        note("Voix devant : compression plus ferme, gain limiteur"); S("comp_ratio", 5); S("comp_thresh", -26); S("limit_in", 3 * I); S("eq_midg", 2); S("eq_midf", 3000); }
    if (has({ "sec ", "dry", "proche", "intime", "close", "sans effet" })) {
        note("Son sec : espace et delay retirés"); S("verb_on", 0); S("delay_on", 0); S("haze_on", 0); }
    if (has({ "doux", "smooth", "silky", "soyeux", "lisse" })) { note("Lissage : compresseur Opto, aigus légèrement adoucis"); S("comp_mode", 2); S("eq_highg", -1.5f); S("drive_on", 0); }
    if (has({ "punch", "dynamique" }) && !has({ "aggress" })) { note("Punch : compresseur FET à attaque lente"); S("comp_mode", 1); S("comp_attack", 15); S("comp_release", 80); }
    juce::ignoreUnused(lerp);

    if (matched == 0)
    {
        res.message = "Je n'ai pas reconnu de style dans cette description. Essaie des mots comme brillant, sombre, large, agressif, propre, autotune, reverb, delay, podcast, lo-fi, radio…";
        return res;
    }
    for (auto& kv : nv)
    {
        auto* p = apvts.getParameter(kv.first);
        if (p == nullptr) continue;
        const float cur = p->convertFrom0to1(p->getValue());
        if (std::abs(cur - kv.second) > 1e-3f) res.changes.push_back({ kv.first, cur, kv.second });
    }
    res.ok = true;
    res.message = juce::String(res.changes.size()) + " réglage(s) proposé(s) sur " + juce::String(matched) + " intention(s) reconnue(s)"
                  + (lockMask ? " (modules verrouillés ignorés)." : ".");
    return res;
}
} // namespace tc
