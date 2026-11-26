#include "SettingsTab.h"
#include "ExportUtils.h"

class SettingsTab::ScanThread : public juce::Thread
{
public:
    ScanThread (DungeonRogueProcessor& p, juce::StringArray dirs) : juce::Thread ("DR VST3 scan"), proc (p), folders (std::move (dirs)) {}
    void run() override
    {
#if JUCE_PLUGINHOST_VST3
        juce::VST3PluginFormat format;
        juce::FileSearchPath path;
        for (auto& f : folders) path.add (juce::File (f));
        auto pedal = drui::userDataDir().getChildFile ("scan-in-progress.txt");
        juce::PluginDirectoryScanner dirScanner (proc.knownPlugins, format, path, true, pedal, false);
        juce::String name;
        while (! threadShouldExit())
        {
            current = dirScanner.getNextPluginFileThatWillBeScanned();
            if (! dirScanner.scanNextFile (true, name)) break;
            progress = dirScanner.getProgress();
        }
        failed = dirScanner.getFailedFiles();
#endif
        done = true;
    }
    DungeonRogueProcessor& proc;
    juce::StringArray folders, failed;
    std::atomic<float> progress { 0.0f };
    std::atomic<bool> done { false };
    juce::String current;
};

juce::StringArray SettingsTab::vstFolders()
{
    juce::StringArray f;
    f.addTokens (drui::settings().getValue ("vstFolders", ""), "|", "");
    f.removeEmptyStrings();
    if (f.isEmpty())
    {
#if JUCE_WINDOWS
        f.add ("C:\\Program Files\\Common Files\\VST3");
#elif JUCE_MAC
        f.add ("/Library/Audio/Plug-Ins/VST3");
        f.add ("~/Library/Audio/Plug-Ins/VST3");
#else
        f.add ("~/.vst3");
        f.add ("/usr/lib/vst3");
#endif
    }
    return f;
}

SettingsTab::SettingsTab (DungeonRogueProcessor& p) : proc (p)
{
    folders = vstFolders();
    folderList.setModel (this);
    folderList.setRowHeight (26);
    for (auto* c : std::initializer_list<juce::Component*> { &folderList, &addFolder, &removeFolder, &scan, &clearBlacklist, &clearList, &scanStatus,
                                                             &saveState, &loadState, &themeSel, &uiScale, &recover, &openFolder, &shortcuts })
        addAndMakeVisible (c);

    addFolder.onClick = [this]
    {
        static std::unique_ptr<juce::FileChooser> fc;
        fc = std::make_unique<juce::FileChooser> ("Add VST3 folder", juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory));
        fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c)
        {
            auto d = c.getResult();
            if (d.isDirectory()) { folders.addIfNotAlreadyThere (d.getFullPathName()); saveFolders(); }
        });
    };
    removeFolder.onClick = [this]
    {
        const int r = folderList.getSelectedRow();
        if (r >= 0) { folders.remove (r); saveFolders(); }
    };
    scan.onClick = [this] { startScan(); };
    clearBlacklist.onClick = [this] { proc.knownPlugins.clearBlacklistedFiles(); proc.saveKnownPlugins(); refresh(); };
    clearList.onClick = [this] { proc.knownPlugins.clear(); proc.saveKnownPlugins(); refresh(); };
    saveState.setTooltip ("Saves every track's loaded VST and its current preset/state (plus synth patches)");
    saveState.onClick = [this]
    {
        auto json = proc.saveInstrumentState();
        drexport::chooseFile ("Save instrument state", drui::userDir ("States").getChildFile ("Instruments.drstate"), "*.drstate", true, [json] (juce::File f)
        {
            f.withFileExtension ("drstate").replaceWithText (json);
        });
    };
    loadState.onClick = [this]
    {
        drexport::chooseFile ("Load instrument state", drui::userDir ("States"), "*.drstate", false, [this] (juce::File f)
        {
            juce::String err;
            if (! proc.loadInstrumentState (f.loadFileAsString(), err))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Load failed", err);
        });
    };
    for (int i = 0; i < (int) drui::themes().size(); ++i) themeSel.addItem (drui::themes()[(size_t) i].name, i + 1);
    themeSel.onChange = [this] { if (onThemeChanged) onThemeChanged (themeSel.getSelectedId() - 1); };
    for (int s : { 75, 90, 100, 110, 125, 150, 175, 200 }) uiScale.addItem (juce::String (s) + "%", s);
    uiScale.onChange = [this] { if (onScaleChanged) onScaleChanged (uiScale.getSelectedId() / 100.0f); };
    recover.onClick = [this]
    {
        auto f = drui::userDir ("Autosave").getChildFile ("autosave.drloop");
        dr::Loop l;
        if (f.existsAsFile() && dr::loopFromJson (f.loadFileAsString().toStdString(), l)) { if (onRecover) onRecover (l); }
        else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Autosave", "No autosave found yet.");
    };
    openFolder.onClick = [] { drui::userDataDir().startAsProcess(); };

    for (int a = 0; a < DungeonRogueProcessor::NumLearnActions; ++a)
    {
        auto* l = learnLabels.add (new juce::Label());
        auto* b = learnButtons.add (new juce::TextButton ("Learn"));
        auto* c = learnClear.add (new juce::TextButton ("Clear"));
        b->onClick = [this, a] { proc.learnTarget = a; refresh(); };
        c->onClick = [this, a] { proc.learnCC[(size_t) a] = -1; drui::settings().setValue ("learnCC" + juce::String (a), -1); refresh(); };
        b->setTooltip ("Click, then move a knob/button on your MIDI controller");
        addAndMakeVisible (l); addAndMakeVisible (b); addAndMakeVisible (c);
    }

    shortcuts.setMultiLine (true);
    shortcuts.setReadOnly (true);
    shortcuts.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain)));
    shortcuts.setText (
        "KEYBOARD SHORTCUTS\n"
        "Space            Play / Stop\n"
        "D                Big Dice (roll everything)\n"
        "Ctrl+Z / Ctrl+Y  Undo / Redo\n"
        "Ctrl+S / Ctrl+O  Save / Open loop\n"
        "Ctrl+E           Export audio\n"
        "R                Record MIDI\n"
        "1 2 3 4          Draw / Paint / Select / Erase tool\n"
        "C                Chord mode on/off\n"
        "Ctrl+A           Select all tracks\n"
        "Ctrl+Up/Down     Octave up/down (selected tracks)\n"
        "Delete           Delete selected notes\n"
        "Up/Down          Move selected notes by a scale step (Shift = octave)\n"
        "F1               Show this help\n\n"
        "MOUSE\n"
        "Wheel on grid       Make the track larger / smaller\n"
        "Ctrl+Wheel          Zoom time\n"
        "Shift+Wheel         Scroll pitch\n"
        "Alt+Wheel           Scroll time\n"
        "Right-click / Alt   Erase note\n"
        "Double-click knob   Reset");
    refresh();
}

SettingsTab::~SettingsTab()
{
    if (scanner) scanner->stopThread (4000);
}

void SettingsTab::saveFolders()
{
    drui::settings().setValue ("vstFolders", folders.joinIntoString ("|"));
    drui::settings().saveIfNeeded();
    folderList.updateContent();
    folderList.repaint();
}

void SettingsTab::startScan()
{
    if (scanner && ! scanner->done) return;
    scanner = std::make_unique<ScanThread> (proc, folders);
    scanner->startThread();
    scan.setEnabled (false);
    startTimerHz (10);
}

void SettingsTab::timerCallback()
{
    if (scanner == nullptr) { stopTimer(); return; }
    if (scanner->done)
    {
        stopTimer();
        scanner->stopThread (1000);
        proc.saveKnownPlugins();
        juce::String msg = "Scan complete: " + juce::String (proc.knownPlugins.getNumTypes()) + " plugins found.";
        if (! scanner->failed.isEmpty()) msg << "  " << scanner->failed.size() << " failed.";
        scanStatus.setText (msg, juce::dontSendNotification);
        scan.setEnabled (true);
        refresh();
        return;
    }
    scanStatus.setText ("Scanning " + juce::String ((int) (scanner->progress * 100)) + "%   " + juce::File (scanner->current).getFileName(), juce::dontSendNotification);
}

void SettingsTab::refresh()
{
    themeSel.setSelectedId (drui::themeIndex() + 1, juce::dontSendNotification);
    uiScale.setSelectedId ((int) std::round (drui::settings().getDoubleValue ("uiScale", 1.0) * 100), juce::dontSendNotification);
    if (scanner == nullptr || scanner->done)
        scanStatus.setText (juce::String (proc.knownPlugins.getNumTypes()) + " plugins known, " + juce::String (proc.knownPlugins.getBlacklistedFiles().size()) + " blacklisted.",
                            juce::dontSendNotification);
    for (int a = 0; a < learnLabels.size(); ++a)
    {
        const int cc = proc.learnCC[(size_t) a];
        juce::String t = juce::String (DungeonRogueProcessor::learnActionName (a)) + ":  ";
        t << (proc.learnTarget == a ? "move a controller..." : cc >= 0 ? "CC " + juce::String (cc) : "not assigned");
        learnLabels[a]->setText (t, juce::dontSendNotification);
        if (cc >= 0) drui::settings().setValue ("learnCC" + juce::String (a), cc);
    }
    folderList.updateContent();
    repaint();
}

void SettingsTab::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel)
{
    auto& th = drui::theme();
    if (sel) { g.setColour (th.accent.withAlpha (0.3f)); g.fillRect (0, 0, w, h); }
    g.setColour (th.text);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText (folders[row], 8, 0, w - 10, h, juce::Justification::centredLeft, true);
}

void SettingsTab::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    g.setColour (th.panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 10.0f);
    g.setColour (th.accent);
    g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
    auto cols = getLocalBounds().reduced (16);
    const int cw = cols.getWidth() / 3;
    g.drawText ("VST3 PLUGINS", cols.getX(), cols.getY(), cw, 22, juce::Justification::centredLeft);
    g.drawText ("INSTRUMENTS & INTERFACE", cols.getX() + cw + 10, cols.getY(), cw, 22, juce::Justification::centredLeft);
    if (! learnLabels.isEmpty()) g.drawText ("MIDI LEARN", learnLabels[0]->getX(), learnLabels[0]->getY() - 30, cw, 22, juce::Justification::centredLeft);
    g.drawText ("HELP", cols.getX() + 2 * cw + 20, cols.getY(), cw, 22, juce::Justification::centredLeft);
    g.setColour (th.textDim);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawFittedText ("Dungeon Rogue searches these folders for VST3 instruments. Load them into any track from the track's instrument button. "
                      "Plugins that crash while scanning are blacklisted automatically.",
                      cols.getX(), cols.getY() + 24, cw - 10, 46, juce::Justification::topLeft, 3);
}

void SettingsTab::resized()
{
    auto r = getLocalBounds().reduced (16);
    const int cw = r.getWidth() / 3;
    auto c1 = r.removeFromLeft (cw).withTrimmedTop (76);
    r.removeFromLeft (10);
    auto c2 = r.removeFromLeft (cw).withTrimmedTop (30);
    r.removeFromLeft (10);
    auto c3 = r.withTrimmedTop (30);

    auto b = c1.removeFromBottom (30);
    clearList.setBounds (b.removeFromRight (cw / 2 - 6));
    clearBlacklist.setBounds (b.removeFromLeft (cw / 2 - 6));
    c1.removeFromBottom (6);
    scanStatus.setBounds (c1.removeFromBottom (24));
    scan.setBounds (c1.removeFromBottom (34));
    c1.removeFromBottom (6);
    b = c1.removeFromBottom (30);
    addFolder.setBounds (b.removeFromLeft (cw / 2 - 6));
    removeFolder.setBounds (b.removeFromRight (cw / 2 - 6));
    c1.removeFromBottom (6);
    folderList.setBounds (c1);

    saveState.setBounds (c2.removeFromTop (32)); c2.removeFromTop (6);
    loadState.setBounds (c2.removeFromTop (32)); c2.removeFromTop (16);
    auto row = c2.removeFromTop (28);
    themeSel.setBounds (row.removeFromLeft (row.getWidth() / 2 - 4));
    uiScale.setBounds (row.removeFromRight (row.getWidth() - 8));
    c2.removeFromTop (10);
    recover.setBounds (c2.removeFromTop (30)); c2.removeFromTop (6);
    openFolder.setBounds (c2.removeFromTop (30));
    c2.removeFromTop (60);
    for (int a = 0; a < learnLabels.size(); ++a)
    {
        auto lr = c2.removeFromTop (28);
        learnClear[a]->setBounds (lr.removeFromRight (56));
        lr.removeFromRight (4);
        learnButtons[a]->setBounds (lr.removeFromRight (64));
        learnLabels[a]->setBounds (lr);
        c2.removeFromTop (3);
    }
    shortcuts.setBounds (c3);
}
