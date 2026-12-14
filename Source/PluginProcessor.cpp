#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace tc;

juce::AudioProcessorValueTreeState::ParameterLayout TreacleProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto fmt = [](float mn, float mx) {
        return [mn, mx](float v, int) {
            const float r = mx - mn;
            return juce::String(v, r >= 200.f ? 0 : (r >= 20.f ? 1 : 2));
        };
    };
    auto gg = std::make_unique<juce::AudioProcessorParameterGroup>("global", "Global", "|");
    gg->addChild(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "g_in", 1 }, "Input Gain",
        juce::NormalisableRange<float>(-24.f, 24.f, 0.f), 0.f, juce::AudioParameterFloatAttributes().withLabel("dB").withStringFromValueFunction(fmt(-24, 24))));
    gg->addChild(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "g_out", 1 }, "Output Gain",
        juce::NormalisableRange<float>(-24.f, 24.f, 0.f), 0.f, juce::AudioParameterFloatAttributes().withLabel("dB").withStringFromValueFunction(fmt(-24, 24))));
    gg->addChild(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "g_mix", 1 }, "Global Mix",
        juce::NormalisableRange<float>(0.f, 100.f, 0.f), 100.f, juce::AudioParameterFloatAttributes().withLabel("%").withStringFromValueFunction(fmt(0, 100))));
    gg->addChild(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "g_bypass", 1 }, "Bypass All", false));
    layout.add(std::move(gg));

    for (const auto& m : getModules())
    {
        auto g = std::make_unique<juce::AudioProcessorParameterGroup>(m.id, m.name, "|");
        g->addChild(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { m.id + "_on", 1 }, m.name + " On", m.defOn));
        for (const auto& p : m.params)
        {
            const juce::ParameterID pid { m.id + "_" + p.id, 1 };
            const juce::String nm = m.name + " " + p.name;
            if (p.kind == tc::Knob)
            {
                juce::NormalisableRange<float> r(p.mn, p.mx, 0.f);
                if (p.mid > p.mn && p.mid < p.mx) r.setSkewForCentre(p.mid);
                g->addChild(std::make_unique<juce::AudioParameterFloat>(pid, nm, r, p.def,
                    juce::AudioParameterFloatAttributes().withLabel(p.unit).withStringFromValueFunction(fmt(p.mn, p.mx))));
            }
            else if (p.kind == tc::Choice)
                g->addChild(std::make_unique<juce::AudioParameterChoice>(pid, nm, p.choices, (int) p.def));
            else
                g->addChild(std::make_unique<juce::AudioParameterBool>(pid, nm, p.def > 0.5f));
        }
        layout.add(std::move(g));
    }
    return layout;
}

TreacleProcessor::TreacleProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TREACLE", createLayout())
{
    for (int m = 0; m < NUM_MODS; ++m)
    {
        engine.params.on[(size_t) m] = apvts.getRawParameterValue(onID(m));
        for (size_t i = 0; i < getModules()[(size_t) m].params.size(); ++i)
            engine.params.p[(size_t) m].push_back(apvts.getRawParameterValue(paramID(m, (int) i)));
    }
    engine.params.gIn = apvts.getRawParameterValue("g_in"); engine.params.gOut = apvts.getRawParameterValue("g_out");
    engine.params.gMix = apvts.getRawParameterValue("g_mix"); engine.params.gBypass = apvts.getRawParameterValue("g_bypass");
    apvts.state.setProperty("preset", "INIT", nullptr);
    writeRackState();
    hist.push_back(apvts.copyState()); histIdx = 0;
}

bool TreacleProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet();
    return o == i && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo());
}

void TreacleProcessor::prepareToPlay(double sr, int block)
{
    engine.prepare(sr, std::max(1024, block));
    monoR.assign((size_t) std::max(1024, block) + 8, 0.f);
    setLatencySamples(engine.latencySamples());
}

void TreacleProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nIn = getTotalNumInputChannels(), n = buffer.getNumSamples();
    for (int c = nIn; c < getTotalNumOutputChannels(); ++c) buffer.clear(c, 0, n);
    double bpm = 120.0;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) bpm = *b;
    float* l = buffer.getWritePointer(0);
    if (buffer.getNumChannels() >= 2) { engine.process(l, buffer.getWritePointer(1), n, bpm); return; }
    // mono : on duplique, on traite en stéréo, puis on replie
    for (int s = 0; s < n; s += (int) monoR.size() - 8)
    {
        const int k = std::min(n - s, (int) monoR.size() - 8);
        std::copy(l + s, l + s + k, monoR.begin());
        engine.process(l + s, monoR.data(), k, bpm);
        for (int i = 0; i < k; ++i) l[s + i] = 0.5f * (l[s + i] + monoR[(size_t) i]);
    }
}

juce::AudioProcessorEditor* TreacleProcessor::createEditor() { return new TreacleEditor(*this); }

// ------------------------------------------------------------------ rack
std::array<int, NUM_MODS> TreacleProcessor::getOrder() const
{
    std::array<int, NUM_MODS> o {};
    for (int i = 0; i < NUM_MODS; ++i) o[(size_t) i] = engine.order[i].load();
    return o;
}
void TreacleProcessor::setOrder(const std::array<int, NUM_MODS>& o)
{
    for (int i = 0; i < NUM_MODS; ++i) engine.order[i] = o[(size_t) i];
    writeRackState();
}
void TreacleProcessor::setPresent(int m, bool p)
{
    int pm = engine.presentMask.load(); pm = p ? (pm | (1 << m)) : (pm & ~(1 << m));
    engine.presentMask = pm; writeRackState();
}
void TreacleProcessor::setLocked(int m, bool l) { lockMask = l ? (lockMask | (1 << m)) : (lockMask & ~(1 << m)); writeRackState(); }

void TreacleProcessor::writeRackState()
{
    juce::StringArray s; for (int i = 0; i < NUM_MODS; ++i) s.add(juce::String(engine.order[i].load()));
    apvts.state.setProperty("order", s.joinIntoString(","), nullptr);
    apvts.state.setProperty("present", engine.presentMask.load(), nullptr);
    apvts.state.setProperty("locked", lockMask, nullptr);
    apvts.state.setProperty("version", 1, nullptr);
}

void TreacleProcessor::syncRackFromState()
{
    const auto toks = juce::StringArray::fromTokens(apvts.state.getProperty("order", "").toString(), ",", "");
    std::array<int, NUM_MODS> o {}; std::array<bool, NUM_MODS> used {}; int k = 0; bool ok = toks.size() == NUM_MODS;
    for (auto& t : toks) { const int v = t.getIntValue(); if (v < 0 || v >= NUM_MODS || used[(size_t) v]) { ok = false; break; } used[(size_t) v] = true; o[(size_t) k++] = v; }
    if (!ok) for (int i = 0; i < NUM_MODS; ++i) o[(size_t) i] = i;
    for (int i = 0; i < NUM_MODS; ++i) engine.order[i] = o[(size_t) i];
    engine.presentMask = (int) apvts.state.getProperty("present", (1 << NUM_MODS) - 1) & ((1 << NUM_MODS) - 1);
    lockMask = (int) apvts.state.getProperty("locked", 0);
}

void TreacleProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    writeRackState();
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}
void TreacleProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            syncRackFromState();
            hist.clear(); hist.push_back(apvts.copyState()); histIdx = 0; dirty = false;
        }
}

// ------------------------------------------------------------------ historique / A-B
void TreacleProcessor::commit()
{
    writeRackState();
    auto t = apvts.copyState();
    if (!hist.empty() && t.isEquivalentTo(hist[(size_t) histIdx])) return;
    hist.resize((size_t) histIdx + 1); hist.push_back(t); ++histIdx;
    if (hist.size() > 120) { hist.erase(hist.begin()); --histIdx; }
    dirty = true;
}
void TreacleProcessor::restoreFromTree(const juce::ValueTree& t)
{
    apvts.replaceState(t.createCopy()); syncRackFromState();
}
void TreacleProcessor::undo() { if (canUndo()) { --histIdx; restoreFromTree(hist[(size_t) histIdx]); dirty = true; } }
void TreacleProcessor::redo() { if (canRedo()) { ++histIdx; restoreFromTree(hist[(size_t) histIdx]); dirty = true; } }

void TreacleProcessor::toggleAB()
{
    writeRackState();
    slot[abCur] = apvts.copyState();
    abCur ^= 1;
    if (!slot[abCur].isValid()) slot[abCur] = slot[abCur ^ 1].createCopy();
    restoreFromTree(slot[abCur]);
    commit();
}
void TreacleProcessor::copyToOtherSlot() { writeRackState(); slot[abCur ^ 1] = apvts.copyState(); }

// ------------------------------------------------------------------ presets
void TreacleProcessor::setParamPlain(const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
}
float TreacleProcessor::getParamPlain(const juce::String& id) const
{
    if (auto* p = apvts.getParameter(id)) return p->convertFrom0to1(p->getValue());
    return 0.f;
}
void TreacleProcessor::resetAll(bool keepLocked)
{
    for (int m = 0; m < NUM_MODS; ++m)
    {
        if (keepLocked && isLocked(m)) continue;
        resetModule(m);
    }
}
void TreacleProcessor::resetModule(int m)
{
    const auto& md = getModules()[(size_t) m];
    setParamPlain(onID(m), md.defOn ? 1.f : 0.f);
    for (const auto& p : md.params) setParamPlain(md.id + "_" + p.id, p.def);
}
void TreacleProcessor::applyValues(const std::vector<std::pair<juce::String, float>>& values)
{
    for (auto& kv : values) setParamPlain(kv.first, kv.second);
}
void TreacleProcessor::applyChanges(const std::vector<DinoChange>& changes)
{
    commit();
    for (auto& c : changes) setParamPlain(c.id, c.newV);
    setPresetName("Dino");
    commit();
}
void TreacleProcessor::loadFactoryPreset(int index)
{
    const auto& all = factoryPresets();
    if (index < 0 || index >= (int) all.size()) return;
    commit();
    const auto& pr = all[(size_t) index];
    resetAll(false);
    std::array<int, NUM_MODS> o {}; for (int i = 0; i < NUM_MODS; ++i) o[(size_t) i] = i;
    if (pr.order.size() == (size_t) NUM_MODS) for (int i = 0; i < NUM_MODS; ++i) o[(size_t) i] = pr.order[(size_t) i];
    engine.presentMask = (1 << NUM_MODS) - 1;
    for (int i = 0; i < NUM_MODS; ++i) engine.order[i] = o[(size_t) i];
    applyValues(pr.values);
    setPresetName(pr.name);
    apvts.state.setProperty("category", pr.category, nullptr);
    writeRackState();
    commit(); dirty = false;
}
void TreacleProcessor::loadModulePreset(int idx)
{
    const auto& all = modulePresets();
    if (idx < 0 || idx >= (int) all.size()) return;
    commit();
    resetModule(all[(size_t) idx].module);
    applyValues(all[(size_t) idx].values);
    commit();
}
juce::File TreacleProcessor::userPresetDir()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("TreacleVocalChain").getChildFile("Presets");
}
bool TreacleProcessor::saveUserPreset(const juce::String& name, const juce::String& category)
{
    const auto clean = juce::File::createLegalFileName(name.trim());
    if (clean.isEmpty()) return false;
    auto dir = userPresetDir().getChildFile(juce::File::createLegalFileName(category.isEmpty() ? "User" : category));
    if (!dir.createDirectory().wasOk()) return false;
    setPresetName(name.trim()); apvts.state.setProperty("category", category.isEmpty() ? "User" : category, nullptr);
    apvts.state.setProperty("author", juce::SystemStats::getFullUserName(), nullptr);
    writeRackState();
    auto xml = apvts.copyState().createXml();
    const bool ok = xml != nullptr && xml->writeTo(dir.getChildFile(clean + ".tcpreset"));
    if (ok) dirty = false;
    return ok;
}
bool TreacleProcessor::loadUserPreset(const juce::File& f)
{
    auto xml = juce::XmlDocument::parse(f);
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType())) return false;
    commit();
    restoreFromTree(juce::ValueTree::fromXml(*xml));
    commit(); dirty = false;
    return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TreacleProcessor(); }
