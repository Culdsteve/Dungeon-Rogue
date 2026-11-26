// Dungeon Rogue - Settings tab: VST3 folders & scanning, instrument states, MIDI learn, UI.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Theme.h"

class SettingsTab : public juce::Component, private juce::ListBoxModel, private juce::Timer
{
public:
    explicit SettingsTab (DungeonRogueProcessor& p);
    ~SettingsTab() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

    std::function<void (int)> onThemeChanged;
    std::function<void (float)> onScaleChanged;
    std::function<void (const dr::Loop&)> onRecover;
    static juce::StringArray vstFolders();

private:
    int getNumRows() override { return folders.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void timerCallback() override;
    void startScan();
    void saveFolders();

    class ScanThread;
    DungeonRogueProcessor& proc;
    juce::StringArray folders;
    juce::ListBox folderList;
    juce::TextButton addFolder { "Add Folder..." }, removeFolder { "Remove" }, scan { "Scan for VST3 Plugins" }, clearBlacklist { "Clear Blacklist" }, clearList { "Clear Plugin List" };
    juce::Label scanStatus;
    juce::TextButton saveState { "Save Instrument State..." }, loadState { "Load Instrument State..." };
    juce::ComboBox themeSel, uiScale;
    juce::TextButton recover { "Recover Autosave" }, openFolder { "Open Dungeon Rogue Folder" };
    juce::OwnedArray<juce::TextButton> learnButtons, learnClear;
    juce::OwnedArray<juce::Label> learnLabels;
    juce::TextEditor shortcuts;
    std::unique_ptr<ScanThread> scanner;
};
