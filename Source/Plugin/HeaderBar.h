// Dungeon Rogue - global header: transport, dice, key/scale/BPM/time signature and chord progression.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"
#include "TrackComponent.h"

class ChordDisplay : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ChordDisplay (DungeonRogueProcessor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (const std::vector<dr::ChordSym>&, const std::string&)> onProgressionChosen;
    std::function<void (int index, const dr::ChordSym&)> onChordEdited;
    // optional override for pattern mode
    std::function<std::vector<std::pair<juce::String, juce::String>>()> customChords;
private:
    DungeonRogueProcessor& proc;
};

class TimeDisplay : public juce::Component
{
public:
    explicit TimeDisplay (DungeonRogueProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    DungeonRogueProcessor& proc;
};

class HeaderBar : public juce::Component
{
public:
    explicit HeaderBar (DungeonRogueProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

    DungeonRogueProcessor& proc;
    drui::IconButton play { drui::icons::Play, "Play / Stop (Space)" };
    TimeDisplay time;
    drui::IconButton bigDice { drui::icons::Dice, "BIG DICE: roll key, scale, tempo, time signature, chords and every unlocked track (D)" };
    drui::IconButton undo { drui::icons::Undo, "Undo (Ctrl+Z)" }, redo { drui::icons::Redo, "Redo (Ctrl+Y)" };
    juce::ComboBox mood;
    drui::IconButton moodDice { drui::icons::Dice, "Random mood" };
    juce::Slider complexity;
    juce::Label seedLabel;
    drui::IconButton seedLock { drui::icons::Lock, "Lock the random seed (Big Dice repeats the same result)", true };
    drui::IconButton newLoop { drui::icons::Plus, "New loop from the current mood" };
    drui::IconButton load { drui::icons::Open, "Load loop (Ctrl+O)" }, save { drui::icons::Save, "Save loop (Ctrl+S)" };
    drui::IconButton exportBtn { drui::icons::Export, "Export MIDI / WAV / MP3" };
    drui::IconButton themeBtn { drui::icons::Palette, "Colour theme" };
    drui::IconButton sync { drui::icons::Sync, "Host sync: follow the DAW tempo and transport", true };
    drui::IconButton panic { drui::icons::Panic, "MIDI panic: all notes off" };
    drui::IconButton maximize { drui::icons::Maximize, "Maximize window" };
    drui::IconButton help { drui::icons::Help, "Keyboard shortcuts (F1)" };

    juce::ComboBox key, scale, timeSig, length, loopType;
    std::unique_ptr<MidiDragHandle> dragAll;
    drui::IconButton keyDice { drui::icons::Dice, "Random key" }, scaleDice { drui::icons::Dice, "Random scale/mode" };
    drui::IconButton bpmDice { drui::icons::Dice, "Random tempo" }, tsDice { drui::icons::Dice, "Random time signature" };
    juce::Slider bpm;
    ChordDisplay chords;
    drui::IconButton chordDice { drui::icons::Dice, "Random chord progression (rewrites the MIDI to match)" };
};
