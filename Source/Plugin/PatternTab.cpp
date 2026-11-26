#include "PatternTab.h"
#include "ExportUtils.h"

using namespace dr;

static Loop blockLoop (const PatternBlock& b)
{
    Loop l;
    loopFromJson (b.loopJson, l);
    return l;
}

std::vector<juce::Rectangle<float>> BlockStrip::blockRects() const
{
    std::vector<juce::Rectangle<float>> r;
    double total = 0;
    std::vector<double> secs;
    for (auto& b : pattern.blocks) { const double s = blockLoop (b).seconds() * juce::jmax (1, b.repeats); secs.push_back (s); total += s; }
    auto area = getLocalBounds().toFloat().reduced (8.0f, 10.0f);
    double x = area.getX();
    for (auto s : secs)
    {
        const double w = total > 0 ? s / total * area.getWidth() : 0;
        r.push_back ({ (float) x, area.getY(), (float) w, area.getHeight() });
        x += w;
    }
    return r;
}

int BlockStrip::indexAt (juce::Point<float> p) const
{
    auto rs = blockRects();
    for (size_t i = 0; i < rs.size(); ++i) if (rs[i].contains (p)) return (int) i;
    return -1;
}

void BlockStrip::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    g.setColour (th.panelAlt);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    auto rs = blockRects();
    if (rs.empty())
    {
        g.setColour (th.textDim);
        g.setFont (juce::Font (juce::FontOptions (15.0f)));
        g.drawText ("Empty pattern: double-click loops in the library, or roll the pattern dice.", getLocalBounds(), juce::Justification::centred);
        return;
    }
    double beatsSoFar = 0;
    const double nowBeat = proc.isPatternMode() ? proc.getPositionBeats() : -1;
    for (size_t i = 0; i < rs.size(); ++i)
    {
        const auto l = blockLoop (pattern.blocks[i]);
        const auto ks = l.ks();
        auto r = rs[i].reduced (2.0f, 0.0f);
        const double blockBeats = l.seconds() * juce::jmax (1, pattern.blocks[i].repeats) * proc.patternRefBpm / 60.0;
        const bool playingHere = nowBeat >= beatsSoFar && nowBeat < beatsSoFar + blockBeats;
        beatsSoFar += blockBeats;
        g.setColour ((int) i == selected ? th.accent.withAlpha (0.35f) : th.panel);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (playingHere ? th.accent : ((int) i == selected ? th.accent : th.grid));
        g.drawRoundedRectangle (r, 6.0f, playingHere ? 3.0f : 1.5f);
        auto inner = r.reduced (6.0f);
        g.setColour (th.text);
        g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        g.drawText (juce::String (pattern.blocks[i].loopName), inner.removeFromTop (18), juce::Justification::centredLeft, true);
        g.setColour (th.textDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText (juce::String (pcName (l.key)) + " " + scales()[(size_t) l.scale].name + "  " + juce::String (l.bpm, 0) + " bpm  x" + juce::String (pattern.blocks[i].repeats),
                    inner.removeFromTop (16), juce::Justification::centredLeft, true);
        // chord lane
        auto lane = inner.removeFromBottom (juce::jmin (34.0f, inner.getHeight()));
        const float cw = lane.getWidth() / (float) juce::jmax<size_t> (1, l.progression.size());
        for (size_t c = 0; c < l.progression.size(); ++c)
        {
            auto cr = juce::Rectangle<float> (lane.getX() + cw * (float) c, lane.getY(), cw, lane.getHeight()).reduced (1.0f);
            g.setColour (th.panelAlt);
            g.fillRoundedRectangle (cr, 3.0f);
            g.setColour (th.accent);
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            g.drawText (juce::String (ks.roman (l.progression[c])), cr.removeFromTop (cr.getHeight() * 0.55f), juce::Justification::centred, true);
            g.setColour (th.text);
            g.setFont (juce::Font (juce::FontOptions (9.0f)));
            g.drawText (juce::String (ks.chordName (l.progression[c])), cr, juce::Justification::centred, true);
        }
        // mini note preview
        g.setColour (th.accent.withAlpha (0.35f));
        const double L = l.lengthBeats();
        for (auto& t : l.tracks)
            for (auto& n : t.notes)
            {
                const float x = inner.getX() + (float) (n.start / L) * inner.getWidth();
                const float y = inner.getBottom() - (float) (n.pitch - 24) / 84.0f * inner.getHeight();
                g.fillRect (x, y, juce::jmax (1.0f, (float) (n.length / L) * inner.getWidth()), 1.5f);
            }
    }
    if (dropAt >= 0 && dragFrom >= 0)
    {
        const float x = dropAt < (int) rs.size() ? rs[(size_t) dropAt].getX() : rs.back().getRight();
        g.setColour (th.accent);
        g.fillRect (x - 2, 4.0f, 4.0f, (float) getHeight() - 8);
    }
}

void BlockStrip::mouseDown (const juce::MouseEvent& e)
{
    selected = indexAt (e.position);
    dragFrom = selected;
    dropAt = -1;
    if (e.mods.isPopupMenu() && selected >= 0 && onBlockMenu) { dragFrom = -1; onBlockMenu (selected); }
    repaint();
    if (onChanged) onChanged();
}

void BlockStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (dragFrom < 0 || e.getDistanceFromDragStart() < 8) return;
    auto rs = blockRects();
    dropAt = (int) rs.size();
    for (size_t i = 0; i < rs.size(); ++i) if (e.position.x < rs[i].getCentreX()) { dropAt = (int) i; break; }
    repaint();
}

void BlockStrip::mouseUp (const juce::MouseEvent&)
{
    if (dragFrom >= 0 && dropAt >= 0 && dropAt != dragFrom && dropAt != dragFrom + 1)
    {
        auto b = pattern.blocks[(size_t) dragFrom];
        pattern.blocks.erase (pattern.blocks.begin() + dragFrom);
        const int to = dropAt > dragFrom ? dropAt - 1 : dropAt;
        pattern.blocks.insert (pattern.blocks.begin() + to, b);
        selected = to;
        if (onChanged) onChanged();
    }
    dragFrom = dropAt = -1;
    repaint();
}

//==============================================================================
PatternTab::PatternTab (DungeonRogueProcessor& p) : proc (p), strip (p, pattern), chords (p)
{
    pattern = proc.getPattern();
    library.setModel (this);
    library.setRowHeight (40);
    addAndMakeVisible (library);
    for (auto* c : std::initializer_list<juce::Component*> { &saveCurrent, &refreshBtn, &addBtn, &openBtn, &strip, &play, &build, &randomLoops, &blockCount,
                                                             &removeBtn, &repMinus, &repPlus, &dupBtn, &varBtn, &clearBtn, &savePat, &loadPat, &expMidi, &expAudio, &nameEdit, &chords })
        addAndMakeVisible (c);
    build.setPips (6); build.setLabel ("Build");
    randomLoops.setPips (4); randomLoops.setLabel ("Loops");
    for (int n : { 3, 4, 6, 8, 12 }) blockCount.addItem (juce::String (n) + " blocks", n);
    blockCount.setSelectedId (6, juce::dontSendNotification);
    blockCount.setTooltip ("Number of blocks the pattern dice builds");
    nameEdit.setText (pattern.name, false);
    nameEdit.onTextChange = [this] { pattern.name = nameEdit.getText().toStdString(); proc.setPattern (pattern); };

    chords.customChords = [this]
    {
        std::vector<std::pair<juce::String, juce::String>> out;
        for (auto& b : pattern.blocks)
        {
            const auto l = blockLoop (b);
            const auto ks = l.ks();
            for (int r = 0; r < juce::jmax (1, b.repeats); ++r)
                for (auto& c : l.progression) out.push_back ({ ks.roman (c), ks.chordName (c) });
        }
        if (out.size() > 32) out.resize (32);
        return out;
    };
    chords.setTooltip ("Chord progression across the whole pattern");

    saveCurrent.onClick = [this] { saveCurrentLoopToLibrary(); };
    refreshBtn.onClick = [this] { refreshLibrary(); };
    addBtn.onClick = [this]
    {
        const int r = library.getSelectedRow();
        Loop l;
        if (r >= 0 && r < libraryFiles.size() && loopFromJson (libraryFiles[r].loadFileAsString().toStdString(), l)) addBlock (l);
    };
    openBtn.onClick = [this]
    {
        if (strip.selected >= 0 && strip.selected < (int) pattern.blocks.size()) { if (onOpenLoop) onOpenLoop (blockLoop (pattern.blocks[(size_t) strip.selected])); return; }
        const int r = library.getSelectedRow();
        Loop l;
        if (r >= 0 && loopFromJson (libraryFiles[r].loadFileAsString().toStdString(), l) && onOpenLoop) onOpenLoop (l);
    };
    play.onClick = [this]
    {
        if (proc.isPatternMode() && proc.isPlaying()) proc.stopPattern();
        else if (! pattern.blocks.empty()) proc.playPattern (pattern);
    };
    build.onClick = [this]
    {
        auto lib = libraryLoops();
        if (lib.empty()) { status = "Save some loops to the library first (the button at the top left)."; if (onStatus) onStatus(); return; }
        const auto& cur = proc.getLoop();
        pattern = pattern::build (lib, cur.key, cur.scale, (uint32_t) juce::Random::getSystemRandom().nextInt(), blockCount.getSelectedId());
        nameEdit.setText (pattern.name, false);
        changed();
    };
    randomLoops.onClick = [this]
    {
        auto lib = libraryLoops();
        if (lib.empty()) return;
        const auto& cur = proc.getLoop();
        pattern::randomizeLoops (pattern, lib, cur.key, cur.scale, (uint32_t) juce::Random::getSystemRandom().nextInt());
        changed();
    };
    strip.onChanged = [this] { proc.setPattern (pattern); repaint(); };
    strip.onBlockMenu = [this] (int i) { showBlockMenu (i); };
    removeBtn.onClick = [this] { if (strip.selected >= 0 && strip.selected < (int) pattern.blocks.size()) { pattern.blocks.erase (pattern.blocks.begin() + strip.selected); strip.selected = -1; changed(); } };
    repMinus.onClick = [this] { if (strip.selected >= 0 && strip.selected < (int) pattern.blocks.size()) { auto& r = pattern.blocks[(size_t) strip.selected].repeats; r = juce::jmax (1, r - 1); changed(); } };
    repPlus.onClick = [this] { if (strip.selected >= 0 && strip.selected < (int) pattern.blocks.size()) { auto& r = pattern.blocks[(size_t) strip.selected].repeats; r = juce::jmin (8, r + 1); changed(); } };
    dupBtn.onClick = [this] { if (strip.selected >= 0 && strip.selected < (int) pattern.blocks.size()) { pattern.blocks.insert (pattern.blocks.begin() + strip.selected + 1, pattern.blocks[(size_t) strip.selected]); changed(); } };
    varBtn.onClick = [this]
    {
        if (strip.selected < 0 || strip.selected >= (int) pattern.blocks.size()) return;
        auto v = gen::variation (blockLoop (pattern.blocks[(size_t) strip.selected]), (uint32_t) juce::Random::getSystemRandom().nextInt());
        PatternBlock b; b.loopName = v.name; b.loopJson = loopToJson (v, false); b.repeats = 1;
        pattern.blocks.insert (pattern.blocks.begin() + strip.selected + 1, b);
        changed();
    };
    varBtn.setTooltip ("Insert an A' variation of the selected block");
    clearBtn.onClick = [this] { pattern.blocks.clear(); strip.selected = -1; changed(); };
    savePat.onClick = [this]
    {
        auto initial = drui::userDir ("Patterns").getChildFile (juce::File::createLegalFileName (juce::String (pattern.name)) + ".drpat");
        drexport::chooseFile ("Save pattern", initial, "*.drpat", true, [this] (juce::File f)
        {
            f.withFileExtension ("drpat").replaceWithText (patternToJson (pattern));
            status = "Saved " + f.getFileName(); if (onStatus) onStatus();
        });
    };
    loadPat.onClick = [this]
    {
        drexport::chooseFile ("Load pattern", drui::userDir ("Patterns"), "*.drpat", false, [this] (juce::File f)
        {
            Pattern p;
            if (patternFromJson (f.loadFileAsString().toStdString(), p)) { pattern = p; nameEdit.setText (pattern.name, false); strip.selected = -1; changed(); }
        });
    };
    expMidi.onClick = [this] { if (! pattern.blocks.empty()) drexport::exportPatternMidi (pattern); };
    expAudio.onClick = [this] { if (! pattern.blocks.empty()) drexport::exportPatternAudio (pattern); };
    expAudio.setTooltip ("Renders the pattern with the built-in Dungeon Synth patches");
    refreshLibrary();
}

void PatternTab::changed()
{
    proc.setPattern (pattern);
    if (proc.isPatternMode() && proc.isPlaying()) proc.playPattern (pattern);
    repaint();
    strip.repaint();
    chords.repaint();
}

void PatternTab::refresh()
{
    play.setIcon (proc.isPatternMode() && proc.isPlaying() ? drui::icons::Stop : drui::icons::Play);
    play.setToggleState (proc.isPatternMode() && proc.isPlaying(), juce::dontSendNotification);
    strip.repaint();
}

void PatternTab::refreshLibrary()
{
    libraryFiles = drui::userDir ("Loops").findChildFiles (juce::File::findFiles, false, "*.drloop");
    libraryFiles.sort();
    libraryInfo.clear();
    for (auto& f : libraryFiles)
    {
        Loop l;
        if (loopFromJson (f.loadFileAsString().toStdString(), l))
            libraryInfo.add (juce::String (pcName (l.key)) + " " + scales()[(size_t) l.scale].name + " | " + juce::String (l.bpm, 0) + " bpm | " + juce::String (l.mood));
        else libraryInfo.add ("(unreadable)");
    }
    library.updateContent();
    library.repaint();
}

std::vector<Loop> PatternTab::libraryLoops() const
{
    std::vector<Loop> out;
    for (auto& f : libraryFiles)
    {
        Loop l;
        if (loopFromJson (f.loadFileAsString().toStdString(), l)) out.push_back (l);
    }
    return out;
}

void PatternTab::saveCurrentLoopToLibrary()
{
    proc.captureTrackPluginStates();
    const auto& l = proc.getLoop();
    auto f = drui::userDir ("Loops").getChildFile (juce::File::createLegalFileName (juce::String (l.name)) + ".drloop");
    for (int tries = 0; tries < 30 && f.existsAsFile(); ++tries)   // a fresh mood name instead of "Name2"
        f = drui::userDir ("Loops").getChildFile (juce::File::createLegalFileName (juce::String (gen::loopName (l.mood, (uint32_t) juce::Random::getSystemRandom().nextInt()))) + ".drloop");
    if (f.existsAsFile()) f = f.getNonexistentSibling (false);
    proc.getLoop().name = f.getFileNameWithoutExtension().toStdString();
    f.replaceWithText (loopToJson (l));
    status = "Saved to library: " + f.getFileName();
    refreshLibrary();
    if (onStatus) onStatus();
}

void PatternTab::addBlock (const Loop& src)
{
    const auto& cur = proc.getLoop();
    Loop l = pattern::conform (src, cur.key, cur.scale);
    PatternBlock b;
    b.loopName = l.name;
    b.loopJson = loopToJson (l, false);
    b.repeats = 1;
    pattern.blocks.push_back (b);
    strip.selected = (int) pattern.blocks.size() - 1;
    changed();
}

void PatternTab::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel)
{
    auto& th = drui::theme();
    if (sel) { g.setColour (th.accent.withAlpha (0.3f)); g.fillRect (0, 0, w, h); }
    if (row < 0 || row >= libraryFiles.size()) return;
    g.setColour (th.text);
    g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
    g.drawText (libraryFiles[row].getFileNameWithoutExtension(), 8, 2, w - 10, 20, juce::Justification::centredLeft, true);
    g.setColour (th.textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText (libraryInfo[row], 8, 20, w - 10, 16, juce::Justification::centredLeft, true);
}

void PatternTab::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    Loop l;
    if (row >= 0 && row < libraryFiles.size() && loopFromJson (libraryFiles[row].loadFileAsString().toStdString(), l)) addBlock (l);
}

void PatternTab::showBlockMenu (int i)
{
    juce::PopupMenu m, reps;
    for (int r = 1; r <= 8; ++r) reps.addItem (100 + r, juce::String (r) + "x", true, pattern.blocks[(size_t) i].repeats == r);
    m.addSubMenu ("Repeats", reps);
    m.addItem (1, "Duplicate");
    m.addItem (2, "Insert variation (A')");
    m.addItem (3, "Open in Loop editor");
    m.addItem (4, "Remove");
    m.showMenuAsync ({}, [this, i] (int r)
    {
        if (i >= (int) pattern.blocks.size()) return;
        if (r > 100) { pattern.blocks[(size_t) i].repeats = r - 100; changed(); }
        else if (r == 1) { strip.selected = i; dupBtn.triggerClick(); }
        else if (r == 2) { strip.selected = i; varBtn.triggerClick(); }
        else if (r == 3) { if (onOpenLoop) onOpenLoop (blockLoop (pattern.blocks[(size_t) i])); }
        else if (r == 4) { strip.selected = i; removeBtn.triggerClick(); }
    });
}

void PatternTab::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    g.setColour (th.panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 10.0f);
    g.setColour (th.accent);
    g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
    g.drawText ("LOOP LIBRARY", 16, 10, 300, 22, juce::Justification::centredLeft);
    g.drawText ("PATTERN", 340, 10, 200, 22, juce::Justification::centredLeft);
    g.setColour (th.textDim);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText (juce::String (pattern.blocks.size()) + " blocks  |  " + juce::String (pattern::lengthSeconds (pattern), 1) + " s  |  drag blocks to reorder, right-click for options",
                420, 10, 600, 22, juce::Justification::centredLeft);
}

void PatternTab::resized()
{
    auto r = getLocalBounds().reduced (14);
    r.removeFromTop (26);
    auto left = r.removeFromLeft (310);
    r.removeFromLeft (14);
    saveCurrent.setBounds (left.removeFromTop (30));
    left.removeFromTop (6);
    auto lb = left.removeFromBottom (30);
    refreshBtn.setBounds (lb.removeFromLeft (80)); lb.removeFromLeft (4);
    addBtn.setBounds (lb.removeFromLeft (110)); lb.removeFromLeft (4);
    openBtn.setBounds (lb);
    left.removeFromBottom (6);
    library.setBounds (left);

    auto top = r.removeFromTop (34);
    play.setBounds (top.removeFromLeft (50)); top.removeFromLeft (8);
    build.setBounds (top.removeFromLeft (90)); top.removeFromLeft (4);
    blockCount.setBounds (top.removeFromLeft (100)); top.removeFromLeft (4);
    randomLoops.setBounds (top.removeFromLeft (90)); top.removeFromLeft (12);
    nameEdit.setBounds (top.removeFromLeft (juce::jmin (200, juce::jmax (80, top.getWidth() - 4 * 128)))); top.removeFromLeft (8);
    for (auto* b : { &expAudio, &expMidi, &loadPat, &savePat }) { b->setBounds (top.removeFromRight (juce::jmin (124, juce::jmax (110, top.getWidth() / 5)))); top.removeFromRight (4); }
    r.removeFromTop (8);
    auto bottom = r.removeFromBottom (30);
    for (auto* b : { &removeBtn, &repMinus, &repPlus, &dupBtn, &varBtn, &clearBtn })
    {
        b->setBounds (bottom.removeFromLeft (b == &repMinus || b == &repPlus ? 34 : 96));
        bottom.removeFromLeft (4);
    }
    r.removeFromBottom (8);
    chords.setBounds (r.removeFromBottom (54));
    r.removeFromBottom (8);
    strip.setBounds (r);
}
