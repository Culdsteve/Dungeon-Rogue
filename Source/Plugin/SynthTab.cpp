#include <map>
#include "SynthTab.h"
#include "ExportUtils.h"

using namespace dr;

SynthTab::SynthTab (DungeonRogueProcessor& p)
    : proc (p), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    using P = SynthPatch;
    fparams = {
        { "OSCILLATORS", "Osc2 Mix", &P::mix2, 0, 1, 0.5f, 0.5f }, { "OSCILLATORS", "Osc2 Semi", &P::semi2, -24, 24, 0, 0 },
        { "OSCILLATORS", "Osc2 Fine", &P::cents2, -50, 50, 7, 0 }, { "OSCILLATORS", "Pulse W", &P::pulseWidth, 0.05f, 0.95f, 0.5f, 0.5f },
        { "OSCILLATORS", "PWM", &P::pwm, 0, 1, 0, 0.5f }, { "OSCILLATORS", "Spread", &P::spread, 0, 50, 12, 0 },
        { "OSCILLATORS", "Noise", &P::noise, 0, 0.5f, 0, 0.1f }, { "OSCILLATORS", "FM Amt", &P::fmIndex, 0, 5, 0, 1 },
        { "OSCILLATORS", "FM Ratio", &P::fmRatio, 0.5f, 8, 2, 2 },
        { "FILTER", "Cutoff", &P::cutoff, 40, 16000, 2400, 1200 }, { "FILTER", "Reso", &P::resonance, 0, 1, 0.15f, 0.5f },
        { "FILTER", "Drive", &P::drive, 0, 1, 0, 0.5f }, { "FILTER", "Env Amt", &P::filterEnv, -4, 4, 0, 0 }, { "FILTER", "Keytrack", &P::keytrack, 0, 1, 0.5f, 0.5f },
        { "FILTER ENV", "Attack", &P::fA, 0.001f, 6, 0.3f, 0.5f }, { "FILTER ENV", "Decay", &P::fD, 0.01f, 8, 1, 1 },
        { "FILTER ENV", "Sustain", &P::fS, 0, 1, 0.5f, 0.5f }, { "FILTER ENV", "Release", &P::fR, 0.01f, 10, 1.5f, 1.5f },
        { "AMP ENV", "Attack", &P::aA, 0.001f, 6, 0.6f, 0.5f }, { "AMP ENV", "Decay", &P::aD, 0.01f, 8, 1, 1 },
        { "AMP ENV", "Sustain", &P::aS, 0, 1, 0.8f, 0.5f }, { "AMP ENV", "Release", &P::aR, 0.01f, 10, 2, 1.5f },
        { "MOTION", "LFO Rate", &P::lfoRate, 0.01f, 12, 0.25f, 1 }, { "MOTION", "Vibrato", &P::lfoPitch, 0, 50, 0, 10 },
        { "MOTION", "LFO>Filt", &P::lfoCutoff, 0, 3, 0, 0.7f }, { "MOTION", "Tremolo", &P::lfoAmp, 0, 1, 0, 0.5f },
        { "MOTION", "Pitch Env", &P::pitchEnv, -24, 24, 0, 0 }, { "MOTION", "P.Decay", &P::pitchDecay, 0.005f, 1, 0.08f, 0.1f },
        { "MOTION", "Glide", &P::glide, 0, 1, 0, 0.2f },
        { "CHARACTER", "Wow", &P::wow, 0, 1, 0.15f, 0.5f }, { "CHARACTER", "Bits", &P::crushBits, 4, 16, 16, 10 },
        { "CHARACTER", "Downsamp", &P::crushRate, 1, 16, 1, 4 }, { "CHARACTER", "Hiss", &P::hiss, 0, 1, 0, 0.3f },
        { "FX", "Chorus", &P::chorus, 0, 1, 0.2f, 0.5f }, { "FX", "Delay", &P::delayMix, 0, 1, 0, 0.5f },
        { "FX", "Dly Beats", &P::delayBeats, 0.125f, 2, 0.75f, 0.75f }, { "FX", "Feedback", &P::delayFeedback, 0, 0.95f, 0.35f, 0.5f },
        { "FX", "Reverb", &P::reverbMix, 0, 1, 0.35f, 0.5f }, { "FX", "Size", &P::reverbSize, 0, 1, 0.88f, 0.5f },
        { "FX", "Damp", &P::reverbDamp, 0, 1, 0.45f, 0.5f }, { "FX", "Width", &P::width, 0, 2, 1, 1 }, { "FX", "Gain", &P::gain, 0, 1.5f, 0.7f, 0.7f },
    };
    juce::StringArray waves;
    for (int w = 0; w < (int) Wave::Count; ++w) waves.add (waveName ((Wave) w));
    cparams = {
        { "OSCILLATORS", "Osc 1", &P::wave1, waves }, { "OSCILLATORS", "Osc 2", &P::wave2, waves },
        { "OSCILLATORS", "Unison", &P::unison, { "1", "2", "3", "4" } }, { "OSCILLATORS", "Choir Vowel", &P::vowel, { "Ah", "Oh", "Oo", "Eh", "Ee" } },
        { "FILTER", "Filter Type", &P::filterType, { "LP 12", "LP 24", "Band Pass", "High Pass" } },
    };
    for (auto& f : fparams) if (! groups.contains (f.group)) groups.add (f.group);

    for (auto& f : fparams)
    {
        auto* k = knobs.add (new drui::Knob (f.name, f.min, f.max, f.def));
        if (f.skewMid > f.min && f.skewMid < f.max) k->slider.setSkewFactorFromMidPoint (f.skewMid);
        auto* fp = &f;
        k->onDragStart = [this] { proc.beginEdit(); };
        k->onChange = [this, fp] (double v)
        {
            if (auto* pt = patch()) { pt->*(fp->ptr) = (float) v; proc.setTrackPatch (target, *pt); }
        };
        addAndMakeVisible (k);
    }
    for (auto& c : cparams)
    {
        auto* cb = combos.add (new juce::ComboBox());
        cb->addItemList (c.choices, 1);
        auto* cp = &c;
        cb->onChange = [this, cp, cb]
        {
            if (auto* pt = patch())
            {
                const int v = cb->getSelectedItemIndex() + (cp->ptr == &SynthPatch::unison ? 1 : 0);
                if (pt->*(cp->ptr) == v) return;
                proc.beginEdit();
                pt->*(cp->ptr) = v;
                proc.setTrackPatch (target, *pt);
            }
        };
        addAndMakeVisible (cb);
        auto* l = comboLabels.add (new juce::Label ({}, juce::String (c.name).toUpperCase()));
        l->setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        l->setColour (juce::Label::textColourId, drui::theme().textDim);
        addAndMakeVisible (l);
    }

    trackSel.setTooltip ("Which track's synth patch you're editing");
    trackSel.onChange = [this] { target = trackSel.getSelectedId() - 1; proc.auditionTrack = target; loadControls(); };
    patchSel.setTooltip ("Factory and saved patches");
    patchSel.onChange = [this]
    {
        const int id = patchSel.getSelectedId();
        if (id >= 1000 && id < 1000 + (int) factoryPatches().size()) applyPatch (factoryPatches()[(size_t) id - 1000], true);
        else if (id >= 3000 && id - 3000 < userPatches.size())
        {
            SynthPatch sp;
            if (patchFromJson (userPatches[id - 3000].loadFileAsString().toStdString(), sp)) applyPatch (sp, true);
        }
    };
    nameEdit.setTooltip ("Patch name");
    nameEdit.onReturnKey = [this] { if (auto* pt = patch()) { pt->name = nameEdit.getText().toStdString(); proc.setTrackPatch (target, *pt); } };
    nameEdit.onFocusLost = nameEdit.onReturnKey;
    init.onClick = [this] { SynthPatch sp; applyPatch (sp, true); };
    dice.setPips (5);
    dice.onClick = [this] { applyPatch (randomPatch ((uint32_t) juce::Random::getSystemRandom().nextInt()), true); };
    save.onClick = [this]
    {
        auto* pt = patch();
        if (pt == nullptr) return;
        pt->name = nameEdit.getText().toStdString();
        auto initial = drui::userDir ("Patches").getChildFile (juce::File::createLegalFileName (juce::String (pt->name)) + ".drpatch");
        const SynthPatch copy = *pt;
        drexport::chooseFile ("Save patch", initial, "*.drpatch", true, [this, copy] (juce::File f)
        {
            f.withFileExtension ("drpatch").replaceWithText (patchToJson (copy));
            refresh();
        });
    };
    load.onClick = [this]
    {
        drexport::chooseFile ("Load patch", drui::userDir ("Patches"), "*.drpatch", false, [this] (juce::File f)
        {
            SynthPatch sp;
            if (patchFromJson (f.loadFileAsString().toStdString(), sp)) applyPatch (sp, true);
        });
    };
    applyAll.setTooltip ("Copy this patch to every track that uses the built-in synth");
    applyAll.onClick = [this]
    {
        auto* pt = patch();
        if (pt == nullptr) return;
        const SynthPatch copy = *pt;
        proc.beginEdit();
        for (auto& t : proc.getLoop().tracks) if (t.pluginDesc.empty()) t.patch = copy;
        proc.endEdit();
    };
    for (auto* c : std::initializer_list<juce::Component*> { &trackSel, &patchSel, &nameEdit, &init, &save, &load, &dice, &applyAll, &keyboard })
        addAndMakeVisible (c);
    keyboard.setAvailableRange (24, 96);
    keyboard.setLowestVisibleKey (36);
    keyboard.setKeyWidth (22.0f);
    refresh();
}

SynthTab::~SynthTab() { proc.auditionTrack = -1; }

void SynthTab::visibilityChanged()
{
    proc.auditionTrack = isVisible() ? target : -1;
    if (isVisible()) refresh();
}

SynthPatch* SynthTab::patch()
{
    auto& l = proc.getLoop();
    return target >= 0 && target < (int) l.tracks.size() ? &l.tracks[(size_t) target].patch : nullptr;
}

void SynthTab::setTargetTrack (int index)
{
    target = index;
    proc.auditionTrack = isVisible() ? target : -1;
    refresh();
}

void SynthTab::applyPatch (const SynthPatch& p, bool undoable)
{
    if (patch() == nullptr) return;
    if (undoable) proc.beginEdit();
    proc.getLoop().tracks[(size_t) target].pluginDesc.clear();
    proc.getLoop().tracks[(size_t) target].pluginState.clear();
    *patch() = p;
    proc.endEdit();
    loadControls();
}

void SynthTab::refresh()
{
    auto& l = proc.getLoop();
    target = juce::jlimit (0, juce::jmax (0, (int) l.tracks.size() - 1), target);
    trackSel.clear (juce::dontSendNotification);
    for (size_t i = 0; i < l.tracks.size(); ++i)
        trackSel.addItem (juce::String ((int) i + 1) + ". " + juce::String (l.tracks[i].name) + (l.tracks[i].pluginDesc.empty() ? "" : "  (VST loaded)"), (int) i + 1);
    trackSel.setSelectedId (target + 1, juce::dontSendNotification);

    patchSel.clear (juce::dontSendNotification);
    std::map<std::string, std::vector<int>> cats;
    const auto& fp = factoryPatches();
    for (size_t i = 0; i < fp.size(); ++i) cats[fp[i].category].push_back ((int) i);
    for (auto& [c, idx] : cats)
    {
        patchSel.addSectionHeading (c);
        for (int i : idx) patchSel.addItem (fp[(size_t) i].name, 1000 + i);
    }
    userPatches = drui::userDir ("Patches").findChildFiles (juce::File::findFiles, false, "*.drpatch");
    userPatches.sort();
    if (! userPatches.isEmpty()) patchSel.addSectionHeading ("My Patches");
    for (int i = 0; i < userPatches.size(); ++i) patchSel.addItem (userPatches[i].getFileNameWithoutExtension(), 3000 + i);
    loadControls();
}

void SynthTab::loadControls()
{
    auto* pt = patch();
    if (pt == nullptr) return;
    nameEdit.setText (pt->name, false);
    patchSel.setText (pt->name, juce::dontSendNotification);
    for (int i = 0; i < knobs.size(); ++i)
        knobs[i]->slider.setValue (pt->*(fparams[(size_t) i].ptr), juce::dontSendNotification);
    for (int i = 0; i < combos.size(); ++i)
        combos[i]->setSelectedItemIndex (pt->*(cparams[(size_t) i].ptr) - (cparams[(size_t) i].ptr == &SynthPatch::unison ? 1 : 0), juce::dontSendNotification);
    const bool hasPlugin = ! proc.getLoop().tracks.empty() && ! proc.getLoop().tracks[(size_t) target].pluginDesc.empty();
    for (auto* k : knobs) k->setAlpha (hasPlugin ? 0.5f : 1.0f);
    repaint();
}

void SynthTab::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    g.setColour (th.panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 10.0f);
    for (auto& [name, r] : groupBounds)
    {
        g.setColour (th.panelAlt);
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (th.accent);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText (name, r.reduced (10, 4).removeFromTop (16), juce::Justification::centredLeft);
    }
    g.setColour (th.textDim);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    const bool hasPlugin = ! proc.getLoop().tracks.empty() && target < (int) proc.getLoop().tracks.size() && ! proc.getLoop().tracks[(size_t) target].pluginDesc.empty();
    g.drawText (hasPlugin ? "This track uses a hosted VST. Choosing a patch here switches it back to the built-in Dungeon Synth."
                          : "The built-in Dungeon Synth plays every track with no VST loaded. Play the keys below to audition.",
                keyboard.getBounds().translated (0, -20).withHeight (18), juce::Justification::centredLeft);
}

void SynthTab::resized()
{
    auto r = getLocalBounds().reduced (14);
    auto top = r.removeFromTop (30);
    trackSel.setBounds (top.removeFromLeft (220)); top.removeFromLeft (8);
    patchSel.setBounds (top.removeFromLeft (220)); top.removeFromLeft (8);
    dice.setBounds (top.removeFromLeft (30)); top.removeFromLeft (8);
    nameEdit.setBounds (top.removeFromLeft (200)); top.removeFromLeft (8);
    for (auto* b : { &init, &save, &load }) { b->setBounds (top.removeFromLeft (100)); top.removeFromLeft (6); }
    applyAll.setBounds (top.removeFromLeft (190));
    r.removeFromTop (10);
    keyboard.setBounds (r.removeFromBottom (80));
    r.removeFromBottom (26);

    // flow groups across the area
    groupBounds.clear();
    const int kw = 64, kh = 78, pad = 10, titleH = 22, comboW = 120;
    int x = r.getX(), y = r.getY(), rowH = 0;
    for (auto& gname : groups)
    {
        std::vector<int> kIdx, cIdx;
        for (size_t i = 0; i < fparams.size(); ++i) if (gname == fparams[i].group) kIdx.push_back ((int) i);
        for (size_t i = 0; i < cparams.size(); ++i) if (gname == cparams[i].group) cIdx.push_back ((int) i);
        const int comboCols = cIdx.empty() ? 0 : 1;
        int cols = juce::jmin ((int) kIdx.size(), 5);
        int rowsK = (int) std::ceil (kIdx.size() / (double) juce::jmax (1, cols));
        const int w = pad * 2 + cols * kw + comboCols * (comboW + pad);
        const int h = titleH + pad + juce::jmax (rowsK * kh, (int) cIdx.size() * 42);
        if (x + w > r.getRight() && x > r.getX()) { x = r.getX(); y += rowH + pad; rowH = 0; }
        juce::Rectangle<int> gb (x, y, w, h);
        groupBounds[gname] = gb;
        auto inner = gb.reduced (pad).withTrimmedTop (titleH - pad + 6);
        if (comboCols)
        {
            auto cc = inner.removeFromLeft (comboW);
            inner.removeFromLeft (pad);
            for (int ci : cIdx)
            {
                comboLabels[ci]->setBounds (cc.removeFromTop (14));
                combos[ci]->setBounds (cc.removeFromTop (24));
                cc.removeFromTop (4);
            }
        }
        for (size_t k = 0; k < kIdx.size(); ++k)
            knobs[kIdx[k]]->setBounds (inner.getX() + (int) (k % (size_t) cols) * kw, inner.getY() + (int) (k / (size_t) cols) * kh, kw, kh);
        x += w + pad;
        rowH = juce::jmax (rowH, h);
    }
}
