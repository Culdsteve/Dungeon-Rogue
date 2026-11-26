#include "PluginEditor.h"
#include "ExportUtils.h"
#include "MidiFile.h"

using namespace dr;

namespace
{
class PluginWindow : public juce::DocumentWindow
{
public:
    PluginWindow (juce::AudioProcessorEditor* ed, const juce::String& title, std::function<void()> onClose)
        : DocumentWindow (title, drui::theme().panel, DocumentWindow::closeButton), closeFn (std::move (onClose))
    {
        setUsingNativeTitleBar (true);
        setContentOwned (ed, true);
        setResizable (ed->isResizable(), false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
        setAlwaysOnTop (true);
    }
    void closeButtonPressed() override { juce::MessageManager::callAsync (closeFn); }
private:
    std::function<void()> closeFn;
};

const std::vector<std::pair<const char*, double>>& grids()
{
    static const std::vector<std::pair<const char*, double>> g = {
        { "1/1", 4.0 }, { "1/2", 2.0 }, { "1/4", 1.0 }, { "1/8", 0.5 }, { "1/16", 0.25 }, { "1/32", 0.125 },
        { "1/4 T", 2.0 / 3.0 }, { "1/8 T", 1.0 / 3.0 }, { "1/16 T", 1.0 / 6.0 }, { "1/4 .", 1.5 }, { "1/8 .", 0.75 },
    };
    return g;
}
} // namespace

DungeonRogueEditor::DungeonRogueEditor (DungeonRogueProcessor& p)
    : AudioProcessorEditor (&p), proc (p), header (p),
      dragAll ([this]
      {
          auto f = drui::userDir ("Temp").getChildFile (juce::File::createLegalFileName (juce::String (proc.getLoop().name)) + ".mid");
          writeMidiFile (f.getFullPathName().toStdString(), proc.getLoop());
          return f;
      }, "Drag All"),
      patternTab (p), synthTab (p), mixerTab (p), settingsTab (p)
{
    drui::setTheme (drui::settings().getIntValue ("theme", 0));
    lnf.applyTheme();
    setLookAndFeel (&lnf);
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf);
    tooltips = std::make_unique<juce::TooltipWindow> (this, 500);
    editSettings.assistPreset = gen::assistPresetNames().front();

    addAndMakeVisible (root);
    root.onResize = [this]
    {
        auto r = root.getLocalBounds();
        header.setBounds (r.removeFromTop (124));
        tabs.setBounds (r.reduced (4, 0).withTrimmedBottom (4));
    };
    root.addAndMakeVisible (header);
    root.addAndMakeVisible (tabs);
    tabs.setTabBarDepth (34);
    tabs.setOutline (0);
    tabs.addTab ("Loop", drui::theme().bg, &loopPage, false);
    tabs.addTab ("Pattern", drui::theme().bg, &patternTab, false);
    tabs.addTab ("Synth", drui::theme().bg, &synthTab, false);
    tabs.addTab ("Mixer", drui::theme().bg, &mixerTab, false);
    tabs.addTab ("Settings", drui::theme().bg, &settingsTab, false);
    mixerTab.onStatus = [this] (const juce::String& m) { status.setText (m, juce::dontSendNotification); tabs.setCurrentTabIndex (3); };

    loopPage.onResize = [this] { layoutLoopPage(); };
    loopPage.onPaint = [this] (juce::Graphics& g)
    {
        auto& th = drui::theme();
        g.setColour (th.panel);
        g.fillRoundedRectangle (loopPage.getLocalBounds().removeFromTop (72).toFloat().reduced (4.0f, 2.0f), 10.0f);
        g.fillRoundedRectangle (loopPage.getLocalBounds().removeFromBottom (48).toFloat().reduced (4.0f, 2.0f), 10.0f);
    };
    trackViewport.setViewedComponent (&trackHolder, false);
    trackViewport.setScrollBarsShown (true, false);
    trackViewport.setScrollBarThickness (10);
    loopPage.addAndMakeVisible (trackViewport);
    trackHolder.onResize = [this] { layoutTracks(); };
    trackHolder.addAndMakeVisible (addTrack);
    addTrack.setLabel ("Add Track");
    addTrack.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader ("Add a track");
        for (auto r : allRoles()) m.addItem ((int) r + 1, roleName (r));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&addTrack), [this] (int r)
        {
            if (r > 0) proc.addTrack ((Role) (r - 1));
        });
    };

    wireHeader();
    buildToolbar();

    patternTab.onOpenLoop = [this] (const Loop& l) { proc.setLoop (l); tabs.setCurrentTabIndex (0); };
    patternTab.onStatus = [this] { status.setText (patternTab.status, juce::dontSendNotification); };
    settingsTab.onThemeChanged = [this] (int i) { applyTheme (i); };
    settingsTab.onScaleChanged = [this] (float s) { setUiScale (s); };
    settingsTab.onRecover = [this] (const Loop& l) { proc.setLoop (l); tabs.setCurrentTabIndex (0); };
    proc.onStateRestored = [this] { rebuildTracks(); refreshAll(); };

    proc.addChangeListener (this);
    syncLiveInput();
    rebuildTracks();
    refreshAll();

    setResizable (true, true);
    setResizeLimits (1000, 680, 3840, 2400);
    uiScale = (float) drui::settings().getDoubleValue ("uiScale", 1.0);
    setSize ((int) (1440 * uiScale), (int) (900 * uiScale));
    setWantsKeyboardFocus (true);
    startTimerHz (30);
}

DungeonRogueEditor::~DungeonRogueEditor()
{
    proc.removeChangeListener (this);
    proc.onStateRestored = nullptr;
    pluginWindows.clear();
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

//==============================================================================
void DungeonRogueEditor::paint (juce::Graphics& g)
{
    g.fillAll (drui::theme().bg);
}

void DungeonRogueEditor::resized()
{
    root.setTransform (juce::AffineTransform::scale (uiScale));
    root.setBounds (0, 0, (int) std::ceil (getWidth() / uiScale), (int) std::ceil (getHeight() / uiScale));
}

void DungeonRogueEditor::setUiScale (float s)
{
    uiScale = juce::jlimit (0.75f, 2.0f, s);
    drui::settings().setValue ("uiScale", (double) uiScale);
    setResizeLimits ((int) (1000 * uiScale * 0.75f), (int) (680 * uiScale * 0.75f), 3840, 2400);
    setSize ((int) (1440 * uiScale), (int) (900 * uiScale));
    resized();
}

void DungeonRogueEditor::applyTheme (int index)
{
    drui::setTheme (index);
    drui::settings().setValue ("theme", index);
    lnf.applyTheme();
    for (int i = 0; i < tabs.getNumTabs(); ++i) tabs.setTabBackgroundColour (i, drui::theme().bg);
    sendLookAndFeelChange();
    refreshAll();
    repaint();
}

//==============================================================================
void DungeonRogueEditor::edit (const std::function<void (Loop&)>& fn, bool refit)
{
    proc.beginEdit();
    fn (proc.getLoop());
    proc.endEdit();
    if (refit) for (auto* t : trackComps) t->getRoll().fitToNotes();
}

void DungeonRogueEditor::editTargets (const std::function<void (Loop&, Track&)>& fn)
{
    proc.beginEdit();
    auto& l = proc.getLoop();
    for (int i : proc.targetTracks()) fn (l, l.tracks[(size_t) i]);
    proc.endEdit();
}

void DungeonRogueEditor::togglePlay()
{
    if (proc.isPatternMode()) { proc.stopPattern(); return; }
    proc.setPlaying (! proc.isPlaying());
    header.refresh();
}

void DungeonRogueEditor::bigDice()
{
    edit ([this] (Loop& l) { gen::bigDice (l, newSeed()); }, true);
    status.setText ("Rolled: " + juce::String (pcName (proc.getLoop().key)) + " " + scales()[(size_t) proc.getLoop().scale].name + ", "
                    + juce::String (proc.getLoop().progressionName), juce::dontSendNotification);
}

void DungeonRogueEditor::wireHeader()
{
    header.play.onClick = [this] { togglePlay(); };
    header.bigDice.onClick = [this] { bigDice(); };
    header.undo.onClick = [this] { proc.undo(); };
    header.redo.onClick = [this] { proc.redo(); };
    header.mood.onChange = [this]
    {
        const auto m = header.mood.getText().toStdString();
        if (m != proc.getLoop().mood) edit ([m] (Loop& l) { l.mood = m; });
    };
    header.moodDice.onClick = [this]
    {
        edit ([this] (Loop& l)
        {
            Rng rng (newSeed());
            gen::randomMood (l, rng);
            for (auto& t : l.tracks) if (! t.locked && t.pluginDesc.empty()) if (auto* sp = findFactoryPatch (defaultPatchFor (t.role, l.mood))) t.patch = *sp;
            gen::bigDice (l, rng.next());
        }, true);
    };
    header.complexity.onDragEnd = [this]
    {
        const float c = (float) header.complexity.getValue();
        edit ([c] (Loop& l) { l.complexity = c; });
    };
    header.seedLock.onClick = [this] { const bool b = header.seedLock.getToggleState(); edit ([b] (Loop& l) { l.seedLocked = b; }); };
    header.newLoop.onClick = [this]
    {
        auto l = gen::newLoop (proc.getLoop().mood, newSeed(), proc.getLoop().complexity);
        proc.setLoop (l);
        rebuildTracks();
    };
    header.load.onClick = [this] { loadLoop(); };
    header.save.onClick = [this] { saveLoop(); };
    header.exportBtn.onClick = [this] { showExportMenu(); };
    header.themeBtn.onClick = [this] { applyTheme ((drui::themeIndex() + 1) % (int) drui::themes().size()); };
    header.sync.onClick = [this] { proc.hostSync = header.sync.getToggleState(); };
    header.panic.onClick = [this] { proc.panic(); };
    header.maximize.onClick = [this] { toggleMaximize(); };
    header.help.onClick = [this] { showHelp(); };

    header.key.onChange = [this] { const int k = header.key.getSelectedId() - 1; if (k >= 0 && k != proc.getLoop().key) edit ([k] (Loop& l) { gen::changeKeyScale (l, k, l.scale); }, true); };
    header.scale.onChange = [this] { const int s = header.scale.getSelectedId() - 1; if (s >= 0 && s != proc.getLoop().scale) edit ([s] (Loop& l) { gen::changeKeyScale (l, l.key, s); }, true); };
    header.timeSig.onChange = [this]
    {
        int n = 4, d = 4;
        auto t = header.timeSig.getText();
        n = t.upToFirstOccurrenceOf ("/", false, false).getIntValue();
        d = t.fromFirstOccurrenceOf ("/", false, false).getIntValue();
        if (n > 0 && d > 0 && (n != proc.getLoop().tsNum || d != proc.getLoop().tsDen)) edit ([n, d] (Loop& l) { gen::changeTimeSig (l, n, d); });
    };
    header.bpm.onValueChange = [this]
    {
        const double b = header.bpm.getValue();
        if (std::abs (b - proc.getLoop().bpm) > 0.01) edit ([b] (Loop& l) { gen::changeBpm (l, b); });
    };
    header.length.onChange = [this]
    {
        const int id = header.length.getSelectedId();
        if (id <= 0) return;
        edit ([id] (Loop& l)
        {
            if (id == 1 || id >= 1000)
            {
                l.autoLength = true;
                l.targetSeconds = id == 1 ? 30.0 : id - 1000;
                const int bars = gen::autoBars (l);
                if (bars != l.bars)
                {
                    gen::setBars (l, bars);
                    for (auto& t : l.tracks) if (! t.locked && PresetLibrary::get().findPart (t.preset)) gen::generateTrack (l, t, t.preset, t.seed);
                }
            }
            else { l.autoLength = false; gen::setBars (l, id - 100); }
        });
    };
    header.loopType.onChange = [this]
    {
        const auto t = (LoopType) (header.loopType.getSelectedId() - 1);
        if (t != proc.getLoop().loopType) edit ([this, t] (Loop& l) { gen::setLoopType (l, t, newSeed()); }, true);
    };
    header.keyDice.onClick = [this] { edit ([this] (Loop& l) { Rng r (newSeed()); gen::randomKey (l, r); }, true); };
    header.scaleDice.onClick = [this] { edit ([this] (Loop& l) { Rng r (newSeed()); gen::randomScale (l, r); }, true); };
    header.bpmDice.onClick = [this] { edit ([this] (Loop& l) { Rng r (newSeed()); gen::randomBpm (l, r); }); };
    header.tsDice.onClick = [this] { edit ([this] (Loop& l) { Rng r (newSeed()); gen::randomTimeSig (l, r); }); };
    header.chordDice.onClick = [this] { edit ([this] (Loop& l) { Rng r (newSeed()); gen::randomProgression (l, r); }, true); };
    header.chords.onProgressionChosen = [this] (const std::vector<ChordSym>& prog, const std::string& name)
    {
        edit ([prog, name] (Loop& l) { gen::changeProgression (l, prog, name); }, true);
    };
    header.chords.onChordEdited = [this] (int idx, const ChordSym& c)
    {
        edit ([idx, c] (Loop& l)
        {
            auto prog = l.progression;
            if (idx >= 0 && idx < (int) prog.size()) prog[(size_t) idx] = c;
            gen::changeProgression (l, prog, "Custom");
        });
    };
}

void DungeonRogueEditor::buildToolbar()
{
    auto tool = [this] (juce::TextButton& b, EditSettings::Tool t, const char* tip)
    {
        b.setClickingTogglesState (true);
        b.setRadioGroupId (77);
        b.setTooltip (tip);
        b.onClick = [this, t] { editSettings.tool = t; };
        loopPage.addAndMakeVisible (b);
    };
    tool (toolDraw, EditSettings::Draw, "Draw notes: click to place, drag to set length (1)");
    tool (toolPaint, EditSettings::Paint, "Paint notes: drag across the grid (2)");
    tool (toolSelect, EditSettings::Select, "Select / move notes, rubber-band selection (3)");
    tool (toolErase, EditSettings::Erase, "Erase notes (4)");
    toolDraw.setToggleState (true, juce::dontSendNotification);

    for (size_t i = 0; i < grids().size(); ++i) grid.addItem (grids()[i].first, (int) i + 1);
    grid.setSelectedId (4, juce::dontSendNotification);
    grid.setTooltip ("Grid size");
    grid.onChange = [this] { editSettings.grid = grids()[(size_t) grid.getSelectedId() - 1].second; editSettings.defaultLength = editSettings.grid; for (auto* t : trackComps) t->getRoll().repaint(); };
    snap.setToggleState (true, juce::dontSendNotification);
    snap.onClick = [this] { editSettings.snap = snap.getToggleState(); };
    snap.setTooltip ("Notes snap to the grid");
    scaleLock.setToggleState (true, juce::dontSendNotification);
    scaleLock.onClick = [this] { editSettings.scaleLock = scaleLock.getToggleState(); for (auto* t : trackComps) t->getRoll().repaint(); };
    scaleLock.setTooltip ("Grid shows only notes in the key and scale");
    inputQ.setToggleState (true, juce::dontSendNotification);
    inputQ.onClick = [this] { editSettings.inputQuantize = inputQ.getToggleState(); };
    inputQ.setTooltip ("Quantize recorded MIDI to the grid while you play");
    chordMode.setClickingTogglesState (true);
    chordMode.setTooltip ("Chord mode: notes you play, draw or paint become the chosen chord (C)");
    chordMode.onClick = [this] { editSettings.chordMode = chordMode.getToggleState(); syncLiveInput(); };
    for (int c = 0; c < gen::NumChordTypes; ++c) chordType.addItem (gen::chordTypeName (c), c + 1);
    chordType.setSelectedId (1, juce::dontSendNotification);
    chordType.onChange = [this] { editSettings.chordType = chordType.getSelectedId() - 1; syncLiveInput(); };
    assist.setClickingTogglesState (true);
    assist.setTooltip ("Arp / motif assist: adds preset notes around what you record, draw or paint");
    assist.onClick = [this] { editSettings.assist = assist.getToggleState(); syncLiveInput(); };
    {
        auto names = gen::assistPresetNames();
        juce::PopupMenu* none = nullptr; (void) none;
        assistPreset.addSectionHeading ("Arpeggios");
        int id = 1;
        for (auto& n : names)
        {
            if (n.rfind ("Motif: ", 0) == 0 && id > 1 && names[(size_t) id - 2].rfind ("Arp: ", 0) == 0) assistPreset.addSectionHeading ("Motifs");
            assistPreset.addItem (n, id++);
        }
        assistPreset.setSelectedId (1, juce::dontSendNotification);
        assistPreset.onChange = [this] { editSettings.assistPreset = assistPreset.getText().toStdString(); syncLiveInput(); };
    }
    assistDice.onClick = [this]
    {
        const int n = assistPreset.getNumItems();
        assistPreset.setSelectedItemIndex (juce::Random::getSystemRandom().nextInt (n));
        assist.setToggleState (true, juce::sendNotification);
    };
    record.onClick = [this]
    {
        proc.recording = record.getToggleState();
        pendingRec.clear();
        if (proc.recording && ! proc.isPlaying()) { if (proc.isPatternMode()) proc.stopPattern(); proc.setPlaying (true); }
    };
    metronome.onClick = [this] { proc.metronome = metronome.getToggleState(); };

    for (auto* k : { &speed, &range, &density, &strum })
    {
        loopPage.addAndMakeVisible (k);
        k->onDragStart = [this] { proc.beginEdit(); knobEditOpen = true; };
        k->onDragEnd = [this] { knobEditOpen = false; proc.endEdit(); };
    }
    speed.slider.setSkewFactorFromMidPoint (1.0);
    range.slider.setSkewFactorFromMidPoint (1.0);
    speed.onChange = [this] (double v) { knobChanged (0, v); };
    range.onChange = [this] (double v) { knobChanged (1, v); };
    density.onChange = [this] (double v) { knobChanged (2, v); };
    strum.onChange = [this] (double v) { knobChanged (3, v); };
    speed.slider.setTooltip ("Playback speed: also used for exported audio and MIDI (double-click resets)");
    range.slider.setTooltip ("Range: narrow or widen the octave span of selected tracks (double-click resets)");
    density.slider.setTooltip ("Density: remove or add notes on selected tracks (double-click resets)");
    strum.slider.setTooltip ("Strum amount for chords on selected tracks (needs Strum on)");
    strumOn.setClickingTogglesState (true);
    strumOn.setTooltip ("Strum effect on/off");
    strumOn.onClick = [this] { const bool b = strumOn.getToggleState(); edit ([b] (Loop& l) { l.strumOn = b; for (auto& t : l.tracks) if (b && t.strum < 1e-3 && (t.role == Role::Chords || t.role == Role::Pads)) t.strum = 0.35; }); };
    strumDir.addItemList ({ "Down", "Up", "Alternate" }, 1);
    strumDir.setTooltip ("Strum direction");
    strumDir.onChange = [this] { const int d = strumDir.getSelectedId() - 1; edit ([d] (Loop& l) { l.strumDir = d; }); };
    strumEnds.addItemList ({ "Ends Together", "Ends Strummed", "Ends Reverse" }, 1);
    strumEnds.setTooltip ("Strum ends: release together, strummed like the starts, or in reverse order");
    strumEnds.onChange = [this] { const int d = strumEnds.getSelectedId() - 1; edit ([d] (Loop& l) { l.strumEnds = d; }); };
    loopPage.addAndMakeVisible (strumEnds);

    for (auto* c : std::initializer_list<juce::Component*> { &grid, &snap, &scaleLock, &inputQ, &chordMode, &chordType, &assist, &assistPreset, &assistDice,
                                                             &record, &metronome, &strumOn, &strumDir, &selectAll, &quantize, &humanize, &variation,
                                                             &saveToLib, &octDown, &octUp, &status })
        loopPage.addAndMakeVisible (c);

    selectAll.setButtonText ("SELECT ALL TRACKS");
    selectAll.setClickingTogglesState (true);
    selectAll.setTooltip ("Select all tracks: knobs and buttons affect every track (Ctrl+A)");
    selectAll.onClick = [this] { proc.selectAll = selectAll.getToggleState(); refreshAll(); };
    octDown.onClick = [this] { editTargets ([] (Loop& l, Track& t) { gen::bakeTransforms (l, t); gen::octave (t, -1); }); };
    octUp.onClick = [this] { editTargets ([] (Loop& l, Track& t) { gen::bakeTransforms (l, t); gen::octave (t, 1); }); };
    quantize.setTooltip ("Quantize selected tracks to the grid");
    quantize.onClick = [this] { const double g = editSettings.grid; editTargets ([g] (Loop& l, Track& t) { gen::bakeTransforms (l, t); gen::quantize (t, g, 1.0); }); };
    humanize.setTooltip ("Humanize timing and velocity on selected tracks");
    humanize.onClick = [this] { editTargets ([this] (Loop& l, Track& t) { gen::bakeTransforms (l, t); gen::humanize (t, newSeed(), 0.03, 12); }); };
    variation.setTooltip ("Create an A' variation of the whole loop (small melodic changes)");
    variation.onClick = [this] { proc.setLoop (gen::variation (proc.getLoop(), newSeed())); };
    saveToLib.setTooltip ("Save this loop to the library used by the Pattern tab");
    saveToLib.onClick = [this] { patternTab.saveCurrentLoopToLibrary(); };
    dragAll.setTooltip ("Drag all tracks as one multitrack MIDI file");
    status.setColour (juce::Label::textColourId, drui::theme().textDim);
    status.setJustificationType (juce::Justification::centredRight);
}

void DungeonRogueEditor::syncLiveInput()
{
    proc.setLiveInput (editSettings.chordMode, editSettings.chordType, editSettings.assist, editSettings.assistPreset);
}

void DungeonRogueEditor::knobChanged (int which, double v)
{
    auto& l = proc.getLoop();
    const bool open = knobEditOpen;
    if (! open) proc.beginEdit(); // double-click reset or MIDI learn
    if (which == 0) l.speed = v;
    else
        for (int i : proc.targetTracks())
        {
            auto& t = l.tracks[(size_t) i];
            if (which == 1) t.range = v;
            else if (which == 2) t.density = v;
            else if (which == 3) { t.strum = v; if (v > 0.001 && ! l.strumOn) { l.strumOn = true; strumOn.setToggleState (true, juce::dontSendNotification); } }
        }
    if (open) proc.refreshPlayback();
    else proc.endEdit();
}

void DungeonRogueEditor::layoutLoopPage()
{
    auto r = loopPage.getLocalBounds();
    auto tb = r.removeFromTop (72).reduced (14, 8);
    auto put = [&] (juce::Component& c, int w, int h = 28) { c.setBounds (tb.removeFromLeft (w).withSizeKeepingCentre (w, h)); tb.removeFromLeft (4); };
    auto knobsArea = tb.removeFromRight (4 * 56 + 110);
    put (toolDraw, 50); put (toolPaint, 50); put (toolSelect, 54); put (toolErase, 50); tb.removeFromLeft (4);
    put (grid, 70); put (snap, 58); put (scaleLock, 86); tb.removeFromLeft (4);
    put (chordMode, 54); put (chordType, 76); tb.removeFromLeft (4);
    put (assist, 80); put (assistDice, 28); put (assistPreset, juce::jmax (90, tb.getWidth() - 34 - 34 - 92 - 12)); tb.removeFromLeft (4);
    put (record, 34, 34); put (metronome, 34, 34); put (inputQ, 92);
    for (auto* k : { &speed, &range, &density, &strum }) { k->setBounds (knobsArea.removeFromLeft (56)); }
    knobsArea.removeFromLeft (4);
    strumOn.setBounds (knobsArea.removeFromTop (18));
    knobsArea.removeFromTop (2);
    strumDir.setBounds (knobsArea.removeFromTop (18));
    knobsArea.removeFromTop (2);
    strumEnds.setBounds (knobsArea.removeFromTop (18));

    auto bb = r.removeFromBottom (48).reduced (14, 9);
    auto putB = [&] (juce::Component& c, int w) { c.setBounds (bb.removeFromLeft (w)); bb.removeFromLeft (6); };
    putB (selectAll, 170); putB (octDown, 34); putB (octUp, 34); putB (quantize, 90); putB (humanize, 96); putB (variation, 110); putB (saveToLib, 130);
    status.setBounds (bb);
    trackViewport.setBounds (r.reduced (4, 2));
    layoutTracks();
}

void DungeonRogueEditor::layoutTracks()
{
    const int w = trackViewport.getWidth() - (trackViewport.isVerticalScrollBarShown() ? 12 : 0);
    int y = 0;
    for (int i = 0; i < trackComps.size(); ++i)
    {
        const int h = i < (int) trackHeights.size() ? trackHeights[(size_t) i] : 170;
        trackComps[i]->setBounds (0, y, w, h);
        y += h;
    }
    addTrack.setBounds (8, y + 6, 150, 32);
    const int total = y + 46;
    if (trackHolder.getWidth() != w || trackHolder.getHeight() != total) trackHolder.setSize (w, total);
}

void DungeonRogueEditor::rebuildTracks()
{
    const int n = (int) proc.getLoop().tracks.size();
    // keep heights for existing tracks; first track is large by default
    while ((int) trackHeights.size() < n) trackHeights.push_back (trackHeights.empty() ? 300 : 170);
    trackHeights.resize ((size_t) n);
    trackComps.clear();
    for (int i = 0; i < n; ++i)
    {
        auto* t = trackComps.add (new TrackComponent (proc, editSettings, i));
        t->onWheelResize = [this] (int idx, float d)
        {
            auto& h = trackHeights[(size_t) idx];
            h = juce::jlimit (128, 900, h + (d > 0 ? 40 : -40));
            layoutTracks();
        };
        t->onEditPatch = [this] (int idx) { synthTab.setTargetTrack (idx); tabs.setCurrentTabIndex (2); };
        t->onOpenPluginEditor = [this] (int idx) { openPluginEditor (idx); };
        t->onShowSettings = [this] { tabs.setCurrentTabIndex (4); };
        t->onChanged = [this] { refreshAll(); };
        trackHolder.addAndMakeVisible (t);
    }
    lastTrackCount = n;
    layoutTracks();
}

void DungeonRogueEditor::refreshAll()
{
    header.refresh();
    const auto& l = proc.getLoop();
    const int at = juce::jlimit (0, juce::jmax (0, (int) l.tracks.size() - 1), proc.activeTrack.load());
    if (! l.tracks.empty())
    {
        const auto& t = l.tracks[(size_t) at];
        range.slider.setValue (t.range, juce::dontSendNotification);
        density.slider.setValue (t.density, juce::dontSendNotification);
        strum.slider.setValue (t.strum, juce::dontSendNotification);
    }
    speed.slider.setValue (l.speed, juce::dontSendNotification);
    strumOn.setToggleState (l.strumOn, juce::dontSendNotification);
    strumDir.setSelectedId (l.strumDir + 1, juce::dontSendNotification);
    selectAll.setToggleState (proc.selectAll, juce::dontSendNotification);
    metronome.setToggleState (proc.metronome, juce::dontSendNotification);
    record.setToggleState (proc.recording, juce::dontSendNotification);
    for (auto* t : trackComps) t->refresh();
    if (synthTab.isVisible()) synthTab.refresh();
    patternTab.refresh();
    mixerTab.refresh();
    strumEnds.setSelectedId (l.strumEnds + 1, juce::dontSendNotification);
    if (proc.lastStatus.isNotEmpty()) { status.setText (proc.lastStatus, juce::dontSendNotification); proc.lastStatus.clear(); }
    status.setColour (juce::Label::textColourId, drui::theme().textDim);
}

void DungeonRogueEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if ((int) proc.getLoop().tracks.size() != lastTrackCount) rebuildTracks();
    // close editors for plugins that went away
    for (auto it = pluginWindows.begin(); it != pluginWindows.end();)
    {
        auto* w = it->second.get();
        auto* ed = dynamic_cast<juce::AudioProcessorEditor*> (w->getContentComponent());
        if (ed == nullptr || proc.getTrackPlugin (it->first) != ed->getAudioProcessor()) it = pluginWindows.erase (it);
        else ++it;
    }
    refreshAll();
}

//==============================================================================
void DungeonRogueEditor::timerCallback()
{
    proc.housekeeping();
    for (auto* t : trackComps) t->updateMeter();
    if (mixerTab.isVisible()) mixerTab.updateMeters();
    processRecording();
    processLearn();
    header.time.repaint();
    const bool playingNow = proc.isPlaying();
    static bool lastPlaying = false;
    if (playingNow || lastPlaying)
    {
        header.chords.repaint();
        for (auto* t : trackComps) t->getRoll().repaint();
        patternTab.refresh();
    }
    if (playingNow != lastPlaying) header.refresh();
    lastPlaying = playingNow;
    if (proc.hostSync != header.sync.getToggleState()) header.sync.setToggleState (proc.hostSync, juce::dontSendNotification);

    if (++autosaveCounter >= 30 * 60)
    {
        autosaveCounter = 0;
        drui::userDir ("Autosave").getChildFile ("autosave.drloop").replaceWithText (loopToJson (proc.getLoop()));
    }
}

void DungeonRogueEditor::processRecording()
{
    auto events = proc.popRecorded();
    if (events.empty()) return;
    auto& l = proc.getLoop();
    const int ti = juce::jlimit (0, juce::jmax (0, (int) l.tracks.size() - 1), proc.activeTrack.load());
    if (l.tracks.empty()) return;
    std::vector<Note> add;
    const double L = l.lengthBeats();
    const auto ks = l.ks();
    for (auto& e : events)
    {
        if (e.velocity > 0) { pendingRec[e.pitch] = { e.beat, e.velocity }; continue; }
        auto it = pendingRec.find (e.pitch);
        if (it == pendingRec.end()) continue;
        double start = it->second.first;
        double len = e.beat - start;
        if (len <= 0) len += L;
        Note n { editSettings.scaleLock ? ks.snap (e.pitch) : e.pitch, start, juce::jmax (0.0625, len), it->second.second, false };
        pendingRec.erase (it);
        if (editSettings.inputQuantize && editSettings.grid > 0)
        {
            n.start = std::round (n.start / editSettings.grid) * editSettings.grid;
            if (n.start >= L) n.start -= L;
            n.length = juce::jmax (editSettings.grid, std::round (n.length / editSettings.grid) * editSettings.grid);
        }
        add.push_back (n);   // chord mode / arp / motif were applied live by the processor
    }
    if (add.empty()) return;
    proc.beginEdit();
    auto& t = l.tracks[(size_t) ti];
    gen::bakeTransforms (l, t);
    for (auto& n : add) { n.length = juce::jmin (n.length, L - n.start); if (n.length > 0) t.notes.push_back (n); }
    std::sort (t.notes.begin(), t.notes.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
    proc.endEdit();
}

void DungeonRogueEditor::processLearn()
{
    for (auto& e : proc.popLearnEvents())
    {
        if (e.action < 0) { settingsTab.refresh(); continue; }
        const double v = e.value / 127.0;
        switch (e.action)
        {
            case DungeonRogueProcessor::LearnPlay: if (e.value >= 64) togglePlay(); break;
            case DungeonRogueProcessor::LearnBigDice: if (e.value >= 64) bigDice(); break;
            case DungeonRogueProcessor::LearnPanic: if (e.value >= 64) proc.panic(); break;
            case DungeonRogueProcessor::LearnSpeed: speed.slider.setValue (speed.slider.proportionOfLengthToValue (v)); break;
            case DungeonRogueProcessor::LearnRange: range.slider.setValue (range.slider.proportionOfLengthToValue (v)); break;
            case DungeonRogueProcessor::LearnDensity: density.slider.setValue (v); break;
            case DungeonRogueProcessor::LearnStrum: strum.slider.setValue (v); break;
            default: break;
        }
    }
}

//==============================================================================
void DungeonRogueEditor::saveLoop()
{
    proc.captureTrackPluginStates();
    const auto& l = proc.getLoop();
    auto initial = drui::userDir ("Loops").getChildFile (juce::File::createLegalFileName (juce::String (l.name)) + ".drloop");
    if (initial.existsAsFile())   // never overwrite silently: suggest a fresh mood name
        for (int tries = 0; tries < 20 && initial.existsAsFile(); ++tries)
            initial = drui::userDir ("Loops").getChildFile (juce::File::createLegalFileName (juce::String (gen::loopName (l.mood, newSeed()))) + ".drloop");
    drexport::chooseFile ("Save loop", initial, "*.drloop", true, [this] (juce::File f)
    {
        f = f.withFileExtension ("drloop");
        auto& lp = proc.getLoop();
        lp.name = f.getFileNameWithoutExtension().toStdString();
        f.replaceWithText (loopToJson (lp));
        status.setText ("Saved " + f.getFullPathName(), juce::dontSendNotification);
        patternTab.refreshLibrary();
    });
}

void DungeonRogueEditor::loadLoop()
{
    drexport::chooseFile ("Load loop", drui::userDir ("Loops"), "*.drloop;*.mid;*.midi", false, [this] (juce::File f)
    {
        if (f.hasFileExtension ("mid;midi")) { importMidi (f); return; }
        Loop l;
        if (loopFromJson (f.loadFileAsString().toStdString(), l)) { proc.setLoop (l); rebuildTracks(); for (auto* t : trackComps) t->getRoll().fitToNotes(); }
        else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Load failed", "That file is not a Dungeon Rogue loop.");
    });
}

void DungeonRogueEditor::showExportMenu()
{
    juce::PopupMenu m;
    m.addItem (1, "Export MP3 / WAV...");
    m.addItem (2, "Export MIDI (all tracks)...");
    m.addItem (3, "Export MIDI (active track)...");
    m.addSeparator();
    m.addItem (4, "Import MIDI file...");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&header.exportBtn), [this] (int r)
    {
        if (r == 1) drexport::exportLoopAudio (proc, proc.getLoop());
        else if (r == 2) drexport::exportLoopMidi (proc.getLoop());
        else if (r == 3)
        {
            Loop one = proc.getLoop();
            const int at = proc.activeTrack;
            if (at >= 0 && at < (int) one.tracks.size()) { auto t = one.tracks[(size_t) at]; one.tracks = { t }; one.name += " - " + t.name; }
            drexport::exportLoopMidi (one);
        }
        else if (r == 4)
            drexport::chooseFile ("Import MIDI", drui::userDataDir(), "*.mid;*.midi", false, [this] (juce::File f) { importMidi (f); });
    });
}

void DungeonRogueEditor::importMidi (const juce::File& f)
{
    ImportedMidi im;
    if (! readMidiFile (f.getFullPathName().toStdString(), im))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Import failed", "Could not read that MIDI file.");
        return;
    }
    auto* w = new juce::AlertWindow ("Import MIDI", f.getFileName() + ": " + juce::String (im.tracks.size()) + " tracks, " + juce::String (im.bpm, 1) + " BPM", juce::MessageBoxIconType::NoIcon);
    w->addComboBox ("mode", { "Replace the current loop", "Add as new tracks" }, "Import");
    w->addComboBox ("scale", { "Detect key & scale from the file", "Conform notes to the current key & scale", "Keep notes exactly" }, "Pitches");
    w->addButton ("Import", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w, im, f] (int r)
    {
        std::unique_ptr<juce::AlertWindow> owner (w);
        if (r != 1) return;
        const bool replace = w->getComboBoxComponent ("mode")->getSelectedItemIndex() == 0;
        const int scaleMode = w->getComboBoxComponent ("scale")->getSelectedItemIndex();
        edit ([&] (Loop& l)
        {
            if (replace)
            {
                l.tracks.clear();
                l.bpm = im.bpm; l.tsNum = im.tsNum; l.tsDen = im.tsDen; l.speed = 1.0; l.autoLength = false;
                l.name = f.getFileNameWithoutExtension().toStdString();
            }
            double end = 0;
            std::vector<Note> all;
            for (auto& [nm, notes] : im.tracks) for (auto& n : notes) { end = std::max (end, n.start + n.length); all.push_back (n); }
            if (replace)
            {
                l.bars = juce::jmax (1, (int) std::ceil (end / l.barBeats() - 1e-6));
                if (scaleMode == 0) gen::detectKeyScale (all, l.key, l.scale);
                l.progression = parseProgression ("1"); l.progressionName = "Imported";
            }
            for (auto& [nm, notes] : im.tracks)
            {
                double avg = 0; int poly = 0;
                for (size_t i = 0; i < notes.size(); ++i) { avg += notes[i].pitch; if (i > 0 && std::abs (notes[i].start - notes[i - 1].start) < 1e-3) ++poly; }
                avg /= juce::jmax<size_t> (1, notes.size());
                const Role role = avg < 48 ? Role::Bass : poly > (int) notes.size() / 3 ? Role::Chords : Role::Melody;
                Track t = gen::makeTrack (role, l.mood);
                t.name = nm;
                t.notes = notes;
                t.preset.clear();
                for (auto& n : t.notes) n.length = std::min (n.length, l.lengthBeats() - n.start);
                t.notes.erase (std::remove_if (t.notes.begin(), t.notes.end(), [&] (const Note& n) { return n.start >= l.lengthBeats(); }), t.notes.end());
                l.tracks.push_back (t);
            }
            if (scaleMode == 1) gen::conformToScale (l);
            if (l.tracks.empty()) l.tracks.push_back (gen::makeTrack (Role::Melody, l.mood));
        }, true);
        rebuildTracks();
    }), false);
}

bool DungeonRogueEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (juce::File (f).hasFileExtension ("mid;midi;drloop;drstate")) return true;
    return false;
}

void DungeonRogueEditor::filesDropped (const juce::StringArray& files, int, int)
{
    juce::File f (files[0]);
    if (f.hasFileExtension ("mid;midi")) importMidi (f);
    else if (f.hasFileExtension ("drloop")) { Loop l; if (loopFromJson (f.loadFileAsString().toStdString(), l)) { proc.setLoop (l); rebuildTracks(); } }
    else if (f.hasFileExtension ("drstate")) { juce::String err; proc.loadInstrumentState (f.loadFileAsString(), err); }
}

void DungeonRogueEditor::toggleMaximize()
{
    if (auto* dw = dynamic_cast<juce::DocumentWindow*> (getTopLevelComponent()); dw != nullptr && juce::JUCEApplicationBase::isStandaloneApp())
    {
        dw->setFullScreen (! dw->isFullScreen());
        return;
    }
    if (! maximized)
    {
        restoreBounds = getBounds();
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
        {
            auto area = d->userArea;
            setSize (area.getWidth() - 40, area.getHeight() - 80);
        }
    }
    else setSize (restoreBounds.getWidth(), restoreBounds.getHeight());
    maximized = ! maximized;
}

void DungeonRogueEditor::showHelp()
{
    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Dungeon Rogue - Quick Help",
        "1. Pick a MOOD, then press the big ROLL dice (D) for a complete loop.\n"
        "2. Small dice roll one thing: key, scale, tempo, time signature, chords, a track's preset, rhythm or assist preset.\n"
        "3. The track's ~ dice rerolls its MIDI into something very similar.\n"
        "4. Draw / Paint / Select / Erase notes in the grid. Notes snap to the grid and the scale.\n"
        "5. Mouse wheel on a grid resizes the track. Ctrl+wheel zooms, Shift+wheel scrolls pitch.\n"
        "6. Save loops to the library, then build songs in the Pattern tab.\n"
        "7. Load your VST3 instruments from each track's instrument button (set folders in Settings).\n\n"
        "Space play/stop | D big dice | Ctrl+Z/Y undo/redo | Ctrl+S save | Ctrl+O open | Ctrl+E export\n"
        "R record | 1-4 tools | C chord mode | Ctrl+A select all tracks | Ctrl+Up/Down octave | Del delete notes");
}

void DungeonRogueEditor::openPluginEditor (int index)
{
    auto* plug = proc.getTrackPlugin (index);
    if (plug == nullptr) return;
    if (auto it = pluginWindows.find (index); it != pluginWindows.end()) { it->second->toFront (true); return; }
    auto* ed = plug->createEditorIfNeeded();
    if (ed == nullptr) ed = new juce::GenericAudioProcessorEditor (*plug);
    pluginWindows[index] = std::make_unique<PluginWindow> (ed, plug->getName() + " - " + juce::String (proc.getLoop().tracks[(size_t) index].name),
                                                            [this, index] { pluginWindows.erase (index); });
}

bool DungeonRogueEditor::keyPressed (const juce::KeyPress& k)
{
    const auto mods = k.getModifiers();
    const int code = k.getKeyCode();
    if (code == juce::KeyPress::spaceKey) { togglePlay(); return true; }
    if (mods.isCommandDown() && (code == 'Z' || code == 'z')) { if (mods.isShiftDown()) proc.redo(); else proc.undo(); return true; }
    if (mods.isCommandDown() && (code == 'Y' || code == 'y')) { proc.redo(); return true; }
    if (mods.isCommandDown() && (code == 'S' || code == 's')) { saveLoop(); return true; }
    if (mods.isCommandDown() && (code == 'O' || code == 'o')) { loadLoop(); return true; }
    if (mods.isCommandDown() && (code == 'E' || code == 'e')) { drexport::exportLoopAudio (proc, proc.getLoop()); return true; }
    if (mods.isCommandDown() && (code == 'A' || code == 'a')) { selectAll.setToggleState (! selectAll.getToggleState(), juce::sendNotification); return true; }
    if (mods.isCommandDown() && code == juce::KeyPress::upKey) { octUp.triggerClick(); return true; }
    if (mods.isCommandDown() && code == juce::KeyPress::downKey) { octDown.triggerClick(); return true; }
    if (code == juce::KeyPress::F1Key) { showHelp(); return true; }
    if (mods.isAnyModifierKeyDown()) return false;
    switch (k.getTextCharacter())
    {
        case 'd': case 'D': bigDice(); return true;
        case 'r': case 'R': record.triggerClick(); return true;
        case 'c': case 'C': chordMode.triggerClick(); return true;
        case '1': toolDraw.triggerClick(); return true;
        case '2': toolPaint.triggerClick(); return true;
        case '3': toolSelect.triggerClick(); return true;
        case '4': toolErase.triggerClick(); return true;
        default: break;
    }
    return false;
}
