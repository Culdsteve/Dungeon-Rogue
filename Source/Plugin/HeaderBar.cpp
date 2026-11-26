#include <map>
#include "HeaderBar.h"
#include "MidiFile.h"

using namespace dr;

ChordDisplay::ChordDisplay (DungeonRogueProcessor& p) : proc (p)
{
    setTooltip ("Chord progression: click a chord to change it, click the empty area to pick a preset");
}

void ChordDisplay::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (th.panelAlt);
    g.fillRoundedRectangle (r, 6.0f);
    std::vector<std::pair<juce::String, juce::String>> items;
    int current = -1;
    if (customChords) items = customChords();
    else
    {
        const auto& l = proc.getLoop();
        const auto ks = l.ks();
        for (auto& c : l.progression) items.push_back ({ ks.roman (c), ks.chordName (c) });
        if (proc.isPlaying() && ! proc.isPatternMode()) current = l.chordIndexAt (proc.getPositionBeats());
    }
    auto inner = r.reduced (4.0f, 3.0f);
    if (items.empty()) return;
    const float w = inner.getWidth() / (float) items.size();
    for (size_t i = 0; i < items.size(); ++i)
    {
        auto cr = juce::Rectangle<float> (inner.getX() + w * (float) i, inner.getY(), w, inner.getHeight()).reduced (2.0f, 0.0f);
        const bool cur = (int) i == current;
        g.setColour (cur ? th.accent : th.panel);
        g.fillRoundedRectangle (cr, 4.0f);
        g.setColour (cur ? th.panelAlt : th.text);
        const bool small = items.size() > 8;
        g.setFont (juce::Font (juce::FontOptions (small ? 11.0f : 14.0f, juce::Font::bold)));
        g.drawText (items[i].first, cr.removeFromTop (cr.getHeight() * 0.55f), juce::Justification::centredBottom, true);
        g.setColour (cur ? th.panelAlt : th.accent);
        g.setFont (juce::Font (juce::FontOptions (small ? 9.0f : 11.0f)));
        g.drawText (items[i].second, cr, juce::Justification::centredTop, true);
    }
}

void ChordDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (customChords) return;
    const auto& l = proc.getLoop();
    const auto ks = l.ks();
    const int count = (int) l.progression.size();
    const int idx = count > 0 ? juce::jlimit (0, count - 1, (int) (e.position.x / (float) getWidth() * (float) count)) : -1;
    juce::PopupMenu m;
    if (idx >= 0 && ! e.mods.isShiftDown())
    {
        m.addSectionHeader ("Chord " + juce::String (idx + 1) + ": " + ks.roman (l.progression[(size_t) idx]));
        juce::PopupMenu diat, alt;
        for (int d = 0; d < 7; ++d)
        {
            ChordSym c; c.degree = d;
            diat.addItem (100 + d, juce::String (ks.roman (c)) + "   " + ks.chordName (c));
        }
        m.addSubMenu ("Diatonic", diat);
        const std::vector<std::pair<const char*, const char*>> alts = {
            { "Major (raised 3rd)", "M" }, { "Minor", "m" }, { "Sus2", "s2" }, { "Sus4", "s4" }, { "Power (5)", "p" }, { "Add 7th", "7" },
        };
        for (size_t a = 0; a < alts.size(); ++a)
        {
            auto c = parseProgression (std::to_string (l.progression[(size_t) idx].degree + 1) + alts[a].second)[0];
            alt.addItem (200 + (int) a, juce::String (alts[a].first) + "   " + ks.chordName (c));
        }
        ChordSym nea = parseProgression ("b2M")[0];
        alt.addItem (300, juce::String ("Neapolitan bII   ") + ks.chordName (nea));
        ChordSym b6 = parseProgression ("b6M")[0];
        alt.addItem (301, juce::String ("Borrowed bVI   ") + ks.chordName (b6));
        m.addSubMenu ("Colour", alt);
        m.addSeparator();
    }
    // progression presets grouped by mood
    std::map<std::string, juce::PopupMenu> groups;
    auto& lib = PresetLibrary::get();
    for (size_t i = 0; i < lib.progressions.size(); ++i)
    {
        const auto& p = lib.progressions[i];
        const auto first = p.moods.substr (0, p.moods.find (' '));
        auto c = parseProgression (p.text);
        juce::String preview;
        for (auto& x : c) preview << ks.roman (x) << " ";
        groups[first].addItem (1000 + (int) i, juce::String (p.name) + "    " + preview.trim());
    }
    juce::PopupMenu presets;
    for (auto& [k, menu] : groups) presets.addSubMenu (juce::String (k).toUpperCase(), menu);
    m.addSubMenu ("Progression presets", presets);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, idx] (int r)
    {
        if (r <= 0) return;
        const auto& lp = proc.getLoop();
        if (r >= 1000)
        {
            const auto& p = PresetLibrary::get().progressions[(size_t) r - 1000];
            if (onProgressionChosen) onProgressionChosen (parseProgression (p.text), p.name);
            return;
        }
        if (idx < 0) return;
        ChordSym c = lp.progression[(size_t) idx];
        if (r >= 100 && r < 107) { c = ChordSym(); c.degree = r - 100; }
        else if (r >= 200 && r < 206)
        {
            static const char* suf[] = { "M", "m", "s2", "s4", "p", "7" };
            c = parseProgression (std::to_string (c.degree + 1) + suf[r - 200])[0];
        }
        else if (r == 300) c = parseProgression ("b2M")[0];
        else if (r == 301) c = parseProgression ("b6M")[0];
        if (onChordEdited) onChordEdited (idx, c);
    });
}

void TimeDisplay::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (th.panelAlt);
    g.fillRoundedRectangle (r, 6.0f);
    auto fmt = [] (double s)
    {
        const int m = (int) (s / 60.0);
        const double sec = s - m * 60;
        return juce::String (m).paddedLeft ('0', 2) + ":" + juce::String (sec, 1).paddedLeft ('0', 4);
    };
    double total = proc.getLoop().seconds();
    if (proc.isPatternMode()) total = proc.patternLengthBeats() * 60.0 / juce::jmax (1.0, proc.patternRefBpm);
    const double now = proc.isPlaying() ? proc.getPositionSeconds() : 0.0;
    g.setColour (th.accent);
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 22.0f, juce::Font::bold)));
    g.drawText (fmt (now), r.removeFromTop (r.getHeight() * 0.62f), juce::Justification::centredBottom);
    g.setColour (th.textDim);
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain)));
    juce::String sub = "/ " + fmt (total);
    if (proc.isPatternMode()) sub = "PATTERN " + sub;
    else sub << "   " << proc.getLoop().bars << " bars";
    g.drawText (sub, r, juce::Justification::centredTop);
}

//==============================================================================
HeaderBar::HeaderBar (DungeonRogueProcessor& p) : proc (p), time (p), chords (p)
{
    dragAll = std::make_unique<MidiDragHandle> ([this]
    {
        auto f = drui::userDir ("Temp").getChildFile (juce::File::createLegalFileName (juce::String (proc.getLoop().name)) + ".mid");
        dr::writeMidiFile (f.getFullPathName().toStdString(), proc.getLoop());
        return f;
    }, "DRAG ALL");
    dragAll->setTooltip ("Drag every track into your DAW as one multitrack MIDI file");
    addAndMakeVisible (*dragAll);
    for (int i = 0; i < (int) LoopType::Count; ++i) loopType.addItem (loopTypeName ((LoopType) i), i + 1);
    loopType.setTooltip ("Loop type: Intro / Verse / Chorus / Bridge / Breakdown / Build-Up / Ending shape the generated notes");
    addAndMakeVisible (loopType);
    for (auto* c : std::initializer_list<juce::Component*> { &play, &time, &bigDice, &undo, &redo, &mood, &moodDice, &complexity, &seedLabel, &seedLock,
                                                             &newLoop, &load, &save, &exportBtn, &themeBtn, &sync, &panic, &maximize, &help,
                                                             &key, &scale, &timeSig, &length, &keyDice, &scaleDice, &bpmDice, &tsDice, &bpm, &chords, &chordDice })
        addAndMakeVisible (c);

    bigDice.setPips (6);
    bigDice.setLabel ("ROLL");
    for (auto& m : PresetLibrary::get().moods) mood.addItem (m.name, mood.getNumItems() + 1);
    mood.setTooltip ("Mood: biases every dice roll (scales, tempo, chords, sounds)");
    complexity.setSliderStyle (juce::Slider::LinearHorizontal);
    complexity.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    complexity.setRange (0.0, 1.0);
    complexity.setDoubleClickReturnValue (true, 0.5);
    complexity.setTooltip ("Simple <-> Complex: biases preset choices and number of tracks");
    seedLabel.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain)));
    seedLabel.setTooltip ("Current random seed");
    seedLabel.setJustificationType (juce::Justification::centred);

    for (int i = 0; i < 12; ++i) key.addItem (pcName (i), i + 1);
    key.setTooltip ("Key");
    for (size_t i = 0; i < scales().size(); ++i) scale.addItem (scales()[i].name, (int) i + 1);
    scale.setTooltip ("Scale / mode: the grid locks to it");
    for (auto ts : { "4/4", "3/4", "6/8", "5/4", "7/8", "12/8", "2/4", "9/8" }) timeSig.addItem (ts, timeSig.getNumItems() + 1);
    timeSig.setTooltip ("Time signature");
    length.addItem ("30 sec (auto)", 1);
    for (int b : { 2, 4, 8, 12, 16, 24, 32 }) length.addItem (juce::String (b) + " bars", 100 + b);
    for (int s : { 15, 45, 60 }) length.addItem (juce::String (s) + " sec (auto)", 1000 + s);
    length.setTooltip ("Loop length");
    bpm.setSliderStyle (juce::Slider::IncDecButtons);
    bpm.setRange (30.0, 200.0, 1.0);
    bpm.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 52, 28);
    bpm.setTextValueSuffix (" bpm");
    bpm.setTooltip ("Tempo (BPM)");
    bpm.setIncDecButtonsMode (juce::Slider::incDecButtonsDraggable_Vertical);
}

void HeaderBar::refresh()
{
    const auto& l = proc.getLoop();
    for (int i = 0; i < mood.getNumItems(); ++i)
        if (mood.getItemText (i) == juce::String (l.mood)) mood.setSelectedItemIndex (i, juce::dontSendNotification);
    complexity.setValue (l.complexity, juce::dontSendNotification);
    seedLabel.setText ("#" + juce::String (l.seed % 100000), juce::dontSendNotification);
    seedLock.setToggleState (l.seedLocked, juce::dontSendNotification);
    key.setSelectedId (l.key + 1, juce::dontSendNotification);
    scale.setSelectedId (l.scale + 1, juce::dontSendNotification);
    timeSig.setText (juce::String (l.tsNum) + "/" + juce::String (l.tsDen), juce::dontSendNotification);
    bpm.setValue (l.bpm, juce::dontSendNotification);
    if (l.autoLength) length.setSelectedId (std::abs (l.targetSeconds - 30.0) < 0.5 ? 1 : 1000 + (int) l.targetSeconds, juce::dontSendNotification);
    else length.setText (juce::String (l.bars) + " bars", juce::dontSendNotification);
    sync.setToggleState (proc.hostSync, juce::dontSendNotification);
    loopType.setSelectedId ((int) l.loopType + 1, juce::dontSendNotification);
    undo.setEnabled (proc.canUndo());
    redo.setEnabled (proc.canRedo());
    play.setIcon (proc.isPlaying() ? drui::icons::Stop : drui::icons::Play);
    play.setToggleState (proc.isPlaying(), juce::dontSendNotification);
    repaint();
}

void HeaderBar::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    g.setColour (th.panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 10.0f);
    auto r = getLocalBounds().reduced (14, 8).removeFromTop (64).removeFromLeft (236);
    drui::icons::draw (g, drui::icons::Gate, r.removeFromLeft (46).toFloat().reduced (0, 6), th.accent);
    r.removeFromLeft (6);
    g.setColour (th.accent);
    g.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
    g.drawText ("DUNGEON", r.removeFromTop (26), juce::Justification::bottomLeft);
    g.setColour (th.text);
    g.drawText ("ROGUE", r.removeFromTop (24), juce::Justification::topLeft);
    g.setColour (th.textDim);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("dungeon synth loop forge", r.removeFromTop (12), juce::Justification::topLeft);

    // small captions over row-2 controls
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.setColour (th.textDim);
    auto cap = [&] (juce::Component& c, const char* t) { g.drawText (t, c.getX(), c.getY() - 12, c.getWidth() + 40, 12, juce::Justification::left); };
    cap (key, "KEY"); cap (loopType, "LOOP TYPE"); cap (scale, "SCALE / MODE"); cap (bpm, "TEMPO"); cap (timeSig, "TIME SIG"); cap (length, "LENGTH");
    cap (mood, "MOOD"); cap (complexity, "SIMPLE - COMPLEX");
    g.drawText ("CHORD PROGRESSION" + (proc.getLoop().progressionName.empty() ? juce::String() : juce::String ("  -  ") + juce::String (proc.getLoop().progressionName).toUpperCase()),
                chords.getX(), chords.getY() - 12, chords.getWidth(), 12, juce::Justification::left);
}

void HeaderBar::resized()
{
    auto r = getLocalBounds().reduced (14, 8);
    auto row1 = r.removeFromTop (64);
    row1.removeFromLeft (236);
    play.setBounds (row1.removeFromLeft (76));
    row1.removeFromLeft (8);
    time.setBounds (row1.removeFromLeft (150));
    row1.removeFromLeft (8);
    bigDice.setBounds (row1.removeFromLeft (110));
    row1.removeFromLeft (8);
    dragAll->setBounds (row1.removeFromLeft (128));
    row1.removeFromLeft (8);
    auto ur = row1.removeFromLeft (36);
    undo.setBounds (ur.removeFromTop (30));
    ur.removeFromTop (4);
    redo.setBounds (ur.removeFromTop (30));
    row1.removeFromLeft (12);

    // right-side icon cluster
    const int ib = 30;
    auto right = row1.removeFromRight (5 * (ib + 4));
    auto rTop = right.removeFromTop (30), rBot = right.removeFromBottom (30);
    for (auto* b : { &newLoop, &load, &save, &exportBtn, &help }) { b->setBounds (rTop.removeFromLeft (ib)); rTop.removeFromLeft (4); }
    for (auto* b : { &themeBtn, &sync, &panic, &maximize }) { b->setBounds (rBot.removeFromLeft (ib)); rBot.removeFromLeft (4); }
    row1.removeFromRight (8);

    auto moodArea = row1.removeFromLeft (juce::jmin (220, row1.getWidth()));
    auto mt = moodArea.removeFromTop (36).withTrimmedTop (12);
    moodDice.setBounds (mt.removeFromRight (26));
    mt.removeFromRight (4);
    mood.setBounds (mt);
    moodArea.removeFromTop (12);
    auto mb = moodArea.removeFromTop (16);
    seedLock.setBounds (mb.removeFromRight (26));
    seedLabel.setBounds (mb.removeFromRight (64));
    complexity.setBounds (mb);

    r.removeFromTop (16);
    auto row2 = r.removeFromTop (34);
    auto put = [&] (juce::Component& c, int w) { c.setBounds (row2.removeFromLeft (w)); row2.removeFromLeft (4); };
    put (key, 64); put (keyDice, 30); row2.removeFromLeft (8);
    put (scale, 170); put (scaleDice, 30); row2.removeFromLeft (8);
    put (bpm, 120); put (bpmDice, 30); row2.removeFromLeft (8);
    put (timeSig, 70); put (tsDice, 30); row2.removeFromLeft (8);
    put (length, 118); row2.removeFromLeft (4);
    put (loopType, 100); row2.removeFromLeft (8);
    chordDice.setBounds (row2.removeFromRight (34));
    row2.removeFromRight (4);
    chords.setBounds (row2);
}
