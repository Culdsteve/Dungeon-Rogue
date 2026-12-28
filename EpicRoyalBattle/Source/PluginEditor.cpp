#include "PluginEditor.h"

using namespace erb;

namespace
{
const juce::Colour BG (0xff120b10), PANEL (0xff21131b), PANEL2 (0xff2c1922), GOLD (0xffd9ad4a), GOLD_DIM (0xff8f6d2c),
                   CRIMSON (0xff8e1b2a), CRIMSON_HI (0xffb3263a), TEXT (0xfff2e6cc), MUTED (0xffb7a487);
const juce::Colour PART_COL[numParts] = { juce::Colour (0xfff3c74e), juce::Colour (0xffe07a3c), juce::Colour (0xffd8475a), juce::Colour (0xff9a6be0), juce::Colour (0xff7fb2d6) };

struct RoyalLook : juce::LookAndFeel_V4
{
    RoyalLook()
    {
        setColour (juce::ResizableWindow::backgroundColourId, BG);
        setColour (juce::TextButton::buttonColourId, PANEL2); setColour (juce::TextButton::buttonOnColourId, CRIMSON);
        setColour (juce::TextButton::textColourOffId, TEXT); setColour (juce::TextButton::textColourOnId, TEXT);
        setColour (juce::ComboBox::backgroundColourId, PANEL2); setColour (juce::ComboBox::textColourId, TEXT);
        setColour (juce::ComboBox::outlineColourId, GOLD_DIM); setColour (juce::ComboBox::arrowColourId, GOLD);
        setColour (juce::PopupMenu::backgroundColourId, PANEL); setColour (juce::PopupMenu::textColourId, TEXT);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, CRIMSON); setColour (juce::PopupMenu::headerTextColourId, GOLD);
        setColour (juce::Label::textColourId, TEXT);
        setColour (juce::Slider::thumbColourId, GOLD); setColour (juce::Slider::trackColourId, CRIMSON_HI);
        setColour (juce::Slider::backgroundColourId, PANEL2); setColour (juce::Slider::textBoxTextColourId, TEXT);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ToggleButton::textColourId, TEXT); setColour (juce::ToggleButton::tickColourId, GOLD);
        setColour (juce::ToggleButton::tickDisabledColourId, GOLD_DIM);
        setColour (juce::TooltipWindow::backgroundColourId, PANEL); setColour (juce::TooltipWindow::textColourId, TEXT);
        setColour (juce::TooltipWindow::outlineColourId, GOLD_DIM);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        auto c = b.getToggleState() ? CRIMSON : bg;
        if (down) c = c.brighter (0.2f); else if (over) c = c.brighter (0.1f);
        g.setGradientFill (juce::ColourGradient (c.brighter (0.08f), 0, r.getY(), c.darker (0.15f), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 5);
        g.setColour (b.getToggleState() ? GOLD : GOLD_DIM.withAlpha (0.7f)); g.drawRoundedRectangle (r, 5, 1);
    }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return juce::FontOptions (juce::jmin (15.0f, h * 0.5f), juce::Font::bold); }
};

class PianoRoll : public juce::Component
{
public:
    explicit PianoRoll (ErbProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (PANEL); g.fillRoundedRectangle (r, 6);
        g.setColour (GOLD_DIM.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (0.5f), 6, 1);
        auto s = proc.getSong(); if (s == nullptr || s->total <= 0) return;
        auto a = r.reduced (6, 16).withTrimmedTop (2);
        const double tot = s->total; const float lo = 28, hi = 92;
        auto X = [&] (double t) { return a.getX() + (float) (t / tot) * a.getWidth(); };
        auto Y = [&] (float p) { return a.getBottom() - (juce::jlimit (lo, hi, p) - lo) / (hi - lo) * a.getHeight(); };
        // sections
        g.setFont (juce::FontOptions (11.0f));
        for (size_t i = 0; i < s->secs.size(); ++i)
        {
            const auto& sc = s->secs[i]; const float x0 = X (sc.bar0 * s->bpb), x1 = X ((sc.bar0 + sc.n) * s->bpb);
            if (i % 2) { g.setColour (juce::Colours::white.withAlpha (0.025f)); g.fillRect (juce::Rectangle<float> (x0, a.getY(), x1 - x0, a.getHeight())); }
            g.setColour (GOLD_DIM.withAlpha (0.5f)); g.drawVerticalLine ((int) x0, a.getY() - 14, a.getBottom());
            g.setColour (MUTED); g.drawText (sc.name, juce::Rectangle<float> (x0 + 3, r.getY() + 2, x1 - x0 - 4, 13), juce::Justification::left, true);
        }
        for (int pass = numParts - 1; pass >= 0; --pass)
            for (auto& n : s->notes)
            {
                if (n.k != pass) continue;
                float y, h = 3;
                if (n.dr) { y = n.dr == 'c' ? a.getY() + 2 : a.getBottom() - 6; h = 2; }
                else y = Y ((float) n.p) - 1.5f;
                g.setColour (PART_COL[n.k].withAlpha (n.dr ? 0.45f : (0.45f + 0.5f * n.v / 127.0f)));
                g.fillRect (juce::Rectangle<float> (X (n.t), y, juce::jmax (1.5f, (float) (n.d / tot) * a.getWidth() - 0.5f), h));
            }
        const float px = X (juce::jmin (tot, proc.getBeat()));
        g.setColour (TEXT.withAlpha (0.9f)); g.fillRect (juce::Rectangle<float> (px - 0.75f, a.getY() - 2, 1.5f, a.getHeight() + 4));
    }
    void mouseDown (const juce::MouseEvent& e) override { seek (e); }
    void mouseDrag (const juce::MouseEvent& e) override { seek (e); }
private:
    void seek (const juce::MouseEvent& e)
    {
        auto s = proc.getSong(); if (! s) return;
        auto a = getLocalBounds().toFloat().reduced (6, 16);
        const double t = juce::jlimit (0.0, 1.0, (double) ((e.position.x - a.getX()) / a.getWidth())) * s->total;
        proc.seekBeat (std::floor (t / s->bpb) * s->bpb);
    }
    ErbProcessor& proc;
};

class MidiDragZone : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<juce::File()> makeFile;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (isMouseOver() ? PANEL2.brighter (0.1f) : PANEL2); g.fillRoundedRectangle (r, 5);
        g.setColour (GOLD); g.drawRoundedRectangle (r, 5, 1.2f);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold)); g.setColour (TEXT);
        g.drawText (juce::CharPointer_UTF8 ("\xe2\x87\xb2 Drag MIDI"), getLocalBounds(), juce::Justification::centred);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 4 || ! makeFile) return;
        dragging = true;
        auto f = makeFile();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
        else dragging = false;
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
private:
    bool dragging = false;
};
} // namespace

struct ErbEditor::Impl : public juce::ChangeListener, private juce::Timer
{
    ErbEditor& ed; ErbProcessor& proc; RoyalLook look;
    juce::TextButton playBtn { "Play" }, prevBtn { "Prev" }, newBtn { "New song" }, nextBtn { "Next" }, endlessBtn { "Endless" },
                     shuffleBtn { "Shuffle instruments" }, syncBtn { "Sync to host" }, saveMidi { "Save MIDI" }, saveWav { "Save WAV" },
                     saveMp3 { "Save MP3" }, delayBtn { "Echo" }, drumsBtn { "Field drums" };
    juce::ComboBox key, style, feel, sig, jour, len;
    juce::Slider bpm, dens, orn, vary;
    juce::Label lKey, lStyle, lFeel, lSig, lJour, lLen, lBpm, lDens, lOrn, lVary, nameLbl, metaLbl, status;
    struct Strip { juce::Label name; juce::ComboBox sound; juce::Slider level; juce::TextButton on { "On" }; };
    std::array<Strip, numParts> strips;
    PianoRoll roll; MidiDragZone drag;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tips { &ed, 600 };
    bool updating = false;

    Impl (ErbEditor& e, ErbProcessor& p) : ed (e), proc (p), roll (p)
    {
        ed.setLookAndFeel (&look);
        for (auto* b : { &playBtn, &prevBtn, &newBtn, &nextBtn, &endlessBtn, &shuffleBtn, &syncBtn, &saveMidi, &saveWav, &saveMp3, &delayBtn, &drumsBtn }) ed.addAndMakeVisible (*b);
        playBtn.onClick = [this] { if (proc.isPlaying()) proc.stop(); else proc.play(); refresh(); };
        prevBtn.onClick = [this] { proc.previous(); };
        nextBtn.onClick = [this] { proc.next(); };
        newBtn.onClick = [this] { proc.newSong(); };
        endlessBtn.setClickingTogglesState (true); endlessBtn.onClick = [this] { proc.endless.store (endlessBtn.getToggleState()); };
        endlessBtn.setTooltip ("When a song ends, write and play a new one");
        syncBtn.setClickingTogglesState (true); syncBtn.onClick = [this] { proc.hostSync.store (syncBtn.getToggleState()); };
        syncBtn.setTooltip ("Play along with the host's transport and tempo (the song loops)");
        syncBtn.setVisible (proc.isPlugin());
        delayBtn.setClickingTogglesState (true); delayBtn.onClick = [this] { proc.setDelay (delayBtn.getToggleState()); };
        delayBtn.setTooltip ("A soft echo on top of the hall reverb");
        drumsBtn.setClickingTogglesState (true); drumsBtn.onClick = [this] { auto s = proc.getSettings(); s.drums = drumsBtn.getToggleState(); proc.applySettings (s); };
        drumsBtn.setTooltip ("Field snare and cymbals with the timpani");
        shuffleBtn.onClick = [this] { proc.shuffleSounds(); };
        saveMidi.onClick = [this] { save (".mid"); }; saveWav.onClick = [this] { save (".wav"); }; saveMp3.onClick = [this] { save (".mp3"); };
        drag.makeFile = [this] { return proc.writeTempMidi(); };
        drag.setTooltip ("Drag the song into your DAW as a MIDI file (a track per part, field drums on channel 10)");
        ed.addAndMakeVisible (drag); ed.addAndMakeVisible (roll);

        auto combo = [this] (juce::ComboBox& c, juce::Label& l, const juce::String& text, const juce::StringArray& items, int firstId = 1)
        {
            c.addItemList (items, firstId); ed.addAndMakeVisible (c); label (l, text);
            c.onChange = [this] { if (! updating) fromControls(); };
        };
        combo (key, lKey, "Key", keyNames());
        combo (style, lStyle, "Style", styles());
        { juce::StringArray f { "Surprise me" }; f.addArray (feels()); combo (feel, lFeel, "Rhythm feel", f); }
        { juce::StringArray m; for (int x : meterOrder()) m.add (meter (x).n); combo (sig, lSig, "Time", m); }
        combo (jour, lJour, "Middle section key", journeys());
        combo (len, lLen, "Length", lengths());
        auto slider = [this] (juce::Slider& s, juce::Label& l, const juce::String& text, double lo, double hi, double step)
        {
            s.setSliderStyle (juce::Slider::LinearHorizontal); s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 20);
            s.setRange (lo, hi, step); ed.addAndMakeVisible (s); label (l, text);
            s.onDragEnd = [this] { fromControls(); };
            s.onValueChange = [this, &s] { if (! updating && ! s.isMouseButtonDown()) fromControls(); };
        };
        slider (bpm, lBpm, "Tempo (bpm)", 60, 170, 1);
        slider (dens, lDens, "Trumpet activity", 0.1, 1.0, 0.05);
        slider (orn, lOrn, "Trumpet flourishes", 0.0, 1.0, 0.05);
        slider (vary, lVary, "Variety", 0.0, 1.0, 0.05);
        for (int k = 0; k < numParts; ++k)
        {
            auto& st = strips[(size_t) k];
            st.name.setText (partNames[k], juce::dontSendNotification); st.name.setFont (juce::FontOptions (14.0f, juce::Font::bold));
            st.name.setColour (juce::Label::textColourId, PART_COL[k]); ed.addAndMakeVisible (st.name);
            // the part's own sounds, then the others under a heading
            int id = 1; bool others = false;
            for (int i : soundsForPart (k))
            {
                if (sounds()[(size_t) i].part != k && ! others) { st.sound.addSeparator(); st.sound.addSectionHeading ("Other parts' sounds"); others = true; }
                st.sound.addItem (sounds()[(size_t) i].name, i + 1); ++id;
            }
            st.sound.onChange = [this, k] { if (updating) return; auto m = proc.getMix(); m[(size_t) k].sound = strips[(size_t) k].sound.getSelectedId() - 1; proc.setMix (m); };
            ed.addAndMakeVisible (st.sound);
            st.level.setSliderStyle (juce::Slider::LinearHorizontal); st.level.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 20);
            st.level.setRange (-30, 12, 0.5); st.level.setTextValueSuffix (" dB"); st.level.setDoubleClickReturnValue (true, 0);
            st.level.onValueChange = [this, k] { if (updating) return; auto m = proc.getMix(); m[(size_t) k].levelDb = (float) strips[(size_t) k].level.getValue(); proc.setMix (m); };
            ed.addAndMakeVisible (st.level);
            st.on.setClickingTogglesState (true);
            st.on.onClick = [this, k] { auto m = proc.getMix(); m[(size_t) k].on = strips[(size_t) k].on.getToggleState(); proc.setMix (m); };
            ed.addAndMakeVisible (st.on);
        }
        nameLbl.setFont (juce::FontOptions (22.0f, juce::Font::bold)); nameLbl.setColour (juce::Label::textColourId, GOLD); ed.addAndMakeVisible (nameLbl);
        metaLbl.setFont (juce::FontOptions (13.0f)); metaLbl.setColour (juce::Label::textColourId, MUTED); ed.addAndMakeVisible (metaLbl);
        status.setFont (juce::FontOptions (13.0f)); status.setColour (juce::Label::textColourId, MUTED); status.setJustificationType (juce::Justification::centredRight);
        ed.addAndMakeVisible (status);
        proc.addChangeListener (this);
        refresh();
        startTimerHz (30);
    }
    ~Impl() override { stopTimer(); proc.removeChangeListener (this); ed.setLookAndFeel (nullptr); }

    void label (juce::Label& l, const juce::String& t)
    {
        l.setText (t, juce::dontSendNotification); l.setFont (juce::FontOptions (12.0f)); l.setColour (juce::Label::textColourId, MUTED);
        ed.addAndMakeVisible (l);
    }

    void fromControls()
    {
        auto s = proc.getSettings();
        s.key = key.getSelectedId() - 1; s.style = style.getSelectedId() - 1; s.feel = feel.getSelectedId() - 1;
        s.sig = meterOrder()[(size_t) juce::jmax (0, sig.getSelectedId() - 1)]; s.jour = jour.getSelectedId() - 1; s.len = len.getSelectedId() - 1;
        s.bpm = (int) bpm.getValue(); s.dens = (float) dens.getValue(); s.orn = (float) orn.getValue(); s.vary = (float) vary.getValue();
        proc.applySettings (s);
    }

    void refresh()
    {
        const juce::ScopedValueSetter<bool> u (updating, true);
        const auto s = proc.getSettings();
        key.setSelectedId (s.key + 1, juce::dontSendNotification); style.setSelectedId (s.style + 1, juce::dontSendNotification);
        feel.setSelectedId (s.feel + 1, juce::dontSendNotification);
        const int si = (int) (std::find (meterOrder().begin(), meterOrder().end(), s.sig) - meterOrder().begin());
        sig.setSelectedId (si + 1, juce::dontSendNotification); jour.setSelectedId (s.jour + 1, juce::dontSendNotification);
        len.setSelectedId (s.len + 1, juce::dontSendNotification);
        bpm.setValue (s.bpm, juce::dontSendNotification); dens.setValue (s.dens, juce::dontSendNotification);
        orn.setValue (s.orn, juce::dontSendNotification); vary.setValue (s.vary, juce::dontSendNotification);
        drumsBtn.setToggleState (s.drums, juce::dontSendNotification);
        endlessBtn.setToggleState (proc.endless.load(), juce::dontSendNotification);
        syncBtn.setToggleState (proc.hostSync.load(), juce::dontSendNotification);
        delayBtn.setToggleState (proc.delayOn, juce::dontSendNotification);
        const auto m = proc.getMix();
        for (int k = 0; k < numParts; ++k)
        {
            auto& st = strips[(size_t) k];
            st.sound.setSelectedId (m[(size_t) k].sound + 1, juce::dontSendNotification);
            st.level.setValue (m[(size_t) k].levelDb, juce::dontSendNotification);
            st.on.setToggleState (m[(size_t) k].on, juce::dontSendNotification);
            st.on.setButtonText (m[(size_t) k].on ? "On" : "Off");
        }
        if (auto sg = proc.getSong()) nameLbl.setText (sg->name, juce::dontSendNotification);
        metaLbl.setText (proc.getMeta().replace (" - ", juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  "))), juce::dontSendNotification);
        prevBtn.setEnabled (true);
        roll.repaint();
    }
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override
    {
        const bool pl = proc.isPlaying() || proc.isHostDriving();
        playBtn.setButtonText (pl ? "Stop" : "Play"); playBtn.setToggleState (pl, juce::dontSendNotification);
        roll.repaint();
        if (proc.exporting.load()) status.setText ("Rendering...", juce::dontSendNotification);
        for (auto* b : { &saveWav, &saveMp3 }) b->setEnabled (! proc.exporting.load());
    }

    void save (const juce::String& ext)
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory);
        chooser = std::make_unique<juce::FileChooser> ("Save " + ext.substring (1).toUpperCase(), dir.getChildFile (proc.fileBase() + ext), "*" + ext);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
            [this, ext] (const juce::FileChooser& fc)
            {
                auto f = fc.getResult(); if (f == juce::File()) return;
                f = f.withFileExtension (ext);
                if (ext == ".mid")
                {
                    f.deleteFile(); juce::FileOutputStream os (f);
                    const bool ok = os.openedOk() && proc.makeMidi().writeTo (os);
                    status.setText (ok ? "Saved " + f.getFileName() : "Could not write " + f.getFileName(), juce::dontSendNotification);
                    return;
                }
                juce::Component::SafePointer<juce::Label> st (&status); const auto name = f.getFileName();
                proc.exportAudio (f, ext == ".mp3", [st, name] (bool ok) { if (st) st->setText (ok ? "Saved " + name : "Could not write " + name, juce::dontSendNotification); });
            });
    }

    void layout (juce::Rectangle<int> r)
    {
        r = r.reduced (14, 10);
        auto top = r.removeFromTop (62).withTrimmedLeft (230);
        nameLbl.setBounds (top.removeFromTop (32)); metaLbl.setBounds (top.removeFromTop (22));
        r.removeFromTop (6);
        auto tr = r.removeFromTop (34);
        const int w = 84;
        for (auto* b : { &playBtn, &prevBtn, &newBtn, &nextBtn, &endlessBtn }) { b->setBounds (tr.removeFromLeft (b == &newBtn ? 104 : w)); tr.removeFromLeft (6); }
        shuffleBtn.setBounds (tr.removeFromLeft (164)); tr.removeFromLeft (6);
        if (syncBtn.isVisible()) { syncBtn.setBounds (tr.removeFromLeft (120)); tr.removeFromLeft (6); }
        r.removeFromTop (12);
        // song settings: two rows of labelled controls
        auto grid = r.removeFromTop (108);
        auto cell = [] (juce::Rectangle<int>& row, int cw, juce::Label& l, juce::Component& c)
        { auto x = row.removeFromLeft (cw); row.removeFromLeft (10); l.setBounds (x.removeFromTop (16)); c.setBounds (x.removeFromTop (26)); };
        auto row1 = grid.removeFromTop (48); grid.removeFromTop (10); auto row2 = grid;
        const int c6 = (row1.getWidth() - 50) / 6;
        cell (row1, c6 - 20, lKey, key); cell (row1, c6 + 20, lStyle, style); cell (row1, c6 + 20, lFeel, feel);
        cell (row1, c6 - 10, lSig, sig); cell (row1, c6 + 10, lJour, jour); cell (row1, row1.getWidth(), lLen, len);
        const int c5 = (row2.getWidth() - 40) / 5;
        cell (row2, c5, lBpm, bpm); cell (row2, c5, lDens, dens); cell (row2, c5, lOrn, orn); cell (row2, c5, lVary, vary);
        { auto x = row2; x.removeFromTop (16); auto b = x.removeFromTop (26); drumsBtn.setBounds (b.removeFromLeft (b.getWidth() / 2 - 3)); b.removeFromLeft (6); delayBtn.setBounds (b); }
        r.removeFromTop (12);
        // mixer
        auto mixA = r.removeFromTop (numParts * 30);
        for (int k = 0; k < numParts; ++k)
        {
            auto row = mixA.removeFromTop (30).reduced (0, 2); auto& st = strips[(size_t) k];
            st.name.setBounds (row.removeFromLeft (150)); st.sound.setBounds (row.removeFromLeft (260)); row.removeFromLeft (12);
            st.on.setBounds (row.removeFromRight (56)); row.removeFromRight (10); st.level.setBounds (row);
        }
        r.removeFromTop (10);
        auto bottom = r.removeFromBottom (34);
        for (auto* b : { &saveMidi, &saveWav, &saveMp3 }) { b->setBounds (bottom.removeFromLeft (110)); bottom.removeFromLeft (8); }
        drag.setBounds (bottom.removeFromLeft (130)); bottom.removeFromLeft (8);
        status.setBounds (bottom);
        r.removeFromBottom (10);
        roll.setBounds (r);
    }
};

ErbEditor::ErbEditor (ErbProcessor& p) : AudioProcessorEditor (p)
{
    impl = std::make_unique<Impl> (*this, p);
    setResizable (true, true);
    setResizeLimits (900, 700, 1800, 1300);
    setSize (1000, 780);
}
ErbEditor::~ErbEditor() { impl.reset(); }

void ErbEditor::paint (juce::Graphics& g)
{
    g.fillAll (BG);
    auto r = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (CRIMSON.withAlpha (0.35f), 0, 0, BG.withAlpha (0.0f), 0, 120, false));
    g.fillRect (r.removeFromTop (120));
    // crown
    juce::Path crown; const float x = 22, y = 18, w = 34, h = 26;
    crown.startNewSubPath (x, y + h); crown.lineTo (x, y + 6); crown.lineTo (x + w * 0.25f, y + h * 0.55f); crown.lineTo (x + w * 0.5f, y);
    crown.lineTo (x + w * 0.75f, y + h * 0.55f); crown.lineTo (x + w, y + 6); crown.lineTo (x + w, y + h); crown.closeSubPath();
    g.setColour (GOLD); g.fillPath (crown);
    g.setColour (CRIMSON_HI); for (float cx : { x + 6, x + w * 0.5f, x + w - 6 }) g.fillEllipse (cx - 2.5f, y + h - 9, 5, 5);
    g.setColour (GOLD); g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.drawText ("EPIC ROYAL", juce::Rectangle<float> (64, 12, 170, 22), juce::Justification::left);
    g.drawText ("BATTLE", juce::Rectangle<float> (64, 33, 170, 22), juce::Justification::left);
    g.setColour (GOLD_DIM.withAlpha (0.5f)); g.drawHorizontalLine (78, 14, (float) getWidth() - 14);
}

void ErbEditor::resized() { if (impl) impl->layout (getLocalBounds()); }

juce::AudioProcessorEditor* ErbProcessor::createEditor() { return new ErbEditor (*this); }
