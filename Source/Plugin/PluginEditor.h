// Dungeon Rogue - main editor window.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"
#include "HeaderBar.h"
#include "TrackComponent.h"
#include "PatternTab.h"
#include "SynthTab.h"
#include "SettingsTab.h"
#include "MixerTab.h"

class CallbackComponent : public juce::Component
{
public:
    std::function<void()> onResize;
    std::function<void (juce::Graphics&)> onPaint;
    void resized() override { if (onResize) onResize(); }
    void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
};

class DungeonRogueEditor : public juce::AudioProcessorEditor,
                           public juce::FileDragAndDropTarget,
                           private juce::ChangeListener,
                           private juce::Timer
{
public:
    explicit DungeonRogueEditor (DungeonRogueProcessor&);
    ~DungeonRogueEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;

    // ---- building blocks
    void wireHeader();
    void buildToolbar();
    void rebuildTracks();
    void refreshAll();
    void layoutLoopPage();
    void layoutTracks();
    void applyTheme (int index);
    void setUiScale (float s);

    // ---- actions
    void edit (const std::function<void (dr::Loop&)>& fn, bool refit = false);
    void editTargets (const std::function<void (dr::Loop&, dr::Track&)>& fn);
    void togglePlay();
    void bigDice();
    void saveLoop();
    void loadLoop();
    void showExportMenu();
    void importMidi (const juce::File& f);
    void toggleMaximize();
    void showHelp();
    void openPluginEditor (int index);
    void processRecording();
    void processLearn();
    void knobChanged (int which, double v);
    void syncLiveInput();
    uint32_t newSeed() { return (uint32_t) juce::Random::getSystemRandom().nextInt (0x7fffffff); }

    DungeonRogueProcessor& proc;
    drui::LookAndFeel lnf;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    EditSettings editSettings;

    CallbackComponent root, loopPage, trackHolder;
    HeaderBar header;
    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };
    juce::Viewport trackViewport;
    juce::OwnedArray<TrackComponent> trackComps;
    std::vector<int> trackHeights;
    drui::IconButton addTrack { drui::icons::Plus, "Add a track" };

    // toolbar
    juce::TextButton toolDraw { "Draw" }, toolPaint { "Paint" }, toolSelect { "Select" }, toolErase { "Erase" };
    juce::ComboBox grid, chordType, assistPreset, strumDir, strumEnds;
    juce::ToggleButton snap { "Snap" }, scaleLock { "Scale Lock" }, inputQ { "Input Q" };
    juce::TextButton chordMode { "Chord" }, assist { "Arp/Motif" };
    drui::IconButton assistDice { drui::icons::Dice, "Random arp / motif assist preset" };
    drui::IconButton record { drui::icons::Record, "Record MIDI input into the active track (R)", true };
    drui::IconButton metronome { drui::icons::Metronome, "Metronome", true };
    drui::Knob speed { "Speed", 0.25, 2.0, 1.0, "x" }, range { "Range", 0.25, 2.0, 1.0, "x" }, density { "Density", 0.0, 1.0, 0.5 }, strum { "Strum", 0.0, 1.0, 0.0 };
    juce::TextButton strumOn { "Strum" };

    // bottom bar
    juce::TextButton selectAll { "Select All" }, quantize { "Quantize" }, humanize { "Humanize" }, variation { "Variation A'" }, saveToLib { "Save to Library" };
    drui::IconButton octDown { drui::icons::Down, "Octave down (selected tracks / all with Select All)" };
    drui::IconButton octUp { drui::icons::Up, "Octave up (selected tracks / all with Select All)" };
    MidiDragHandle dragAll;
    juce::Label status;

    PatternTab patternTab;
    SynthTab synthTab;
    MixerTab mixerTab;
    SettingsTab settingsTab;

    std::map<int, std::unique_ptr<juce::DocumentWindow>> pluginWindows;
    std::map<int, std::pair<double, int>> pendingRec;
    bool maximized = false;
    juce::Rectangle<int> restoreBounds;
    float uiScale = 1.0f;
    int autosaveCounter = 0;
    bool knobEditOpen = false;
    int lastTrackCount = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DungeonRogueEditor)
};
