#include "PluginEditor.h"
using namespace ui;

TreacleEditor::TreacleEditor(TreacleProcessor& p)
    : AudioProcessorEditor(&p), proc(p), home(p), rack(p), presets(p)
{
    setLookAndFeel(&look);
    const char* names[3] = { "HOME", "RACK", "PRESETS" };
    for (int i = 0; i < 3; ++i)
    {
        tabs[i].setButtonText(names[i]); tabs[i].setClickingTogglesState(true); tabs[i].setRadioGroupId(5);
        tabs[i].onClick = [this, i] { showTab(i); }; addAndMakeVisible(tabs[i]);
    }
    undoB.setButtonText("Undo"); redoB.setButtonText("Redo"); saveB.setButtonText("Save"); abB.setButtonText("A");
    undoB.onClick = [this] { proc.undo(); rack.refresh(); };
    redoB.onClick = [this] { proc.redo(); rack.refresh(); };
    saveB.onClick = [this] { showSaveDialog(); };
    abB.onClick = [this] { proc.toggleAB(); rack.refresh(); };
    for (auto* b : { &undoB, &redoB, &saveB, &abB }) addAndMakeVisible(b);
    bypassB.setButtonText("BYPASS ALL"); bypassB.setClickingTogglesState(true); addAndMakeVisible(bypassB);
    bypassAtt = std::make_unique<juce::ButtonParameterAttachment>(*proc.apvts.getParameter("g_bypass"), bypassB, nullptr);
    bypassB.onClick = [this] { proc.commit(); };
    addAndMakeVisible(home); addChildComponent(rack); addChildComponent(presets);
    presets.onSaveRequest = [this] { showSaveDialog(); };
    presets.onLoaded = [this] { rack.refresh(); home.refresh(); };
    tabs[0].setToggleState(true, juce::dontSendNotification);
    setResizable(true, true); setResizeLimits(980, 640, 1900, 1100); setSize(1200, 720);
    setWantsKeyboardFocus(true);
    startTimerHz(20);
}

void TreacleEditor::showTab(int t)
{
    tab = t; home.setVisible(t == 0); rack.setVisible(t == 1); presets.setVisible(t == 2);
    if (t == 1) rack.refresh();
    if (t == 2) presets.scan();
}

void TreacleEditor::showSaveDialog()
{
    auto* aw = new juce::AlertWindow("Save preset", "Name and category of the preset", juce::MessageBoxIconType::NoIcon, this);
    const auto cur = proc.getPresetName();
    aw->addTextEditor("name", cur == "INIT" || cur == "Dino" ? juce::String("My preset") : cur, "Name");
    aw->addComboBox("cat", tc::presetCategories(), "Category");
    aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey)); aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<TreacleEditor> sp(this);
    aw->enterModalState(true, juce::ModalCallbackFunction::create([sp, aw](int r) {
        if (r != 1 || sp == nullptr) return;
        const auto name = aw->getTextEditorContents("name"); const auto cat = aw->getComboBoxComponent("cat")->getText();
        sp->proc.saveUserPreset(name, cat); sp->presets.scan();
    }), true);
}

bool TreacleEditor::keyPressed(const juce::KeyPress& k)
{
    const auto cmd = juce::ModifierKeys::commandModifier;
    if (k == juce::KeyPress('z', cmd, 0)) { proc.undo(); rack.refresh(); return true; }
    if (k == juce::KeyPress('y', cmd, 0) || k == juce::KeyPress('z', cmd | juce::ModifierKeys::shiftModifier, 0)) { proc.redo(); rack.refresh(); return true; }
    return false;
}

void TreacleEditor::timerCallback()
{
    undoB.setEnabled(proc.canUndo()); redoB.setEnabled(proc.canRedo());
    abB.setButtonText(proc.currentSlot() == 0 ? "A" : "B");
    const auto name = proc.getPresetName() + (proc.isDirty() ? " *" : "");
    if (name != lastName) { lastName = name; repaint(0, 0, getWidth(), 56); }
    int on = 0; for (int m = 0; m < tc::NUM_MODS; ++m) if (proc.getParamPlain(tc::onID(m)) > 0.5f) on |= 1 << m;
    const auto o = proc.getOrder(); const int pm = proc.engine.presentMask.load(), lk = proc.getLockMask();
    const bool structural = o != lastOrder || pm != lastPresent || lk != lastLock;
    if (structural) { lastOrder = o; lastPresent = pm; lastLock = lk; if (tab == 1) rack.refresh(); home.refresh(); }
    if (on != lastOn) { lastOn = on; home.refresh(); if (tab == 1) for (auto* c : rack.content.cards) c->repaint(); }
    if (tab == 1) for (auto* c : rack.content.cards)
    {
        const float g = (c->mod == tc::COMP || c->mod == tc::GATE || c->mod == tc::DEESS || c->mod == tc::LIMIT) ? proc.engine.meter(c->mod) : 0.f;
        if (std::abs(g - c->gr) > 0.2f) { c->gr = g; c->repaint(0, ModuleCard::HEAD - 4, c->getWidth(), 6); }
    }
}

void TreacleEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    g.setGradientFill(juce::ColourGradient(panel, 0, 0, bg, 0, 56.f, false)); g.fillRect(0, 0, getWidth(), 56);
    g.setColour(line); g.drawLine(0, 56.f, (float) getWidth(), 56.f);
    g.setColour(magenta); g.setFont(F(24.f, true)); g.drawText("TREACLE", 18, 8, 150, 28, juce::Justification::centredLeft);
    g.setColour(dim); g.setFont(F(10.5f)); g.drawText("VOCAL CHAIN  -  12 modules", 20, 34, 200, 14, juce::Justification::centredLeft);
    g.setColour(ink); g.setFont(F(15.f, true));
    g.drawText(lastName.isEmpty() ? proc.getPresetName() : lastName, 480, 10, 300, 36, juce::Justification::centred);
}

void TreacleEditor::resized()
{
    auto r = getLocalBounds(); auto bar = r.removeFromTop(56).reduced(8, 10);
    bar.removeFromLeft(214);
    for (auto& t : tabs) t.setBounds(bar.removeFromLeft(92).reduced(3, 0));
    auto rightBar = bar.removeFromRight(560);
    bypassB.setBounds(rightBar.removeFromRight(110)); rightBar.removeFromRight(8);
    abB.setBounds(rightBar.removeFromRight(44)); rightBar.removeFromRight(6);
    saveB.setBounds(rightBar.removeFromRight(66)); rightBar.removeFromRight(6);
    redoB.setBounds(rightBar.removeFromRight(66)); rightBar.removeFromRight(6);
    undoB.setBounds(rightBar.removeFromRight(66));
    home.setBounds(r); rack.setBounds(r); presets.setBounds(r);
}
