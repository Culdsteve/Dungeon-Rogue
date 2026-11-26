#include <map>
#include "TrackComponent.h"
#include "MidiFile.h"
#include "Serialization.h"
#include "Mixer.h"

using namespace dr;

MidiDragHandle::MidiDragHandle (std::function<juce::File()> f, const juce::String& l) : makeFile (std::move (f)), label (l)
{
    setTooltip ("Drag MIDI into your DAW or a folder");
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void MidiDragHandle::paint (juce::Graphics& g)
{
    auto& t = drui::theme();
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (t.panelAlt);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (t.accent.withAlpha (0.7f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    auto ir = r.reduced (3.0f);
    if (label.isNotEmpty())
    {
        drui::icons::draw (g, drui::icons::Drag, ir.removeFromLeft (ir.getHeight()), t.accent);
        g.setColour (t.text);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText (label, ir, juce::Justification::centred);
    }
    else drui::icons::draw (g, drui::icons::Drag, ir, t.accent);
}

void MidiDragHandle::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 5) return;
    dragging = true;
    auto f = makeFile();
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
    else dragging = false;
}

void MidiDragHandle::mouseUp (const juce::MouseEvent&) { dragging = false; }

//==============================================================================
static const std::vector<std::pair<const char*, double>>& noteLengths()
{
    static const std::vector<std::pair<const char*, double>> l = {
        { "Whole", 4.0 }, { "Half", 2.0 }, { "Dotted Quarter", 1.5 }, { "Quarter", 1.0 }, { "Dotted 8th", 0.75 },
        { "8th", 0.5 }, { "Triplet 8th", 1.0 / 3.0 }, { "16th", 0.25 },
    };
    return l;
}

TrackComponent::TrackComponent (DungeonRogueProcessor& p, EditSettings& s, int i)
    : proc (p), settings (s), index (i),
      drag ([this]
      {
          auto& l = proc.getLoop();
          if (index >= (int) l.tracks.size()) return juce::File();
          auto f = drui::userDir ("Temp").getChildFile (juce::File::createLegalFileName (juce::String (l.name) + " - " + juce::String (l.tracks[(size_t) index].name)) + ".mid");
          writeMidiFile (f.getFullPathName().toStdString(), l, index);
          return f;
      }),
      roll (p, s, i)
{
    name.setEditable (false, true);
    name.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
    name.onTextChange = [this] { edit ([this] (Loop&, Track& t) { t.name = name.getText().toStdString(); }); };
    name.setTooltip ("Double-click to rename");
    addAndMakeVisible (name);

    for (auto r : allRoles()) role.addItem (roleName (r), (int) r + 1);
    role.setTooltip ("Track role: decides which presets it uses");
    role.onChange = [this]
    {
        const auto r = (Role) (role.getSelectedId() - 1);
        if (auto* t = track(); t != nullptr && t->role != r)
            edit ([r] (Loop& l, Track& t)
            {
                t.role = r;
                t.name = roleName (r);
                if (auto* sp = findFactoryPatch (defaultPatchFor (r, l.mood))) t.patch = *sp;
                t.mix.eq = eqPresetForRole (r);
                t.mix.comp = compPresetForRole (r);
                gen::randomPresetForTrack (l, t, (uint32_t) juce::Random::getSystemRandom().nextInt());
            });
    };
    addAndMakeVisible (role);

    mute.setClickingTogglesState (true);
    solo.setClickingTogglesState (true);
    mute.setTooltip ("Mute"); solo.setTooltip ("Solo");
    mute.onClick = [this] { edit ([this] (Loop&, Track& t) { t.mute = mute.getToggleState(); }); };
    solo.onClick = [this] { edit ([this] (Loop&, Track& t) { t.solo = solo.getToggleState(); }); };
    lock.onClick = [this] { edit ([this] (Loop&, Track& t) { t.locked = lock.getToggleState(); }); };
    remove.onClick = [this]
    {
        if (proc.getLoop().tracks.size() <= 1) return;
        const int idx = index;
        juce::MessageManager::callAsync ([&pr = proc, idx] { pr.removeTrack (idx); });
    };
    for (auto* c : std::initializer_list<juce::Component*> { &mute, &solo, &lock, &remove }) addAndMakeVisible (c);

    preset.setTooltip ("Preset for this track's role");
    preset.onChange = [this]
    {
        const int id = preset.getSelectedId();
        if (id <= 0 || id > (int) presetIds.size()) return;
        const auto nameStr = presetIds[(size_t) id - 1];
        if (auto* t = track(); t != nullptr && t->preset != nameStr)
            edit ([nameStr] (Loop& l, Track& t) { t.range = 1; t.density = 0.5; gen::generateTrack (l, t, nameStr, t.seed); });
    };
    addAndMakeVisible (preset);
    presetDice.onClick = [this] { edit ([] (Loop& l, Track& t) { t.range = 1; t.density = 0.5; gen::randomPresetForTrack (l, t, (uint32_t) juce::Random::getSystemRandom().nextInt()); }); };
    reroll.setPips (3);
    reroll.setLabel (juce::String::fromUTF8 ("\xe2\x89\x88"));
    reroll.onClick = [this] { edit ([] (Loop& l, Track& t) { gen::reroll (l, t, (uint32_t) juce::Random::getSystemRandom().nextInt()); }); };
    addAndMakeVisible (presetDice);
    addAndMakeVisible (reroll);

    rhythm.addItem ("Rhythm...", 1000);
    for (auto& r : PresetLibrary::get().rhythms) { rhythmIds.push_back (r.name); rhythm.addItem (r.name, (int) rhythmIds.size()); }
    rhythm.setTooltip ("Apply a rhythm preset to this track's notes");
    rhythm.onChange = [this]
    {
        const int id = rhythm.getSelectedId();
        if (id <= 0 || id > (int) rhythmIds.size()) return;
        const auto rn = rhythmIds[(size_t) id - 1];
        if (auto* t = track(); t != nullptr && t->rhythm != rn)
            if (auto* rp = PresetLibrary::get().findRhythm (rn))
                edit ([rp] (Loop& l, Track& t) { gen::applyRhythm (l, t, *rp); });
    };
    addAndMakeVisible (rhythm);
    rhythmDice.onClick = [this]
    {
        auto& lib = PresetLibrary::get();
        const auto& rp = lib.rhythms[(size_t) juce::Random::getSystemRandom().nextInt ((int) lib.rhythms.size())];
        edit ([&rp] (Loop& l, Track& t) { gen::applyRhythm (l, t, rp); });
    };
    addAndMakeVisible (rhythmDice);
    noteLen.onClick = [this] { showNoteLengthMenu(); };
    addAndMakeVisible (noteLen);

    instrument.setTooltip ("Instrument: built-in Dungeon Synth patch or a hosted VST3");
    instrument.onClick = [this] { showInstrumentMenu(); };
    addAndMakeVisible (instrument);
    pluginUi.onClick = [this]
    {
        if (proc.getTrackPlugin (index) != nullptr) { if (onOpenPluginEditor) onOpenPluginEditor (index); }
        else if (onEditPatch) onEditPatch (index);
    };
    addAndMakeVisible (pluginUi);

    volume.setSliderStyle (juce::Slider::LinearHorizontal);
    volume.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    volume.setRange (0.0, 1.41);
    volume.setSkewFactorFromMidPoint (0.5);
    volume.setDoubleClickReturnValue (true, 1.0);
    volume.setTooltip ("Track volume (double-click resets)");
    volume.onDragStart = [this] { proc.beginEdit(); };
    volume.onValueChange = [this] { if (auto* t = track()) { t->volume = (float) volume.getValue(); } };
    volume.onDragEnd = [this] { proc.endEdit(); };
    addAndMakeVisible (volume);
    pan.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    pan.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    pan.setRange (-1.0, 1.0);
    pan.setDoubleClickReturnValue (true, 0.0);
    pan.setTooltip ("Pan (double-click centres)");
    pan.onDragStart = [this] { proc.beginEdit(); };
    pan.onValueChange = [this] { if (auto* t = track()) t->pan = (float) pan.getValue(); };
    pan.onDragEnd = [this] { proc.endEdit(); };
    addAndMakeVisible (pan);
    addAndMakeVisible (drag);

    selectBox.setTooltip ("Select this track (knobs and buttons act on selected tracks)");
    selectBox.onClick = [this]
    {
        if (auto* t = track()) t->selected = selectBox.getToggleState();
        proc.activeTrack = index;
        if (onChanged) onChanged();
    };
    addAndMakeVisible (selectBox);
    clearBtn.onClick = [this] { edit ([] (Loop& l, Track& t) { gen::bakeTransforms (l, t); t.notes.clear(); t.preset.clear(); }); };
    chordBtn.onClick = [this] { showChordMenu(); };
    instDice.onClick = [this] { proc.randomizeTrackInstrument (index); };
    fxDice.onClick = [this] { edit ([] (Loop&, Track& t) { gen::randomFx (t, (uint32_t) juce::Random::getSystemRandom().nextInt()); }); };
    for (auto* c : std::initializer_list<juce::Component*> { &clearBtn, &chordBtn, &instDice, &fxDice, &meter }) addAndMakeVisible (c);
    meter.setTooltip ("Channel level (post fader)");
    for (int k = 0; k < 5; ++k)
    {
        auto* sl = fxKnobs.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox));
        sl->setRange (0.0, 1.0);
        sl->setDoubleClickReturnValue (true, 0.0);
        sl->setPopupDisplayEnabled (true, true, nullptr);
        static const char* tips[] = { "Reverb", "Delay (dotted 8th ping-pong)", "Echo (dark tape echo)", "Unison (detuned doubling)", "Chorus" };
        sl->setTooltip (juce::String (tips[k]) + " amount - double-click resets");
        sl->onDragStart = [this] { proc.beginEdit(); };
        sl->onValueChange = [this, k, sl]
        {
            if (auto* t = track())
            {
                float* f[] = { &t->mix.fx.reverb, &t->mix.fx.delay, &t->mix.fx.echo, &t->mix.fx.unison, &t->mix.fx.chorus };
                *f[k] = (float) sl->getValue();
                proc.refreshPlayback();
            }
        };
        addAndMakeVisible (sl);
    }

    roll.onResizeRequest = [this] (float d) { if (onWheelResize) onWheelResize (index, d); };
    roll.onFocused = [this] { if (proc.activeTrack != index) { proc.activeTrack = index; if (onChanged) onChanged(); } };
    addAndMakeVisible (roll);
    refresh();
}

Track* TrackComponent::track()
{
    auto& l = proc.getLoop();
    return index >= 0 && index < (int) l.tracks.size() ? &l.tracks[(size_t) index] : nullptr;
}

void TrackComponent::edit (const std::function<void (Loop&, Track&)>& fn)
{
    if (track() == nullptr) return;
    proc.beginEdit();
    fn (proc.getLoop(), *track());
    proc.endEdit();
}

void TrackComponent::refresh()
{
    auto* t = track();
    if (t == nullptr) return;
    name.setText (t->name, juce::dontSendNotification);
    role.setSelectedId ((int) t->role + 1, juce::dontSendNotification);
    mute.setToggleState (t->mute, juce::dontSendNotification);
    solo.setToggleState (t->solo, juce::dontSendNotification);
    lock.setToggleState (t->locked, juce::dontSendNotification);
    volume.setValue (t->volume, juce::dontSendNotification);
    selectBox.setToggleState (proc.selectAll || t->selected, juce::dontSendNotification);
    const float fxv[] = { t->mix.fx.reverb, t->mix.fx.delay, t->mix.fx.echo, t->mix.fx.unison, t->mix.fx.chorus };
    for (int k = 0; k < fxKnobs.size(); ++k) fxKnobs[k]->setValue (fxv[k], juce::dontSendNotification);
    pan.setValue (t->pan, juce::dontSendNotification);

    // rebuild preset list for this role, grouped by complexity
    auto parts = PresetLibrary::get().partsFor (t->role);
    if (presetIds.size() != parts.size() || (! presetIds.empty() && PresetLibrary::get().findPart (presetIds[0])->role != t->role))
    {
        preset.clear (juce::dontSendNotification);
        presetIds.clear();
        static const char* groups[] = { "Simple", "Medium", "Complex" };
        for (int c = 0; c < 3; ++c)
        {
            bool heading = false;
            for (auto* p : parts)
                if (p->complexity == c)
                {
                    if (! heading) { preset.addSectionHeading (groups[c]); heading = true; }
                    presetIds.push_back (p->name);
                    preset.addItem (p->name, (int) presetIds.size());
                }
        }
    }
    int sel = 0;
    for (size_t k = 0; k < presetIds.size(); ++k) if (presetIds[k] == t->preset) sel = (int) k + 1;
    if (sel > 0) preset.setSelectedId (sel, juce::dontSendNotification);
    else preset.setText (t->preset.empty() ? juce::String ("(edited)") : juce::String (t->preset), juce::dontSendNotification);

    int rs = 1000;
    for (size_t k = 0; k < rhythmIds.size(); ++k) if (rhythmIds[k] == t->rhythm) rs = (int) k + 1;
    rhythm.setSelectedId (rs, juce::dontSendNotification);

    instrument.setButtonText (proc.describeInstrument (index));
    pluginUi.setTooltip (proc.getTrackPlugin (index) ? "Open the hosted plugin's editor" : "Edit this synth patch in the Synth tab");
    roll.setTrackIndex (index);
    roll.repaint();
    repaint();
}

void TrackComponent::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    auto* t = track();
    if (t == nullptr) return;
    const bool selected = proc.selectAll || t->selected;
    const bool active = proc.activeTrack == index;
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (th.panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (juce::Colour (t->colour));
    g.fillRoundedRectangle (r.withWidth (6.0f), 3.0f);
    g.setColour (th.textDim);
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    for (int k = 0; k < fxKnobs.size(); ++k)
        if (fxKnobs[k]->isVisible())
            g.drawText (fxNames[k], fxKnobs[k]->getBounds().translated (fxKnobs[k]->getWidth(), 0).withWidth (34), juce::Justification::centredLeft);
    if (selected)
    {
        g.setColour (active ? th.accent : th.accent.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 8.0f, active ? 2.5f : 1.5f);
    }
}

void TrackComponent::resized()
{
    auto r = getLocalBounds().reduced (6, 5);
    r.removeFromLeft (6);
    auto left = r.removeFromLeft (372);
    r.removeFromLeft (4);
    meter.setBounds (r.removeFromLeft (8).reduced (0, 2));
    r.removeFromLeft (4);
    roll.setBounds (r);

    const int h = 24, gap = 4;
    auto row = left.removeFromTop (h);
    selectBox.setBounds (row.removeFromLeft (22));
    remove.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    lock.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    solo.setBounds (row.removeFromRight (h));
    row.removeFromRight (2);
    mute.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    role.setBounds (row.removeFromRight (124));
    row.removeFromRight (gap);
    name.setBounds (row);

    left.removeFromTop (gap);
    row = left.removeFromTop (h);
    reroll.setBounds (row.removeFromRight (h + 18));
    row.removeFromRight (gap);
    presetDice.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    preset.setBounds (row);

    left.removeFromTop (gap);
    row = left.removeFromTop (h);
    drag.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    clearBtn.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    chordBtn.setBounds (row.removeFromRight (h));
    row.removeFromRight (2);
    noteLen.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    rhythmDice.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    rhythm.setBounds (row);

    const bool showRow4 = left.getHeight() >= h + gap;
    left.removeFromTop (gap);
    row = left.removeFromTop (h);
    pan.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    volume.setBounds (row.removeFromRight (80));
    row.removeFromRight (gap);
    pluginUi.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    instDice.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    instrument.setBounds (row);
    for (auto* c : std::initializer_list<juce::Component*> { &pan, &volume, &pluginUi, &instrument, &instDice }) c->setVisible (showRow4);

    const bool showFx = left.getHeight() >= h + gap;
    left.removeFromTop (gap);
    row = left.removeFromTop (h + 2);
    fxDice.setBounds (row.removeFromRight (h));
    row.removeFromRight (gap);
    const int each = row.getWidth() / 5;
    for (int k = 0; k < fxKnobs.size(); ++k)
    {
        auto cell = row.removeFromLeft (each);
        fxKnobs[k]->setBounds (cell.removeFromLeft (h + 2));
        fxKnobs[k]->setVisible (showFx);
    }
    fxDice.setVisible (showFx);
}

void TrackComponent::select (const juce::ModifierKeys& mods)
{
    auto& l = proc.getLoop();
    if (! (mods.isCommandDown() || mods.isShiftDown()))
        for (auto& t : l.tracks) t.selected = false;
    if (auto* t = track()) t->selected = mods.isCommandDown() ? ! t->selected : true;
    proc.activeTrack = index;
    if (onChanged) onChanged();
}

void TrackComponent::mouseDown (const juce::MouseEvent& e)
{
    select (e.mods);
}

void TrackComponent::showChordMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("Turn every note into a chord");
    for (int c = 0; c < gen::NumChordTypes; ++c) m.addItem (c + 1, gen::chordTypeName (c));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&chordBtn), [this] (int r)
    {
        if (r <= 0) return;
        const int type = r - 1;
        edit ([type] (Loop& l, Track& t) { gen::chordifyTrack (l, t, type); });
    });
}

void TrackComponent::updateMeter()
{
    if (auto* m = proc.trackMeter (index)) meter.setLevels (m->peak.load(), m->rms.load());
}

void LevelMeter::setLevels (float peak, float rms)
{
    const float p = dr::gainToDb (peak), r = dr::gainToDb (rms);
    peakDb = std::max (p, peakDb - 1.5f);
    rmsDb = std::max (r, rmsDb - 1.0f);
    if (p >= holdDb) { holdDb = p; holdCounter = 45; }
    else if (--holdCounter <= 0) holdDb = std::max (-100.0f, holdDb - 0.8f);
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (th.panelAlt.darker (0.4f));
    g.fillRoundedRectangle (r, 2.0f);
    auto norm = [] (float db) { return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f); };   // -60 .. +6 dB
    auto colourFor = [&th] (float db) { return db > -1.0f ? th.danger : db > -6.0f ? juce::Colour (0xffffb84d) : db > -12.0f ? th.accent : juce::Colour (0xff6fdc8c); };
    auto bar = [&] (float db, float alpha)
    {
        const float f = norm (db);
        if (horizontal) g.fillRect (r.withWidth (r.getWidth() * f));
        else g.fillRect (r.withTop (r.getBottom() - r.getHeight() * f));
        juce::ignoreUnused (alpha);
    };
    g.setColour (colourFor (rmsDb).withAlpha (0.5f)); bar (peakDb, 0.5f);
    g.setColour (colourFor (rmsDb)); bar (rmsDb, 1.0f);
    // hold line + target zone marks (-12 / -6 dB)
    g.setColour (colourFor (holdDb));
    const float hf = norm (holdDb);
    if (horizontal) g.fillRect (r.getX() + r.getWidth() * hf - 1, r.getY(), 2.0f, r.getHeight());
    else g.fillRect (r.getX(), r.getBottom() - r.getHeight() * hf - 1, r.getWidth(), 2.0f);
    g.setColour (th.text.withAlpha (0.35f));
    for (float mark : { -12.0f, -6.0f, 0.0f })
    {
        const float f = norm (mark);
        if (horizontal) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * f), r.getY(), r.getBottom());
        else g.drawHorizontalLine ((int) (r.getBottom() - r.getHeight() * f), r.getX(), r.getRight());
    }
}

void TrackComponent::showNoteLengthMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("Set every note to");
    int id = 1;
    for (auto& nl : noteLengths()) m.addItem (id++, nl.first);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&noteLen), [this] (int r)
    {
        if (r <= 0) return;
        const double len = noteLengths()[(size_t) r - 1].second;
        edit ([len] (Loop& l, Track& t) { gen::setNoteLengths (l, t, len); });
    });
}

void TrackComponent::showInstrumentMenu()
{
    juce::PopupMenu m, synthMenu, pluginMenu, userMenu;
    std::map<std::string, juce::PopupMenu> cats;
    const auto& fp = factoryPatches();
    for (size_t i = 0; i < fp.size(); ++i) cats[fp[i].category].addItem (1000 + (int) i, fp[i].name);
    for (auto& [c, menu] : cats) synthMenu.addSubMenu (c, menu);
    auto userFiles = drui::userDir ("Patches").findChildFiles (juce::File::findFiles, false, "*.drpatch");
    userFiles.sort();
    for (int i = 0; i < userFiles.size(); ++i) userMenu.addItem (3000 + i, userFiles[i].getFileNameWithoutExtension());
    if (userFiles.isEmpty()) userMenu.addItem (-1, "(no saved patches yet)", false);
    synthMenu.addSubMenu ("My Patches", userMenu);
    m.addSectionHeader ("Built-in Dungeon Synth");
    m.addSubMenu ("Synth Patches", synthMenu);
    m.addItem (2, "Edit patch in Synth tab");
    m.addSeparator();
    m.addSectionHeader ("VST3 Instruments");
    auto types = proc.knownPlugins.getTypes();
    std::sort (types.begin(), types.end(), [] (auto& a, auto& b) { return a.isInstrument != b.isInstrument ? a.isInstrument : a.name.compareIgnoreCase (b.name) < 0; });
    juce::PopupMenu fx;
    for (int i = 0; i < types.size(); ++i)
        (types[i].isInstrument ? pluginMenu : fx).addItem (5000 + i, types[i].name + "  (" + types[i].manufacturerName + ")");
    if (types.isEmpty()) pluginMenu.addItem (-1, "(none scanned: add VST3 folders in Settings)", false);
    if (fx.getNumItems() > 0) pluginMenu.addSubMenu ("Other plugins", fx);
    m.addSubMenu ("Load VST3", pluginMenu);
    m.addItem (3, "Open plugin editor", proc.getTrackPlugin (index) != nullptr);
    m.addItem (4, "Remove plugin (use built-in synth)", proc.getTrackPlugin (index) != nullptr);
    m.addItem (5, "Scan / VST3 folders...");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&instrument), [this, types, userFiles] (int r)
    {
        if (r <= 0) return;
        if (r == 2) { if (onEditPatch) onEditPatch (index); return; }
        if (r == 3) { if (onOpenPluginEditor) onOpenPluginEditor (index); return; }
        if (r == 4) { proc.clearPluginForTrack (index); return; }
        if (r == 5) { if (onShowSettings) onShowSettings(); return; }
        if (r >= 5000)
        {
            juce::String err;
            if (! proc.loadPluginForTrack (index, types[r - 5000], err))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Could not load plugin", err);
            else if (onOpenPluginEditor) onOpenPluginEditor (index);
            return;
        }
        SynthPatch p;
        if (r >= 3000) { if (! patchFromJson (userFiles[r - 3000].loadFileAsString().toStdString(), p)) return; }
        else p = factoryPatches()[(size_t) r - 1000];
        edit ([p] (Loop&, Track& t) { t.patch = p; t.pluginDesc.clear(); t.pluginState.clear(); });
    });
}
