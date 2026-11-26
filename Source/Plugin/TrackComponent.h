// Dungeon Rogue - one instrument track: controls strip + piano roll.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PianoRoll.h"
#include "Theme.h"

/** Drag this to drop a MIDI file into a DAW / Explorer. */
class MidiDragHandle : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit MidiDragHandle (std::function<juce::File()> makeFile, const juce::String& label = {});
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    std::function<juce::File()> makeFile;
    juce::String label;
    bool dragging = false;
};

/** Small vertical level meter fed from a dr::Meter. */
class LevelMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    void setLevels (float peak, float rms);
    void paint (juce::Graphics&) override;
    bool horizontal = false;
private:
    float peakDb = -100, rmsDb = -100, holdDb = -100;
    int holdCounter = 0;
};

class TrackComponent : public juce::Component
{
public:
    TrackComponent (DungeonRogueProcessor& p, EditSettings& s, int index);
    void refresh();
    void updateMeter();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    int getIndex() const { return index; }
    PianoRoll& getRoll() { return roll; }

    std::function<void (int index, float wheelDelta)> onWheelResize;
    std::function<void (int index)> onEditPatch;
    std::function<void (int index)> onOpenPluginEditor;
    std::function<void()> onShowSettings;
    std::function<void()> onChanged;

private:
    dr::Track* track();
    void edit (const std::function<void (dr::Loop&, dr::Track&)>& fn);
    void showInstrumentMenu();
    void showNoteLengthMenu();
    void select (const juce::ModifierKeys& mods);
    void showChordMenu();

    DungeonRogueProcessor& proc;
    EditSettings& settings;
    int index;

    juce::Label name;
    juce::ComboBox role, preset, rhythm;
    juce::TextButton mute { "M" }, solo { "S" };
    drui::IconButton lock { drui::icons::Lock, "Lock track (Big Dice skips it)", true };
    drui::IconButton remove { drui::icons::Close, "Remove track" };
    drui::IconButton presetDice { drui::icons::Dice, "Random preset for this track" };
    drui::IconButton reroll { drui::icons::Dice, "Reroll: new MIDI very similar to the current one (stays in key)" };
    drui::IconButton rhythmDice { drui::icons::Dice, "Random rhythm preset" };
    drui::IconButton noteLen { drui::icons::Note, "Set every note on this track to one length" };
    juce::TextButton instrument;
    drui::IconButton pluginUi { drui::icons::Maximize, "Open the hosted plugin's editor / edit synth patch" };
    juce::Slider volume, pan;
    juce::ToggleButton selectBox;
    drui::IconButton clearBtn { drui::icons::Trash, "Clear: delete all MIDI on this track" };
    drui::IconButton chordBtn { drui::icons::Chord, "Turn every note on this track into chords" };
    drui::IconButton instDice { drui::icons::Dice, "Random instrument (patch for the built-in synth, or a random preset of the loaded VST)" };
    drui::IconButton fxDice { drui::icons::Dice, "Randomize this track's Reverb / Delay / Echo / Unison / Chorus (never above 50%)" };
    juce::OwnedArray<juce::Slider> fxKnobs;
    juce::StringArray fxNames { "REV", "DLY", "ECHO", "UNI", "CHO" };
    LevelMeter meter;
    MidiDragHandle drag;
    PianoRoll roll;
    std::vector<std::string> presetIds, rhythmIds;
};
