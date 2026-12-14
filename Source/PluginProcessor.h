#pragma once
#include <JuceHeader.h>
#include "Rack.h"
#include "Presets.h"

class TreacleProcessor : public juce::AudioProcessor
{
public:
    TreacleProcessor();
    ~TreacleProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Treacle Vocal Chain"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- paramètres
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;
    tc::RackEngine engine;

    // ---- état du rack (ordre, modules présents, verrous) : stocké dans apvts.state
    std::array<int, tc::NUM_MODS> getOrder() const;
    void setOrder(const std::array<int, tc::NUM_MODS>& o);
    bool isPresent(int m) const { return ((engine.presentMask.load() >> m) & 1) != 0; }
    void setPresent(int m, bool p);
    bool isLocked(int m) const { return ((lockMask >> m) & 1) != 0; }
    void setLocked(int m, bool l);
    int getLockMask() const { return lockMask; }
    void syncRackFromState();

    // ---- historique Undo/Redo, A/B
    void commit();                      // enregistre l'état courant comme point d'historique
    void undo();
    void redo();
    bool canUndo() const { return histIdx > 0; }
    bool canRedo() const { return histIdx + 1 < (int) hist.size(); }
    void toggleAB();
    void copyToOtherSlot();
    int currentSlot() const { return abCur; }

    // ---- presets
    void resetAll(bool keepLocked = false);
    void applyValues(const std::vector<std::pair<juce::String, float>>& values);
    void loadFactoryPreset(int index);
    void loadModulePreset(int presetIndex);
    void resetModule(int m);
    bool saveUserPreset(const juce::String& name, const juce::String& category);
    bool loadUserPreset(const juce::File& f);
    static juce::File userPresetDir();
    juce::String getPresetName() const { return apvts.state.getProperty("preset", "INIT").toString(); }
    bool isDirty() const { return dirty; }
    void setPresetName(const juce::String& n) { apvts.state.setProperty("preset", n, nullptr); }
    void setParamPlain(const juce::String& id, float plain);
    float getParamPlain(const juce::String& id) const;
    void applyChanges(const std::vector<tc::DinoChange>& changes);

    std::atomic<bool> dinoEnabled { true };

private:
    void writeRackState();
    void restoreFromTree(const juce::ValueTree& t);
    std::vector<float> monoR;
    std::vector<juce::ValueTree> hist; int histIdx = 0;
    juce::ValueTree slot[2]; int abCur = 0;
    int lockMask = 0; bool dirty = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TreacleProcessor)
};
