// Dungeon Rogue - Mixer tab: channel strips (EQ, compressor, FX, trim, fader, meters) and the master bus.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "TrackComponent.h"
#include "Theme.h"

class EqCurve : public juce::Component
{
public:
    void setEq (const dr::EqSettings& e, juce::Colour c) { eq = e; colour = c; repaint(); }
    void paint (juce::Graphics&) override;
private:
    dr::EqSettings eq;
    juce::Colour colour;
};

class ChannelStripComponent : public juce::Component
{
public:
    ChannelStripComponent (DungeonRogueProcessor& p, int index);
    void refresh();
    void updateMeter();
    void paint (juce::Graphics&) override;
    void resized() override;
    int getIndex() const { return index; }

private:
    dr::Track* track();
    drui::Knob& addKnob (const juce::String& label, double min, double max, double def, double mid,
                         std::function<float& (dr::Track&)> field, const juce::String& suffix = {});
    DungeonRogueProcessor& proc;
    int index;
    juce::Label name;
    juce::ComboBox eqPreset;
    juce::ToggleButton eqOn { "EQ" }, compOn { "COMP" };
    EqCurve curve;
    juce::OwnedArray<drui::Knob> knobs;
    std::vector<std::function<float& (dr::Track&)>> fields;
    drui::Knob* hpf = nullptr; drui::Knob* mud = nullptr; drui::Knob* harsh = nullptr; drui::Knob* lpf = nullptr;
    drui::Knob* thr = nullptr; drui::Knob* ratio = nullptr; drui::Knob* atk = nullptr; drui::Knob* rel = nullptr;
    std::vector<drui::Knob*> fx;
    drui::Knob* trim = nullptr; drui::Knob* panK = nullptr;
    drui::IconButton fxDice { drui::icons::Dice, "Randomize FX (never above 50%)" };
    juce::Slider fader;
    LevelMeter meter, grMeter;
    juce::Label peakLabel;
    juce::TextButton mute { "M" }, solo { "S" };
    float peakHold = 0.0f;
};

class MasterStripComponent : public juce::Component
{
public:
    explicit MasterStripComponent (DungeonRogueProcessor& p);
    void refresh();
    void updateMeter();
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    DungeonRogueProcessor& proc;
    drui::Knob trim { "Trim", -24, 6, 0, " dB" }, lowMax { "Low Tame", 0, 3, 2, " dB" }, harshMax { "Harsh Tame", 0, 4, 3, " dB" }, limGain { "Lim Gain", 0, 6, 0, " dB" };
    juce::ToggleButton dynEq { "Dynamic EQ" };
    LevelMeter meterL, limGr;
    juce::Label peakLabel, info;
    float peakHold = 0.0f;
};

class MixerTab : public juce::Component, private juce::Timer
{
public:
    explicit MixerTab (DungeonRogueProcessor& p);
    void rebuild();
    void refresh();
    void updateMeters();
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void (const juce::String&)> onStatus;
private:
    void timerCallback() override;
    DungeonRogueProcessor& proc;
    juce::Viewport viewport;
    juce::Component holder;
    juce::OwnedArray<ChannelStripComponent> strips;
    MasterStripComponent master;
    juce::TextButton autoGain { "Auto Gain Stage" }, resetEq { "Reset EQ + Comp to Role Presets" };
    juce::Label hint;
    int measureTicks = 0;
};
