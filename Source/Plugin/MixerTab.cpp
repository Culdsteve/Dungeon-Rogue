#include "MixerTab.h"
#include "Mixer.h"

using namespace dr;

void EqCurve::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (th.panelAlt.darker (0.3f));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (th.grid);
    for (double f : { 100.0, 1000.0, 10000.0 })
    {
        const float x = r.getX() + (float) (std::log10 (f / 20.0) / 3.0) * r.getWidth();
        g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
    }
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
    juce::Path p;
    for (int i = 0; i <= (int) r.getWidth(); ++i)
    {
        const double f = 20.0 * std::pow (1000.0, i / r.getWidth());
        const double db = juce::jlimit (-24.0, 12.0, eqResponseDb (eq, f));
        const float y = r.getCentreY() - (float) db / 24.0f * r.getHeight() * 0.5f;
        if (i == 0) p.startNewSubPath (r.getX() + (float) i, y); else p.lineTo (r.getX() + (float) i, y);
    }
    g.setColour (eq.on ? colour : th.textDim);
    g.strokePath (p, juce::PathStrokeType (1.8f));
}

//==============================================================================
ChannelStripComponent::ChannelStripComponent (DungeonRogueProcessor& p, int i) : proc (p), index (i)
{
    name.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    name.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (name);
    for (auto& n : eqPresetNames()) eqPreset.addItem (n, eqPreset.getNumItems() + 1);
    eqPreset.setTooltip ("EQ preset for this instrument type");
    eqPreset.onChange = [this]
    {
        auto* t = track();
        if (t == nullptr || eqPreset.getSelectedItemIndex() < 0) return;
        proc.beginEdit();
        t->mix.eq = eqPresetByName (eqPreset.getText().toStdString(), t->role);
        proc.refreshPlayback();
    };
    addAndMakeVisible (eqPreset);
    eqOn.onClick = [this] { if (auto* t = track()) { proc.beginEdit(); t->mix.eq.on = eqOn.getToggleState(); proc.refreshPlayback(); } };
    compOn.onClick = [this] { if (auto* t = track()) { proc.beginEdit(); t->mix.comp.on = compOn.getToggleState(); proc.refreshPlayback(); } };
    eqOn.setTooltip ("Parametric EQ (first in the chain)");
    compOn.setTooltip ("Compressor (second in the chain)");
    addAndMakeVisible (eqOn); addAndMakeVisible (compOn); addAndMakeVisible (curve);

    hpf = &addKnob ("HPF", 20, 400, 100, 90, [] (Track& t) -> float& { return t.mix.eq.hpf; }, " Hz");
    mud = &addKnob ("Mud", -6, 3, -1.5, -1.5, [] (Track& t) -> float& { return t.mix.eq.mudGain; }, " dB");
    harsh = &addKnob ("Harsh", -6, 3, -2, -1.5, [] (Track& t) -> float& { return t.mix.eq.harshGain; }, " dB");
    lpf = &addKnob ("LPF", 3000, 20000, 16000, 10000, [] (Track& t) -> float& { return t.mix.eq.lpf; }, " Hz");
    thr = &addKnob ("Thr", -40, 0, -20, -20, [] (Track& t) -> float& { return t.mix.comp.threshold; }, " dB");
    ratio = &addKnob ("Ratio", 1, 8, 3, 3, [] (Track& t) -> float& { return t.mix.comp.ratio; }, ":1");
    atk = &addKnob ("Atk", 1, 60, 20, 20, [] (Track& t) -> float& { return t.mix.comp.attackMs; }, " ms");
    rel = &addKnob ("Rel", 20, 300, 80, 80, [] (Track& t) -> float& { return t.mix.comp.releaseMs; }, " ms");
    fx.push_back (&addKnob ("Rev", 0, 1, 0, 0.5, [] (Track& t) -> float& { return t.mix.fx.reverb; }));
    fx.push_back (&addKnob ("Dly", 0, 1, 0, 0.5, [] (Track& t) -> float& { return t.mix.fx.delay; }));
    fx.push_back (&addKnob ("Ech", 0, 1, 0, 0.5, [] (Track& t) -> float& { return t.mix.fx.echo; }));
    fx.push_back (&addKnob ("Uni", 0, 1, 0, 0.5, [] (Track& t) -> float& { return t.mix.fx.unison; }));
    fx.push_back (&addKnob ("Cho", 0, 1, 0, 0.5, [] (Track& t) -> float& { return t.mix.fx.chorus; }));
    trim = &addKnob ("Trim", -36, 12, -9, -9, [] (Track& t) -> float& { return t.mix.trimDb; }, " dB");
    panK = &addKnob ("Pan", -1, 1, 0, 0, [] (Track& t) -> float& { return t.pan; });
    fxDice.onClick = [this] { if (auto* t = track()) { proc.beginEdit(); gen::randomFx (*t, (uint32_t) juce::Random::getSystemRandom().nextInt()); proc.endEdit(); } };
    addAndMakeVisible (fxDice);

    fader.setSliderStyle (juce::Slider::LinearVertical);
    fader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    fader.setRange (-60.0, 6.0, 0.1);
    fader.setSkewFactorFromMidPoint (-12.0);
    fader.setDoubleClickReturnValue (true, 0.0);
    fader.setPopupDisplayEnabled (true, true, nullptr);
    fader.setTextValueSuffix (" dB");
    fader.setTooltip ("Channel fader (keep near 0 dB; set levels with Trim). Double-click = 0 dB");
    fader.onDragStart = [this] { proc.beginEdit(); };
    fader.onValueChange = [this] { if (auto* t = track()) { t->volume = dbToGain ((float) fader.getValue()); if (fader.getValue() <= -59.9) t->volume = 0.0f; proc.refreshPlayback(); } };
    addAndMakeVisible (fader);
    addAndMakeVisible (meter);
    grMeter.horizontal = true;
    grMeter.setTooltip ("Compressor gain reduction (aim for 2-4 dB on the loudest notes)");
    addAndMakeVisible (grMeter);
    peakLabel.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain)));
    peakLabel.setJustificationType (juce::Justification::centred);
    peakLabel.setTooltip ("Peak level (target -12 to -6 dBFS). Click to reset");
    peakLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (peakLabel);
    mute.setClickingTogglesState (true); solo.setClickingTogglesState (true);
    mute.onClick = [this] { if (auto* t = track()) { proc.beginEdit(); t->mute = mute.getToggleState(); proc.endEdit(); } };
    solo.onClick = [this] { if (auto* t = track()) { proc.beginEdit(); t->solo = solo.getToggleState(); proc.endEdit(); } };
    addAndMakeVisible (mute); addAndMakeVisible (solo);
    refresh();
}

Track* ChannelStripComponent::track()
{
    auto& l = proc.getLoop();
    return index >= 0 && index < (int) l.tracks.size() ? &l.tracks[(size_t) index] : nullptr;
}

drui::Knob& ChannelStripComponent::addKnob (const juce::String& label, double min, double max, double def, double mid,
                                            std::function<float& (Track&)> field, const juce::String& suffix)
{
    auto* k = knobs.add (new drui::Knob (label, min, max, def, suffix));
    if (mid > min && mid < max) k->slider.setSkewFactorFromMidPoint (mid);
    fields.push_back (field);
    k->onDragStart = [this] { proc.beginEdit(); };
    k->onChange = [this, field] (double v)
    {
        if (auto* t = track())
        {
            field (*t) = (float) v;
            if (&field (*t) == &t->mix.eq.hpf || &field (*t) == &t->mix.eq.mudGain || &field (*t) == &t->mix.eq.harshGain || &field (*t) == &t->mix.eq.lpf)
                t->mix.eq.preset = "Custom";
            curve.setEq (t->mix.eq, juce::Colour (t->colour));
            proc.refreshPlayback();
        }
    };
    addAndMakeVisible (k);
    return *k;
}

void ChannelStripComponent::refresh()
{
    auto* t = track();
    if (t == nullptr) return;
    name.setText (juce::String (index + 1) + ". " + juce::String (t->name), juce::dontSendNotification);
    name.setColour (juce::Label::textColourId, juce::Colour (t->colour));
    int sel = -1;
    auto names = eqPresetNames();
    for (size_t i = 0; i < names.size(); ++i) if (names[i] == t->mix.eq.preset) sel = (int) i;
    if (sel >= 0) eqPreset.setSelectedItemIndex (sel, juce::dontSendNotification);
    else eqPreset.setText (t->mix.eq.preset, juce::dontSendNotification);
    eqOn.setToggleState (t->mix.eq.on, juce::dontSendNotification);
    compOn.setToggleState (t->mix.comp.on, juce::dontSendNotification);
    for (int k = 0; k < knobs.size(); ++k) knobs[k]->slider.setValue (fields[(size_t) k] (*t), juce::dontSendNotification);
    fader.setValue (t->volume <= 0.0f ? -60.0 : gainToDb (t->volume), juce::dontSendNotification);
    mute.setToggleState (t->mute, juce::dontSendNotification);
    solo.setToggleState (t->solo, juce::dontSendNotification);
    curve.setEq (t->mix.eq, juce::Colour (t->colour));
}

void ChannelStripComponent::updateMeter()
{
    if (auto* m = proc.trackMeter (index))
    {
        meter.setLevels (m->peak.load(), m->rms.load());
        const float gr = m->gainReductionDb.load();
        const float grv = dbToGain (juce::jlimit (0.0f, 12.0f, gr) * 66.0f / 12.0f - 60.0f);
        grMeter.setLevels (gr > 0.05f ? grv : 0.0f, gr > 0.05f ? grv : 0.0f);
        peakHold = std::max (peakHold * 0.995f, m->peak.load());
        const float db = gainToDb (peakHold);
        peakLabel.setText (db < -90 ? juce::String ("-inf") : juce::String (db, 1), juce::dontSendNotification);
        peakLabel.setColour (juce::Label::textColourId, db > -1.0f ? drui::theme().danger : db > -6.0f ? juce::Colour (0xffffb84d) : drui::theme().text);
        grMeter.setTooltip ("Compressor gain reduction: " + juce::String (gr, 1) + " dB");
    }
}

void ChannelStripComponent::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    g.setColour (th.panel);
    g.fillRoundedRectangle (r, 8.0f);
    if (auto* t = track())
    {
        g.setColour (juce::Colour (t->colour));
        g.fillRoundedRectangle (r.removeFromTop (4.0f), 2.0f);
    }
    g.setColour (th.textDim);
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    g.drawText ("FX", fx[0]->getX(), fx[0]->getY() - 11, 40, 10, juce::Justification::left);
}

void ChannelStripComponent::resized()
{
    auto r = getLocalBounds().reduced (8, 8);
    r.removeFromTop (2);
    name.setBounds (r.removeFromTop (20));
    auto row = r.removeFromTop (22);
    eqOn.setBounds (row.removeFromLeft (48));
    eqPreset.setBounds (row);
    r.removeFromTop (3);
    curve.setBounds (r.removeFromTop (44));
    r.removeFromTop (2);
    auto grid = [&] (std::vector<drui::Knob*> ks, int cols, int h)
    {
        const int w = r.getWidth() / cols;
        for (size_t i = 0; i < ks.size(); i += (size_t) cols)
        {
            auto line = r.removeFromTop (h);
            for (int c = 0; c < cols && i + (size_t) c < ks.size(); ++c) ks[i + (size_t) c]->setBounds (line.removeFromLeft (w));
        }
    };
    grid ({ hpf, mud, harsh, lpf }, 4, 44);
    r.removeFromTop (3);
    row = r.removeFromTop (18);
    compOn.setBounds (row.removeFromLeft (66));
    grMeter.setBounds (row.reduced (0, 5));
    grid ({ thr, ratio, atk, rel }, 4, 44);
    r.removeFromTop (12);
    auto fxRow = r.removeFromTop (44);
    fxDice.setBounds (fxRow.removeFromRight (22).withSizeKeepingCentre (22, 22));
    {
        const int w = fxRow.getWidth() / 5;
        for (auto* k : fx) k->setBounds (fxRow.removeFromLeft (w));
    }
    r.removeFromTop (2);
    grid ({ trim, panK }, 2, 44);
    auto bottom = r.removeFromBottom (22);
    mute.setBounds (bottom.removeFromLeft (bottom.getWidth() / 2 - 2));
    solo.setBounds (bottom.removeFromRight (bottom.getWidth() - 4));
    r.removeFromBottom (2);
    peakLabel.setBounds (r.removeFromBottom (16));
    auto fr = r.reduced (4, 2);
    meter.setBounds (fr.removeFromRight (14));
    fr.removeFromRight (6);
    fader.setBounds (fr);
}

//==============================================================================
MasterStripComponent::MasterStripComponent (DungeonRogueProcessor& p) : proc (p)
{
    auto bind = [this] (drui::Knob& k, std::function<float& (MasterSettings&)> f, double mid)
    {
        if (mid > k.slider.getMinimum() && mid < k.slider.getMaximum()) k.slider.setSkewFactorFromMidPoint (mid);
        k.onDragStart = [this] { proc.beginEdit(); };
        k.onChange = [this, f] (double v) { f (proc.getLoop().master) = (float) v; proc.refreshPlayback(); };
        addAndMakeVisible (k);
    };
    bind (trim, [] (MasterSettings& m) -> float& { return m.trimDb; }, -6);
    bind (lowMax, [] (MasterSettings& m) -> float& { return m.lowMaxDb; }, 1.5);
    bind (harshMax, [] (MasterSettings& m) -> float& { return m.harshMaxDb; }, 2);
    bind (limGain, [] (MasterSettings& m) -> float& { return m.limiterGainDb; }, 2);
    trim.slider.setTooltip ("Master trim: aim for mix peaks around -6 dBFS before the master effects");
    lowMax.slider.setTooltip ("Dynamic EQ: tames 20-150 Hz build-up by up to this much when kick and bass hit together");
    harshMax.slider.setTooltip ("Dynamic EQ: ducks 2.5-6 kHz harshness by up to this much only when it spikes");
    limGain.slider.setTooltip ("Limiter input gain. Leave at 0 dB while mixing so it only catches accidental peaks");
    dynEq.onClick = [this] { proc.beginEdit(); proc.getLoop().master.dynEq = dynEq.getToggleState(); proc.refreshPlayback(); };
    addAndMakeVisible (dynEq);
    addAndMakeVisible (meterL);
    limGr.horizontal = true;
    limGr.setTooltip ("Limiter gain reduction");
    addAndMakeVisible (limGr);
    peakLabel.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::bold)));
    peakLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (peakLabel);
    info.setFont (juce::Font (juce::FontOptions (11.0f)));
    info.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (info);
    refresh();
}

void MasterStripComponent::refresh()
{
    const auto& m = proc.getLoop().master;
    trim.slider.setValue (m.trimDb, juce::dontSendNotification);
    lowMax.slider.setValue (m.lowMaxDb, juce::dontSendNotification);
    harshMax.slider.setValue (m.harshMaxDb, juce::dontSendNotification);
    limGain.slider.setValue (m.limiterGainDb, juce::dontSendNotification);
    dynEq.setToggleState (m.dynEq, juce::dontSendNotification);
}

void MasterStripComponent::updateMeter()
{
    const auto& mb = proc.getMasterBus();
    meterL.setLevels (mb.meter.peak.load(), mb.meter.rms.load());
    const float gr = mb.limiterReductionDb.load();
    const float grv = dbToGain (juce::jlimit (0.0f, 12.0f, gr) * 66.0f / 12.0f - 60.0f);
    limGr.setLevels (gr > 0.05f ? grv : 0.0f, gr > 0.05f ? grv : 0.0f);
    peakHold = std::max (peakHold * 0.995f, mb.meter.peak.load());
    const float db = gainToDb (peakHold);
    peakLabel.setText (db < -90 ? juce::String ("-inf") : juce::String (db, 1) + " dBFS", juce::dontSendNotification);
    info.setText ("Ceiling: -1.0 dBFS (fixed)\nLimiter GR: " + juce::String (gr, 1) + " dB\nLow tame: " + juce::String (mb.lowReductionDb.load(), 1)
                  + " dB\nHarsh tame: " + juce::String (mb.harshReductionDb.load(), 1) + " dB", juce::dontSendNotification);
}

void MasterStripComponent::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    g.setColour (th.panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (th.accent);
    g.drawRoundedRectangle (r, 8.0f, 1.5f);
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    g.drawText ("MASTER", r.removeFromTop (26), juce::Justification::centred);
}

void MasterStripComponent::resized()
{
    auto r = getLocalBounds().reduced (10, 8);
    r.removeFromTop (24);
    auto row = r.removeFromTop (50);
    trim.setBounds (row.removeFromLeft (row.getWidth() / 2));
    limGain.setBounds (row);
    dynEq.setBounds (r.removeFromTop (22));
    row = r.removeFromTop (50);
    lowMax.setBounds (row.removeFromLeft (row.getWidth() / 2));
    harshMax.setBounds (row);
    r.removeFromTop (4);
    limGr.setBounds (r.removeFromTop (10));
    r.removeFromTop (4);
    info.setBounds (r.removeFromTop (70));
    peakLabel.setBounds (r.removeFromBottom (22));
    meterL.setBounds (r.reduced (r.getWidth() / 2 - 16, 4));
}

//==============================================================================
MixerTab::MixerTab (DungeonRogueProcessor& p) : proc (p), master (p)
{
    viewport.setViewedComponent (&holder, false);
    viewport.setScrollBarsShown (false, true);
    addAndMakeVisible (viewport);
    addAndMakeVisible (master);
    addAndMakeVisible (autoGain);
    addAndMakeVisible (resetEq);
    addAndMakeVisible (hint);
    hint.setFont (juce::Font (juce::FontOptions (12.0f)));
    hint.setColour (juce::Label::textColourId, drui::theme().textDim);
    hint.setText ("Chain per channel: Trim > EQ > Compressor > FX > Fader. Aim channel peaks at -12 to -6 dBFS, master at about -6 dBFS before the limiter.",
                  juce::dontSendNotification);
    autoGain.setTooltip ("Plays the loop for 6 seconds, measures every instrument and sets each trim so its peaks hit about -9 dBFS, and the master to about -6 dBFS");
    autoGain.onClick = [this]
    {
        if (measureTicks > 0) return;
        if (! proc.isPlaying()) proc.setPlaying (true);
        proc.startGainStaging();
        measureTicks = 6 * 10;
        startTimerHz (10);
    };
    resetEq.setTooltip ("Puts every channel's EQ and compressor back to the preset for its instrument type");
    resetEq.onClick = [this]
    {
        proc.beginEdit();
        for (auto& t : proc.getLoop().tracks) { t.mix.eq = eqPresetForRole (t.role); t.mix.comp = compPresetForRole (t.role); }
        proc.endEdit();
    };
    rebuild();
}

void MixerTab::timerCallback()
{
    if (--measureTicks > 0)
    {
        autoGain.setButtonText ("Measuring... " + juce::String ((measureTicks + 9) / 10) + " s");
        return;
    }
    stopTimer();
    autoGain.setButtonText ("Auto Gain Stage");
    const auto summary = proc.finishGainStaging();
    if (onStatus) onStatus ("Gain staged: " + summary);
}

void MixerTab::rebuild()
{
    strips.clear();
    for (int i = 0; i < (int) proc.getLoop().tracks.size(); ++i)
        holder.addAndMakeVisible (strips.add (new ChannelStripComponent (proc, i)));
    resized();
}

void MixerTab::refresh()
{
    if (strips.size() != (int) proc.getLoop().tracks.size()) { rebuild(); }
    for (auto* s : strips) s->refresh();
    master.refresh();
}

void MixerTab::updateMeters()
{
    for (auto* s : strips) s->updateMeter();
    master.updateMeter();
}

void MixerTab::paint (juce::Graphics& g)
{
    g.setColour (drui::theme().panelAlt.withAlpha (0.4f));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 10.0f);
}

void MixerTab::resized()
{
    auto r = getLocalBounds().reduced (10);
    auto top = r.removeFromTop (30);
    autoGain.setBounds (top.removeFromLeft (170));
    top.removeFromLeft (8);
    resetEq.setBounds (top.removeFromLeft (240));
    top.removeFromLeft (12);
    hint.setBounds (top);
    r.removeFromTop (6);
    master.setBounds (r.removeFromRight (200));
    r.removeFromRight (8);
    viewport.setBounds (r);
    const int w = 168;
    const int h = r.getHeight() - (strips.size() * w > r.getWidth() ? 10 : 0);
    holder.setSize (juce::jmax (r.getWidth(), strips.size() * w), h);
    for (int i = 0; i < strips.size(); ++i) strips[i]->setBounds (i * w, 0, w, h);
}
