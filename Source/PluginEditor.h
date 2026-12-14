#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace ui
{
using juce::Colour;
inline const Colour bg { 0xff0b0912 }, panel { 0xff15111f }, panel2 { 0xff1f1930 }, line { 0xff322a4d },
    magenta { 0xffe04bf0 }, lilac { 0xffa88bfa }, ink { 0xffece8f8 }, dim { 0xff8d85ab }, ok { 0xff5eead4 }, warn { 0xfffbbf24 };
inline juce::Font F(float h, bool bold = false) { return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)); }
}

// ===================================================================== look & feel
class TcLook : public juce::LookAndFeel_V4
{
public:
    TcLook()
    {
        using namespace ui;
        setColour(juce::ResizableWindow::backgroundColourId, bg);
        setColour(juce::ComboBox::backgroundColourId, panel2); setColour(juce::ComboBox::textColourId, ink);
        setColour(juce::ComboBox::outlineColourId, line); setColour(juce::ComboBox::arrowColourId, lilac);
        setColour(juce::PopupMenu::backgroundColourId, panel); setColour(juce::PopupMenu::textColourId, ink);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, magenta.darker(0.3f)); setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::Label::textColourId, ink);
        setColour(juce::Slider::textBoxTextColourId, dim); setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::TextEditor::backgroundColourId, panel2); setColour(juce::TextEditor::textColourId, ink);
        setColour(juce::TextEditor::outlineColourId, line); setColour(juce::TextEditor::focusedOutlineColourId, magenta);
        setColour(juce::TextButton::buttonColourId, panel2); setColour(juce::TextButton::buttonOnColourId, magenta.darker(0.2f));
        setColour(juce::TextButton::textColourOffId, ink); setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        setColour(juce::ListBox::backgroundColourId, panel); setColour(juce::ListBox::textColourId, ink);
        setColour(juce::ScrollBar::thumbColourId, lilac.withAlpha(0.45f));
        setColour(juce::AlertWindow::backgroundColourId, panel); setColour(juce::AlertWindow::textColourId, ink);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        using namespace ui;
        auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(5.f);
        const float r = std::min(b.getWidth(), b.getHeight()) * 0.5f; const auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);
        juce::Path tr; tr.addCentredArc(c.x, c.y, r - 2.f, r - 2.f, 0.f, a0, a1, true);
        g.setColour(line); g.strokePath(tr, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path v; v.addCentredArc(c.x, c.y, r - 2.f, r - 2.f, 0.f, a0, ang, true);
        g.setGradientFill(juce::ColourGradient(lilac, c.x - r, c.y, magenta, c.x + r, c.y, false));
        g.strokePath(v, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(panel2); g.fillEllipse(c.x - r * 0.62f, c.y - r * 0.62f, r * 1.24f, r * 1.24f);
        g.setColour(s.isEnabled() ? ink : dim);
        juce::Path p; p.addRoundedRectangle(-1.2f, -r * 0.58f, 2.4f, r * 0.34f, 1.f);
        g.fillPath(p, juce::AffineTransform::rotation(ang).translated(c.x, c.y));
    }
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool hl, bool) override
    {
        using namespace ui;
        auto r = b.getLocalBounds().toFloat().reduced(1.f);
        const bool on = b.getToggleState();
        g.setColour(on ? magenta.withAlpha(0.9f) : panel2); g.fillRoundedRectangle(r, 5.f);
        g.setColour(hl ? lilac : line); g.drawRoundedRectangle(r, 5.f, 1.f);
        g.setColour(on ? juce::Colours::white : dim); g.setFont(F(11.5f, true));
        g.drawText(b.getButtonText(), r.toNearestInt(), juce::Justification::centred);
    }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return ui::F(12.f); }
    juce::Font getPopupMenuFont() override { return ui::F(13.f); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return ui::F(12.5f, true); }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& bc, bool hl, bool down) override
    {
        using namespace ui;
        auto r = b.getLocalBounds().toFloat().reduced(0.5f);
        auto c = bc; if (hl) c = c.brighter(0.15f); if (down) c = c.brighter(0.3f);
        g.setColour(c); g.fillRoundedRectangle(r, 6.f);
        g.setColour(b.getToggleState() ? magenta : line); g.drawRoundedRectangle(r, 6.f, 1.f);
    }
};

// ===================================================================== petits composants
class IconButton : public juce::Button
{
public:
    enum Kind { Power, Lock, Menu, Close, Plus, Left, Right };
    explicit IconButton(Kind k) : juce::Button({}), kind(k) { if (k == Power || k == Lock) setClickingTogglesState(true); }
    void paintButton(juce::Graphics& g, bool hl, bool) override
    {
        using namespace ui;
        auto r = getLocalBounds().toFloat().reduced(3.f); const auto c = r.getCentre(); const float s = std::min(r.getWidth(), r.getHeight()) * 0.5f;
        const bool on = getToggleState();
        g.setColour(hl ? ink : (kind == Power ? (on ? magenta : dim) : (kind == Lock && on ? warn : dim)));
        const juce::PathStrokeType st(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path p;
        switch (kind)
        {
            case Power: p.addCentredArc(c.x, c.y, s * 0.8f, s * 0.8f, 0.f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true); p.startNewSubPath(c.x, c.y - s); p.lineTo(c.x, c.y - s * 0.1f); g.strokePath(p, st); break;
            case Lock: g.fillRoundedRectangle(c.x - s * 0.7f, c.y - s * 0.1f, s * 1.4f, s * 0.95f, 2.f);
                       p.addCentredArc(c.x, c.y - s * 0.1f, s * 0.45f, s * 0.55f, 0.f, -juce::MathConstants<float>::halfPi * 2.f, 0.f, true);
                       if (!on) { p.clear(); p.addCentredArc(c.x + s * 0.5f, c.y - s * 0.1f, s * 0.45f, s * 0.55f, 0.f, -juce::MathConstants<float>::pi, 0.f, true); }
                       g.strokePath(p, st); break;
            case Menu: for (int i = -1; i <= 1; ++i) g.fillEllipse(c.x + i * s * 0.6f - 1.6f, c.y - 1.6f, 3.2f, 3.2f); break;
            case Close: p.startNewSubPath(c.x - s * 0.6f, c.y - s * 0.6f); p.lineTo(c.x + s * 0.6f, c.y + s * 0.6f); p.startNewSubPath(c.x + s * 0.6f, c.y - s * 0.6f); p.lineTo(c.x - s * 0.6f, c.y + s * 0.6f); g.strokePath(p, st); break;
            case Plus: p.startNewSubPath(c.x - s * 0.7f, c.y); p.lineTo(c.x + s * 0.7f, c.y); p.startNewSubPath(c.x, c.y - s * 0.7f); p.lineTo(c.x, c.y + s * 0.7f); g.strokePath(p, st); break;
            case Left: p.startNewSubPath(c.x + s * 0.3f, c.y - s * 0.6f); p.lineTo(c.x - s * 0.3f, c.y); p.lineTo(c.x + s * 0.3f, c.y + s * 0.6f); g.strokePath(p, st); break;
            case Right: p.startNewSubPath(c.x - s * 0.3f, c.y - s * 0.6f); p.lineTo(c.x + s * 0.3f, c.y); p.lineTo(c.x - s * 0.3f, c.y + s * 0.6f); g.strokePath(p, st); break;
        }
    }
private:
    Kind kind;
};

class Knob : public juce::Component
{
public:
    Knob(TreacleProcessor& p, const juce::String& pid, const juce::String& label)
    {
        auto* par = p.apvts.getParameter(pid);
        name.setText(label, juce::dontSendNotification); name.setJustificationType(juce::Justification::centred);
        name.setFont(ui::F(11.f)); name.setColour(juce::Label::textColourId, ui::dim); name.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(name); addAndMakeVisible(s);
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 74, 14);
        s.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        s.setMouseDragSensitivity(220);
        att = std::make_unique<juce::SliderParameterAttachment>(*par, s, nullptr);
        s.setDoubleClickReturnValue(true, par->convertFrom0to1(par->getDefaultValue()));
        s.onDragEnd = [&p] { p.commit(); };
        s.onValueChange = [this, &p] { if (!s.isMouseButtonDown() && (s.isMouseOver(true) || s.hasKeyboardFocus(true))) p.commit(); };
    }
    void resized() override { auto r = getLocalBounds(); name.setBounds(r.removeFromTop(14)); s.setBounds(r); }
    juce::Label name; juce::Slider s; std::unique_ptr<juce::SliderParameterAttachment> att;
};

class ChoiceBox : public juce::Component
{
public:
    ChoiceBox(TreacleProcessor& p, const juce::String& pid, const juce::String& label)
    {
        auto* par = dynamic_cast<juce::AudioParameterChoice*>(p.apvts.getParameter(pid));
        name.setText(label, juce::dontSendNotification); name.setFont(ui::F(11.f)); name.setColour(juce::Label::textColourId, ui::dim);
        name.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(name); addAndMakeVisible(box);
        box.addItemList(par->choices, 1);
        att = std::make_unique<juce::ComboBoxParameterAttachment>(*par, box, nullptr);
        box.onChange = [&p] { p.commit(); };
    }
    void resized() override { auto r = getLocalBounds(); name.setBounds(r.removeFromTop(14)); box.setBounds(r.reduced(0, 1)); }
    juce::Label name; juce::ComboBox box; std::unique_ptr<juce::ComboBoxParameterAttachment> att;
};

class ToggleBox : public juce::Component
{
public:
    ToggleBox(TreacleProcessor& p, const juce::String& pid, const juce::String& label)
    {
        btn.setButtonText(label); addAndMakeVisible(btn);
        att = std::make_unique<juce::ButtonParameterAttachment>(*p.apvts.getParameter(pid), btn, nullptr);
        btn.onClick = [&p] { p.commit(); };
    }
    void resized() override { btn.setBounds(getLocalBounds().withTrimmedTop(14).reduced(0, 1)); }
    juce::ToggleButton btn; std::unique_ptr<juce::ButtonParameterAttachment> att;
};

class LevelMeter : public juce::Component, private juce::Timer
{
public:
    LevelMeter(std::atomic<float>& l, std::atomic<float>& r) : a(l), b(r) { startTimerHz(30); }
    void paint(juce::Graphics& g) override
    {
        using namespace ui;
        auto r = getLocalBounds().toFloat();
        const float w = (r.getWidth() - 3.f) * 0.5f;
        for (int i = 0; i < 2; ++i)
        {
            auto bar = juce::Rectangle<float>(r.getX() + i * (w + 3.f), r.getY(), w, r.getHeight());
            g.setColour(panel2); g.fillRoundedRectangle(bar, 2.f);
            const float db = tc::lin2dB(lv[i]); const float f = juce::jlimit(0.f, 1.f, (db + 60.f) / 60.f);
            g.setGradientFill(juce::ColourGradient(ok, 0, bar.getBottom(), db > -3.f ? warn : magenta, 0, bar.getY(), false));
            g.fillRoundedRectangle(bar.withTop(bar.getBottom() - bar.getHeight() * f), 2.f);
        }
    }
private:
    void timerCallback() override { lv[0] = std::max(a.exchange(0.f), lv[0] * 0.9f); lv[1] = std::max(b.exchange(0.f), lv[1] * 0.9f); repaint(); }
    std::atomic<float>& a; std::atomic<float>& b; float lv[2] { 0, 0 };
};

class GRBar : public juce::Component, private juce::Timer
{
public:
    GRBar(TreacleProcessor& p, int m, const juce::String& l) : proc(p), mod(m), label(l) { startTimerHz(24); }
    void paint(juce::Graphics& g) override
    {
        using namespace ui;
        auto r = getLocalBounds().toFloat();
        g.setColour(dim); g.setFont(F(11.f)); g.drawText(label, r.removeFromLeft(54).toNearestInt(), juce::Justification::centredLeft);
        g.setColour(panel2); g.fillRoundedRectangle(r.reduced(0, 4), 3.f);
        g.setColour(magenta); g.fillRoundedRectangle(r.reduced(0, 4).withWidth(r.getWidth() * juce::jlimit(0.f, 1.f, v / 24.f)), 3.f);
        g.setColour(ink); g.setFont(F(10.5f)); g.drawText(juce::String(v, 1) + " dB", r.toNearestInt().withTrimmedRight(4), juce::Justification::centredRight);
    }
private:
    void timerCallback() override { const float n = proc.engine.meter(mod); v = std::max(n, v * 0.85f); repaint(); }
    TreacleProcessor& proc; int mod; juce::String label; float v = 0.f;
};

// ===================================================================== carte de module
class ModuleCard : public juce::Component
{
public:
    static constexpr int W = 232, HEAD = 38, KW = 72, KH = 92, CH = 46;
    std::function<void(ModuleCard*, int)> onDrag; std::function<void(ModuleCard*)> onDrop, onSelect, onRemove;
    bool selected = false; float gr = 0.f; int mod;

    ModuleCard(TreacleProcessor& p, int m) : mod(m), proc(p), power(IconButton::Power), lockB(IconButton::Lock), menuB(IconButton::Menu), closeB(IconButton::Close)
    {
        const auto& md = tc::getModules()[(size_t) m];
        addAndMakeVisible(power); addAndMakeVisible(lockB); addAndMakeVisible(menuB); addAndMakeVisible(closeB);
        powerAtt = std::make_unique<juce::ButtonParameterAttachment>(*p.apvts.getParameter(tc::onID(m)), power, nullptr);
        power.onClick = [&p] { p.commit(); };
        lockB.setToggleState(p.isLocked(m), juce::dontSendNotification);
        lockB.onClick = [this, &p] { p.setLocked(mod, lockB.getToggleState()); p.commit(); };
        closeB.onClick = [this] { if (onRemove) onRemove(this); };
        menuB.onClick = [this] { showMenu(); };
        for (const auto& pd : md.params)
        {
            const auto id = md.id + "_" + pd.id;
            if (pd.kind == tc::Knob) { knobs.add(new Knob(p, id, pd.name)); addAndMakeVisible(knobs.getLast()); }
            else if (pd.kind == tc::Choice) { choices.add(new ChoiceBox(p, id, pd.name)); addAndMakeVisible(choices.getLast()); }
            else { toggles.add(new ToggleBox(p, id, pd.name)); addAndMakeVisible(toggles.getLast()); }
        }
    }
    int neededHeight() const
    {
        const int smalls = choices.size() + toggles.size();
        return HEAD + 8 + ((smalls + 1) / 2) * CH + ((knobs.size() + 2) / 3) * KH + 10;
    }
    void syncLock() { lockB.setToggleState(proc.isLocked(mod), juce::dontSendNotification); }
    void resized() override
    {
        auto r = getLocalBounds();
        auto head = r.removeFromTop(HEAD).reduced(6, 8);
        closeB.setBounds(head.removeFromRight(22)); menuB.setBounds(head.removeFromRight(22));
        lockB.setBounds(head.removeFromRight(22)); power.setBounds(head.removeFromRight(24));
        r.removeFromTop(8); r = r.reduced(8, 0);
        int idx = 0; const int cw = r.getWidth() / 2;
        auto place = [&](juce::Component* c) { const int row = idx / 2, col = idx % 2; c->setBounds(r.getX() + col * cw + 2, r.getY() + row * CH, cw - 4, CH - 4); ++idx; };
        for (auto* c : choices) place(c);
        for (auto* t : toggles) place(t);
        const int y0 = r.getY() + ((idx + 1) / 2) * CH;
        for (int i = 0; i < knobs.size(); ++i) knobs[i]->setBounds(r.getX() + (i % 3) * KW, y0 + (i / 3) * KH, KW, KH);
    }
    void paint(juce::Graphics& g) override
    {
        using namespace ui;
        const bool on = proc.getParamPlain(tc::onID(mod)) > 0.5f;
        auto r = getLocalBounds().toFloat().reduced(1.f);
        g.setColour(panel); g.fillRoundedRectangle(r, 12.f);
        g.setColour(selected ? lilac : (on ? magenta.withAlpha(0.55f) : line)); g.drawRoundedRectangle(r, 12.f, selected ? 2.f : 1.2f);
        g.setColour(on ? ink : dim); g.setFont(F(15.f, true));
        g.drawText(tc::getModules()[(size_t) mod].name, 28, 0, 100, HEAD, juce::Justification::centredLeft);
        g.setColour(line); for (int i = 0; i < 3; ++i) { g.fillEllipse(11.f, 12.f + i * 6.f, 3.f, 3.f); g.fillEllipse(16.f, 12.f + i * 6.f, 3.f, 3.f); }
        if (gr > 0.05f) { g.setColour(magenta); g.fillRoundedRectangle(14.f, (float) HEAD - 3.f, (getWidth() - 28.f) * juce::jlimit(0.f, 1.f, gr / 20.f), 2.f, 1.f); }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.y < HEAD) { grab = e.x; dragging = false; if (onSelect) onSelect(this); }
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (e.y < HEAD || dragging || e.mouseWasDraggedSinceMouseDown())
            if (grab >= 0) { dragging = true; toFront(false); if (onDrag) onDrag(this, e.getEventRelativeTo(getParentComponent()).x - grab); }
    }
    void mouseUp(const juce::MouseEvent&) override { if (dragging && onDrop) onDrop(this); dragging = false; grab = -1; }
private:
    void showMenu()
    {
        juce::PopupMenu m, sub;
        m.addItem(1, "Reset module");
        const auto& all = tc::modulePresets();
        for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].module == mod) sub.addItem(100 + i, all[(size_t) i].name);
        if (sub.getNumItems() > 0) m.addSubMenu("Module presets", sub);
        juce::Component::SafePointer<ModuleCard> sp(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&menuB), [sp](int r) {
            if (sp == nullptr || r == 0) return;
            sp->proc.commit();
            if (r == 1) sp->proc.resetModule(sp->mod); else sp->proc.loadModulePreset(r - 100);
            sp->proc.commit();
        });
    }
    TreacleProcessor& proc;
    IconButton power, lockB, menuB, closeB;
    std::unique_ptr<juce::ButtonParameterAttachment> powerAtt;
    juce::OwnedArray<Knob> knobs; juce::OwnedArray<ChoiceBox> choices; juce::OwnedArray<ToggleBox> toggles;
    int grab = -1; bool dragging = false;
};

// ===================================================================== rack (contenu scrollable)
class RackContent : public juce::Component
{
public:
    juce::String filterCat = "All", search; int selected = -1; int viewH = 400;
    explicit RackContent(TreacleProcessor& p) : proc(p)
    {
        for (int m = 0; m < tc::NUM_MODS; ++m)
        {
            auto* c = cards.add(new ModuleCard(p, m)); addChildComponent(c);
            c->onSelect = [this](ModuleCard* cc) { selected = cc->mod; for (auto* k : cards) { k->selected = (k->mod == selected); k->repaint(); } };
            c->onDrag = [this](ModuleCard* cc, int x) { cc->setTopLeftPosition(juce::jmax(0, x), cc->getY()); };
            c->onDrop = [this](ModuleCard* cc) { drop(cc); };
            c->onRemove = [this](ModuleCard* cc) { proc.setPresent(cc->mod, false); proc.commit(); refresh(); };
        }
    }
    std::vector<int> visibleList(int exclude = -1) const
    {
        std::vector<int> v; const auto o = proc.getOrder();
        for (int m : o)
        {
            if (m == exclude || !proc.isPresent(m)) continue;
            const auto& md = tc::getModules()[(size_t) m];
            if (filterCat != "All" && !md.cats.contains(filterCat) && !(filterCat == "EQ" && md.id == "eq")) continue;
            if (search.isNotEmpty() && !md.name.containsIgnoreCase(search) && !md.id.containsIgnoreCase(search) && !md.cats.joinIntoString(" ").containsIgnoreCase(search)) continue;
            v.push_back(m);
        }
        return v;
    }
    void refresh()
    {
        const auto v = visibleList();
        int h = 0; for (auto* c : cards) h = std::max(h, c->neededHeight());
        int x = 12;
        for (auto* c : cards) { c->syncLock(); c->setVisible(false); }
        for (int m : v) { auto* c = cards[m]; c->setBounds(x, 10, ModuleCard::W, h); c->setVisible(true); x += ModuleCard::W + 12; }
        setSize(std::max(x + 8, 100), std::max(h + 20, viewH));
        for (auto* k : cards) { k->selected = (k->mod == selected); k->repaint(); }
    }
    void scrollStep(juce::Viewport& vp, int dir) { vp.setViewPosition(vp.getViewPositionX() + dir * (ModuleCard::W + 12), 0); }
    juce::OwnedArray<ModuleCard> cards;
private:
    void drop(ModuleCard* dragged)
    {
        const int cx = dragged->getX() + dragged->getWidth() / 2;
        const auto others = visibleList(dragged->mod);
        int k = 0; for (int m : others) if (cards[m]->getX() + cards[m]->getWidth() / 2 < cx) ++k;
        std::vector<int> full; for (int m : proc.getOrder()) if (m != dragged->mod) full.push_back(m);
        size_t pos;
        if (others.empty()) pos = full.size();
        else if (k < (int) others.size()) pos = (size_t) (std::find(full.begin(), full.end(), others[(size_t) k]) - full.begin());
        else pos = (size_t) (std::find(full.begin(), full.end(), others.back()) - full.begin()) + 1;
        full.insert(full.begin() + (long) pos, dragged->mod);
        std::array<int, tc::NUM_MODS> o {}; for (size_t i = 0; i < full.size(); ++i) o[i] = full[i];
        proc.setOrder(o); proc.commit(); refresh();
    }
    TreacleProcessor& proc;
};

class RackPanel : public juce::Component
{
public:
    explicit RackPanel(TreacleProcessor& p) : proc(p), content(p), plus(IconButton::Plus), left(IconButton::Left), right(IconButton::Right)
    {
        for (auto* c : { "All", "Dyn", "EQ", "Color", "Voice", "Mod", "Space" })
        {
            auto* b = cats.add(new juce::TextButton(c)); b->setClickingTogglesState(true); b->setRadioGroupId(77);
            b->setToggleState(juce::String(c) == "All", juce::dontSendNotification);
            b->onClick = [this, c] { content.filterCat = c; content.refresh(); vp.setViewPosition(0, 0); };
            addAndMakeVisible(b);
        }
        searchBox.setTextToShowWhenEmpty("Search modules...", ui::dim); addAndMakeVisible(searchBox);
        searchBox.onTextChange = [this] { content.search = searchBox.getText(); content.refresh(); };
        addAndMakeVisible(plus); addAndMakeVisible(left); addAndMakeVisible(right);
        left.onClick = [this] { content.scrollStep(vp, -1); }; right.onClick = [this] { content.scrollStep(vp, 1); };
        plus.onClick = [this] {
            juce::PopupMenu m; bool any = false;
            for (int i = 0; i < tc::NUM_MODS; ++i) if (!proc.isPresent(i)) { m.addItem(i + 1, tc::getModules()[(size_t) i].name); any = true; }
            if (!any) m.addItem(999, "All modules are in the rack", false, false);
            juce::Component::SafePointer<RackPanel> sp(this);
            m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&plus), [sp](int r) {
                if (sp == nullptr || r <= 0 || r > tc::NUM_MODS) return;
                sp->proc.setPresent(r - 1, true); sp->proc.setParamPlain(tc::onID(r - 1), 1.f); sp->proc.commit(); sp->content.refresh(); });
        };
        vp.setViewedComponent(&content, false); vp.setScrollBarsShown(true, true); addAndMakeVisible(vp);
        refresh();
    }
    void refresh() { content.refresh(); }
    void resized() override
    {
        auto r = getLocalBounds().reduced(10, 6); auto bar = r.removeFromTop(34); r.removeFromTop(6);
        for (auto* b : cats) b->setBounds(bar.removeFromLeft(58).reduced(2, 2));
        bar.removeFromLeft(8); right.setBounds(bar.removeFromRight(30)); left.setBounds(bar.removeFromRight(30)); plus.setBounds(bar.removeFromRight(34));
        searchBox.setBounds(bar.removeFromLeft(220).reduced(2, 3));
        vp.setBounds(r); content.viewH = r.getHeight() - 16; content.refresh();
    }
    void paint(juce::Graphics& g) override { g.setColour(ui::dim); g.setFont(ui::F(11.f)); }
    TreacleProcessor& proc; RackContent content; juce::Viewport vp;
private:
    juce::OwnedArray<juce::TextButton> cats; juce::TextEditor searchBox; IconButton plus, left, right;
};

// ===================================================================== bandeau chaîne (HOME)
class ChainStrip : public juce::Component
{
public:
    explicit ChainStrip(TreacleProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override
    {
        using namespace ui;
        const auto o = proc.getOrder(); int n = 0; for (int m : o) if (proc.isPresent(m)) ++n;
        g.setColour(dim); g.setFont(F(11.f)); g.drawText("SIGNAL CHAIN   (click to bypass a module)", 0, 0, getWidth(), 16, juce::Justification::centredLeft);
        g.setColour(ink); g.setFont(F(11.f, true)); g.drawText("IN", 0, 24, 24, 30, juce::Justification::centred);
        const float w = (getWidth() - 70.f) / std::max(1, n);
        int i = 0;
        for (int m : o)
        {
            if (!proc.isPresent(m)) continue;
            const bool on = proc.getParamPlain(tc::onID(m)) > 0.5f;
            auto r = juce::Rectangle<float>(28.f + i * w, 24.f, w - 4.f, 30.f);
            g.setColour(on ? magenta.withAlpha(0.85f) : panel2); g.fillRoundedRectangle(r, 6.f);
            g.setColour(on ? magenta : line); g.drawRoundedRectangle(r, 6.f, 1.f);
            g.setColour(on ? juce::Colours::white : dim); g.setFont(F(10.5f, true));
            g.drawText(tc::getModules()[(size_t) m].name, r.toNearestInt(), juce::Justification::centred); ++i;
        }
        g.setColour(ink); g.drawText("OUT", getWidth() - 36, 24, 36, 30, juce::Justification::centred);
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto o = proc.getOrder(); int n = 0; for (int m : o) if (proc.isPresent(m)) ++n;
        const float w = (getWidth() - 70.f) / std::max(1, n); int i = 0;
        for (int m : o)
        {
            if (!proc.isPresent(m)) continue;
            if (juce::Rectangle<float>(28.f + i * w, 24.f, w - 4.f, 30.f).contains(e.position))
            { proc.setParamPlain(tc::onID(m), proc.getParamPlain(tc::onID(m)) > 0.5f ? 0.f : 1.f); proc.commit(); repaint(); return; }
            ++i;
        }
    }
private:
    TreacleProcessor& proc;
};

// ===================================================================== HOME : Dino + globaux
class HomePanel : public juce::Component
{
public:
    explicit HomePanel(TreacleProcessor& p)
        : proc(p), strip(p), inM(p.engine.inPk[0], p.engine.inPk[1]), outM(p.engine.outPk[0], p.engine.outPk[1]),
          kin(p, "g_in", "Input"), kout(p, "g_out", "Output"), kmix(p, "g_mix", "Dry/Wet"),
          gComp(p, tc::COMP, "Comp GR"), gLim(p, tc::LIMIT, "Limit GR"), gDe(p, tc::DEESS, "De-ess GR")
    {
        for (auto* c : std::initializer_list<juce::Component*>{ &prompt, &generate, &apply, &discard, &confirm, &enabled, &log, &history, &strip, &inM, &outM, &kin, &kout, &kmix, &gComp, &gLim, &gDe })
            addAndMakeVisible(c);
        prompt.setMultiLine(true, true); prompt.setReturnKeyStartsNewLine(false); prompt.setFont(ui::F(14.f));
        prompt.setTextToShowWhenEmpty("Describe the sound you want... e.g. \"bright, wide and airy, pop style with a bit of reverb\"", ui::dim);
        prompt.onReturnKey = [this] { run(); };
        generate.setButtonText("Build chain"); generate.onClick = [this] { run(); };
        apply.setButtonText("Apply"); apply.onClick = [this] { applyPending(); };
        discard.setButtonText("Discard"); discard.onClick = [this] { pending.clear(); showButtons(false); log.setText("Proposal discarded.", false); };
        confirm.setButtonText("Preview before applying"); confirm.setToggleState(true, juce::dontSendNotification); confirm.setClickingTogglesState(true);
        enabled.setButtonText("Dino ON"); enabled.setToggleState(true, juce::dontSendNotification); enabled.setClickingTogglesState(true);
        enabled.onClick = [this] { proc.dinoEnabled = enabled.getToggleState(); updateEnabled(); };
        log.setMultiLine(true); log.setReadOnly(true); log.setFont(ui::F(12.5f)); log.setText("Dino turns a text description into a valid chain setting. Everything stays local: no audio is sent anywhere.", false);
        history.setTextWhenNothingSelected("Prompt history"); history.onChange = [this] { if (history.getSelectedId() > 0) prompt.setText(history.getText()); };
        for (auto& s : tc::dinoSuggestions())
        {
            auto* b = chips.add(new juce::TextButton(s)); b->onClick = [this, s] { prompt.setText(s); run(); }; addAndMakeVisible(b);
        }
        showButtons(false);
    }
    void paint(juce::Graphics& g) override
    {
        using namespace ui;
        g.setColour(panel); g.fillRoundedRectangle(dinoArea.toFloat(), 14.f); g.fillRoundedRectangle(globalArea.toFloat(), 14.f);
        g.setColour(line); g.drawRoundedRectangle(dinoArea.toFloat(), 14.f, 1.f); g.drawRoundedRectangle(globalArea.toFloat(), 14.f, 1.f);
        g.setColour(ink); g.setFont(F(17.f, true)); g.drawText("DINO  -  chain assistant", dinoArea.getX() + 16, dinoArea.getY() + 8, 300, 28, juce::Justification::centredLeft);
        g.drawText("GLOBAL", globalArea.getX() + 16, globalArea.getY() + 8, 200, 28, juce::Justification::centredLeft);
        g.setColour(dim); g.setFont(F(10.f)); g.drawText("IN", inM.getX() - 6, inM.getBottom(), 30, 12, juce::Justification::centred); g.drawText("OUT", outM.getX() - 6, outM.getBottom(), 34, 12, juce::Justification::centred);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced(14);
        strip.setBounds(r.removeFromBottom(60)); r.removeFromBottom(10);
        globalArea = r.removeFromRight(330); r.removeFromRight(12); dinoArea = r;
        auto d = dinoArea.reduced(16, 40);
        auto top = d.removeFromTop(78); prompt.setBounds(top.removeFromLeft(top.getWidth() - 140)); top.removeFromLeft(8);
        generate.setBounds(top.removeFromTop(36)); history.setBounds(top.removeFromBottom(30));
        d.removeFromTop(8);
        auto row = d.removeFromTop(30); int cw = row.getWidth() / std::max(1, chips.size());
        (void) cw;
        int x = row.getX();
        for (auto* c : chips) { const int w = std::min(210, ui::F(12.f).getStringWidth(c->getButtonText()) + 26); if (x + w > row.getRight()) break; c->setBounds(x, row.getY(), w, 28); x += w + 6; }
        d.removeFromTop(6);
        auto row2 = d.removeFromTop(30);
        confirm.setBounds(row2.removeFromLeft(190)); row2.removeFromLeft(8); enabled.setBounds(row2.removeFromLeft(90));
        discard.setBounds(row2.removeFromRight(90)); row2.removeFromRight(6); apply.setBounds(row2.removeFromRight(90));
        d.removeFromTop(8); log.setBounds(d);
        auto gl = globalArea.reduced(12, 40);
        auto meters = gl.removeFromRight(60); inM.setBounds(meters.removeFromLeft(24).withTrimmedBottom(12)); meters.removeFromLeft(10); outM.setBounds(meters.removeFromLeft(24).withTrimmedBottom(12));
        auto knobs = gl.removeFromTop(112); const int kw = knobs.getWidth() / 3;
        kin.setBounds(knobs.removeFromLeft(kw)); kout.setBounds(knobs.removeFromLeft(kw)); kmix.setBounds(knobs);
        gl.removeFromTop(10); gComp.setBounds(gl.removeFromTop(24)); gDe.setBounds(gl.removeFromTop(24)); gLim.setBounds(gl.removeFromTop(24));
    }
    void refresh() { strip.repaint(); }
private:
    void updateEnabled() { for (auto* c : std::initializer_list<juce::Component*>{ &prompt, &generate, &history }) c->setEnabled(proc.dinoEnabled); for (auto* c : chips) c->setEnabled(proc.dinoEnabled); }
    void showButtons(bool v) { apply.setVisible(v); discard.setVisible(v); }
    void run()
    {
        if (!proc.dinoEnabled) return;
        const auto txt = prompt.getText();
        auto res = tc::dinoBuild(txt, proc.apvts, proc.getLockMask());
        juce::String out = res.message + "\n\n";
        for (auto& n : res.notes) out << "- " << n << "\n";
        if (!res.ok) { log.setText(out, false); pending.clear(); showButtons(false); return; }
        out << "\nChanges:\n";
        int shown = 0;
        for (auto& c : res.changes)
        {
            auto* p = proc.apvts.getParameter(c.id);
            if (++shown > 60) { out << "...\n"; break; }
            out << "  " << p->getName(40) << " : " << p->getText(p->convertTo0to1(c.oldV), 0) << " -> " << p->getText(p->convertTo0to1(c.newV), 0) << "\n";
        }
        if (history.indexOfItemId(1) < 0 || history.getNumItems() < 15) history.addItem(txt, history.getNumItems() + 1);
        pending = res.changes;
        if (confirm.getToggleState()) { out << "\nPress Apply to confirm (Undo available after)."; log.setText(out, false); showButtons(true); }
        else { log.setText(out, false); applyPending(); }
    }
    void applyPending()
    {
        if (pending.empty()) return;
        proc.commit(); proc.copyToOtherSlot();           // A/B : l'autre emplacement garde la chaîne précédente
        proc.applyChanges(pending);
        pending.clear(); showButtons(false);
        log.moveCaretToEnd(); log.insertTextAtCaret("\n\nApplied. Use Undo, or A/B to compare with the previous chain.");
    }
    TreacleProcessor& proc; ChainStrip strip; LevelMeter inM, outM; Knob kin, kout, kmix; GRBar gComp, gLim, gDe;
    juce::TextEditor prompt, log; juce::TextButton generate, apply, discard; juce::ToggleButton confirm, enabled; juce::ComboBox history;
    juce::OwnedArray<juce::TextButton> chips; juce::Rectangle<int> dinoArea, globalArea; std::vector<tc::DinoChange> pending;
};

// ===================================================================== PRESETS
class PresetsPanel : public juce::Component, private juce::ListBoxModel
{
public:
    std::function<void()> onSaveRequest, onLoaded;
    explicit PresetsPanel(TreacleProcessor& p) : proc(p), catModel(*this, true), presetModel(*this, false)
    {
        cats.setModel(&catModel); presets.setModel(&presetModel);
        cats.setRowHeight(30); presets.setRowHeight(34);
        for (auto* c : std::initializer_list<juce::Component*>{ &cats, &presets, &loadB, &saveB, &delB, &desc }) addAndMakeVisible(c);
        loadB.setButtonText("Load"); loadB.onClick = [this] { loadSelected(); };
        saveB.setButtonText("Save current..."); saveB.onClick = [this] { if (onSaveRequest) onSaveRequest(); };
        delB.setButtonText("Delete"); delB.onClick = [this] { deleteSelected(); };
        desc.setMultiLine(true); desc.setReadOnly(true); desc.setFont(ui::F(13.f));
        scan(); cats.selectRow(0);
    }
    void scan()
    {
        entries.clear(); const auto& f = tc::factoryPresets();
        for (int i = 0; i < (int) f.size(); ++i) entries.push_back({ f[(size_t) i].name, f[(size_t) i].category, f[(size_t) i].description, i, {} });
        for (auto& file : TreacleProcessor::userPresetDir().findChildFiles(juce::File::findFiles, true, "*.tcpreset"))
            entries.push_back({ file.getFileNameWithoutExtension(), file.getParentDirectory().getFileName(), "User preset", -1, file });
        catList.clear(); catList.add("All"); for (auto& c : tc::presetCategories()) catList.add(c);
        for (auto& e : entries) catList.addIfNotAlreadyThere(e.cat);
        applyFilter();
    }
    void paint(juce::Graphics& g) override
    {
        g.setColour(ui::dim); g.setFont(ui::F(11.f));
        g.drawText("CATEGORIES", 14, 8, 200, 16, juce::Justification::centredLeft); g.drawText("PRESETS", 244, 8, 200, 16, juce::Justification::centredLeft);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced(14).withTrimmedTop(18);
        cats.setBounds(r.removeFromLeft(220)); r.removeFromLeft(10);
        auto right = r.removeFromRight(300); r.removeFromRight(10); presets.setBounds(r);
        desc.setBounds(right.removeFromTop(right.getHeight() - 120)); right.removeFromTop(10);
        loadB.setBounds(right.removeFromTop(34)); right.removeFromTop(8); saveB.setBounds(right.removeFromTop(34)); right.removeFromTop(8); delB.setBounds(right.removeFromTop(34));
    }
private:
    struct Entry { juce::String name, cat, desc; int factory; juce::File file; };
    struct Model : juce::ListBoxModel
    {
        Model(PresetsPanel& o, bool c) : owner(o), isCat(c) {}
        int getNumRows() override { return isCat ? owner.catList.size() : (int) owner.shown.size(); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
        {
            using namespace ui;
            if (row < 0 || row >= getNumRows()) return;
            if (sel) { g.setColour(magenta.withAlpha(0.35f)); g.fillRoundedRectangle(2.f, 1.f, (float) w - 4.f, (float) h - 2.f, 6.f); }
            g.setColour(ink); g.setFont(F(14.f));
            if (isCat) g.drawText(owner.catList[row], 12, 0, w - 16, h, juce::Justification::centredLeft);
            else { const auto& e = owner.entries[(size_t) owner.shown[(size_t) row]]; g.drawText(e.name, 12, 0, w / 2, h, juce::Justification::centredLeft);
                   g.setColour(dim); g.setFont(F(12.f)); g.drawText(e.cat + (e.factory < 0 ? "  (user)" : ""), w / 2, 0, w / 2 - 10, h, juce::Justification::centredRight); }
        }
        void selectedRowsChanged(int) override { if (isCat) owner.applyFilter(); else owner.showDesc(); }
        void listBoxItemDoubleClicked(int, const juce::MouseEvent&) override { if (!isCat) owner.loadSelected(); }
        PresetsPanel& owner; bool isCat;
    };
    int getNumRows() override { return 0; }
    void paintListBoxItem(int, juce::Graphics&, int, int, bool) override {}
    void applyFilter()
    {
        const auto cat = cats.getSelectedRow() >= 0 && cats.getSelectedRow() < catList.size() ? catList[cats.getSelectedRow()] : juce::String("All");
        shown.clear(); for (int i = 0; i < (int) entries.size(); ++i) if (cat == "All" || entries[(size_t) i].cat == cat) shown.push_back(i);
        presets.updateContent(); presets.repaint(); desc.setText("", false);
    }
    void showDesc()
    {
        const int r = presets.getSelectedRow(); if (r < 0 || r >= (int) shown.size()) return;
        const auto& e = entries[(size_t) shown[(size_t) r]]; desc.setText(e.name + "\n" + e.cat + "\n\n" + e.desc, false);
    }
    void loadSelected()
    {
        const int r = presets.getSelectedRow(); if (r < 0 || r >= (int) shown.size()) return;
        const auto& e = entries[(size_t) shown[(size_t) r]];
        if (e.factory >= 0) proc.loadFactoryPreset(e.factory); else proc.loadUserPreset(e.file);
        if (onLoaded) onLoaded();
    }
    void deleteSelected()
    {
        const int r = presets.getSelectedRow(); if (r < 0 || r >= (int) shown.size()) return;
        const auto e = entries[(size_t) shown[(size_t) r]]; if (e.factory >= 0) return;
        juce::Component::SafePointer<PresetsPanel> sp(this); const auto f = e.file;
        juce::AlertWindow::showAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::QuestionIcon).withTitle("Delete preset")
            .withMessage("Delete \"" + e.name + "\"?").withButton("Delete").withButton("Cancel"),
            [sp, f](int res) { if (res == 1 && sp != nullptr) { f.deleteFile(); sp->scan(); } });
    }
    TreacleProcessor& proc; Model catModel, presetModel; juce::ListBox cats, presets; juce::TextButton loadB, saveB, delB; juce::TextEditor desc;
    std::vector<Entry> entries; std::vector<int> shown; juce::StringArray catList;
    friend struct Model;
};

// ===================================================================== éditeur
class TreacleEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TreacleEditor(TreacleProcessor&);
    ~TreacleEditor() override { setLookAndFeel(nullptr); }
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    void timerCallback() override;
    void showTab(int t);
    void showSaveDialog();
    TreacleProcessor& proc; TcLook look;
    juce::TextButton tabs[3], undoB, redoB, saveB, abB; juce::ToggleButton bypassB;
    std::unique_ptr<juce::ButtonParameterAttachment> bypassAtt;
    HomePanel home; RackPanel rack; PresetsPanel presets; int tab = 0;
    std::array<int, tc::NUM_MODS> lastOrder {}; int lastPresent = -1, lastLock = -1, lastOn = -1; juce::String lastName;
};
