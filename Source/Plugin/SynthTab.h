// Dungeon Rogue - Synth tab: edit, save and load Dungeon Synth patches.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"

class SynthTab : public juce::Component
{
public:
    explicit SynthTab (DungeonRogueProcessor& p);
    ~SynthTab() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void setTargetTrack (int index);
    void visibilityChanged() override;

private:
    struct FloatParam { const char* group; const char* name; float dr::SynthPatch::* ptr; float min, max, def, skewMid; };
    struct ChoiceParam { const char* group; const char* name; int dr::SynthPatch::* ptr; juce::StringArray choices; };
    void loadControls();
    void applyPatch (const dr::SynthPatch& p, bool undoable);
    dr::SynthPatch* patch();

    DungeonRogueProcessor& proc;
    int target = 0;
    juce::ComboBox trackSel, patchSel;
    juce::TextEditor nameEdit;
    juce::TextButton init { "Init" }, save { "Save Patch" }, load { "Load Patch" }, applyAll { "Apply to all synth tracks" };
    drui::IconButton dice { drui::icons::Dice, "Random patch (stays in the dungeon synth style)" };
    std::vector<FloatParam> fparams;
    std::vector<ChoiceParam> cparams;
    juce::OwnedArray<drui::Knob> knobs;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::Label> comboLabels;
    juce::StringArray groups;
    std::map<juce::String, juce::Rectangle<int>> groupBounds;
    juce::MidiKeyboardComponent keyboard;
    juce::Array<juce::File> userPatches;
};
