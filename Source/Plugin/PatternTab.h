// Dungeon Rogue - Pattern tab: chain saved loops into songs.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HeaderBar.h"
#include "Theme.h"

class BlockStrip : public juce::Component
{
public:
    explicit BlockStrip (DungeonRogueProcessor& p, dr::Pattern& pat) : proc (p), pattern (pat) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int selected = -1;
    std::function<void()> onChanged;
    std::function<void (int)> onBlockMenu;
private:
    std::vector<juce::Rectangle<float>> blockRects() const;
    int indexAt (juce::Point<float> p) const;
    DungeonRogueProcessor& proc;
    dr::Pattern& pattern;
    int dragFrom = -1, dropAt = -1;
};

class PatternTab : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PatternTab (DungeonRogueProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshLibrary();
    void refresh();
    void saveCurrentLoopToLibrary();
    std::function<void (const dr::Loop&)> onOpenLoop;
    std::function<void()> onStatus;
    juce::String status;

private:
    int getNumRows() override { return libraryFiles.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    std::vector<dr::Loop> libraryLoops() const;
    void addBlock (const dr::Loop& l);
    void changed();
    void showBlockMenu (int index);

    DungeonRogueProcessor& proc;
    dr::Pattern pattern;
    juce::Array<juce::File> libraryFiles;
    juce::StringArray libraryInfo;
    juce::ListBox library;
    juce::TextButton saveCurrent { "Save current loop to library" }, refreshBtn { "Refresh" }, addBtn { "Add to pattern" }, openBtn { "Open in Loop editor" };
    BlockStrip strip;
    drui::IconButton play { drui::icons::Play, "Play / stop the pattern" };
    drui::IconButton build { drui::icons::Dice, "Build a pattern from random saved loops (in the current key and scale)" };
    drui::IconButton randomLoops { drui::icons::Dice, "Replace the blocks with random loops (keeps the structure, stays in scale)" };
    juce::ComboBox blockCount;
    juce::TextButton removeBtn { "Remove" }, repMinus { "-" }, repPlus { "+" }, dupBtn { "Duplicate" }, varBtn { "Variation" }, clearBtn { "Clear" };
    juce::TextButton savePat { "Save Pattern" }, loadPat { "Load Pattern" }, expMidi { "Export MIDI" }, expAudio { "Export MP3/WAV" };
    juce::TextEditor nameEdit;
    ChordDisplay chords;
};
