#include "PianoRoll.h"
#include "Theme.h"
#include <set>

using namespace dr;

PianoRoll::PianoRoll (DungeonRogueProcessor& p, EditSettings& s, int ti) : proc (p), settings (s), trackIndex (ti)
{
    setWantsKeyboardFocus (true);
    fitToNotes();
}

Track* PianoRoll::track()
{
    auto& l = proc.getLoop();
    return trackIndex >= 0 && trackIndex < (int) l.tracks.size() ? &l.tracks[(size_t) trackIndex] : nullptr;
}

void PianoRoll::fitToNotes()
{
    auto* t = track();
    if (t == nullptr) return;
    int lo = 127, hi = 0;
    for (auto& n : t->notes) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
    if (t->notes.empty()) { lo = 57; hi = 74; }
    lo -= 3; hi += 3;
    while (hi - lo < 16) { --lo; ++hi; }
    viewLow = juce::jlimit (0, 120, lo);
    viewHigh = juce::jlimit (viewLow + 8, 127, hi);
    repaint();
}

std::vector<int> PianoRoll::rows() const
{
    std::vector<int> r;
    const auto ks = proc.getLoop().ks();
    std::set<int> used;
    if (trackIndex >= 0 && trackIndex < (int) proc.getLoop().tracks.size())
        for (auto& n : proc.getLoop().tracks[(size_t) trackIndex].notes) used.insert (n.pitch);
    for (int p = viewHigh; p >= viewLow; --p)
        if (! settings.scaleLock || ks.contains (p) || used.count (p) > 0) r.push_back (p);
    if (r.empty()) r.push_back (60);
    return r;
}

juce::Rectangle<float> PianoRoll::gridArea() const
{
    auto r = getLocalBounds().toFloat();
    r.removeFromLeft ((float) keyW);
    r.removeFromTop ((float) chordH);
    if (getHeight() > 140) r.removeFromBottom ((float) velH);
    return r;
}

float PianoRoll::rowHeight() const
{
    return gridArea().getHeight() / (float) rows().size();
}

float PianoRoll::beatToX (double b) const
{
    auto a = gridArea();
    const double vis = proc.getLoop().lengthBeats() / zoomX;
    return a.getX() + (float) ((b - scrollX) / vis) * a.getWidth();
}

double PianoRoll::xToBeat (float x) const
{
    auto a = gridArea();
    const double vis = proc.getLoop().lengthBeats() / zoomX;
    return scrollX + (x - a.getX()) / a.getWidth() * vis;
}

int PianoRoll::yToPitch (float y) const
{
    auto r = rows();
    auto a = gridArea();
    const int idx = juce::jlimit (0, (int) r.size() - 1, (int) ((y - a.getY()) / rowHeight()));
    return r[(size_t) idx];
}

float PianoRoll::pitchToY (int p) const
{
    auto r = rows();
    auto a = gridArea();
    for (size_t i = 0; i < r.size(); ++i)
        if (r[i] <= p) return a.getY() + (float) i * rowHeight();
    return a.getBottom() - rowHeight();
}

double PianoRoll::snapBeat (double b) const
{
    if (! settings.snap || settings.grid <= 0) return juce::jmax (0.0, b);
    return juce::jmax (0.0, std::floor (b / settings.grid + 1e-9) * settings.grid);
}

int PianoRoll::hitNote (juce::Point<float> p, bool& onEdge) const
{
    if (trackIndex < 0 || trackIndex >= (int) proc.getLoop().tracks.size()) return -1;
    const auto& notes = proc.getLoop().tracks[(size_t) trackIndex].notes;
    const float rh = rowHeight();
    for (int i = (int) notes.size() - 1; i >= 0; --i)
    {
        const auto& n = notes[(size_t) i];
        juce::Rectangle<float> r (beatToX (n.start), pitchToY (n.pitch), beatToX (n.start + n.length) - beatToX (n.start), rh);
        if (r.expanded (1.0f, 0.0f).contains (p))
        {
            onEdge = p.x > r.getRight() - juce::jmin (8.0f, r.getWidth() * 0.35f);
            return i;
        }
    }
    return -1;
}

static double nextOnsetGap (const std::vector<Note>& notes, size_t i, double loopLen)
{
    double next = loopLen;
    for (auto& o : notes) if (o.start > notes[i].start + 1e-4) next = std::min (next, o.start);
    return std::max (0.0625, next - notes[i].start);
}

void PianoRoll::ensureEditable()
{
    if (editOpen) return;
    proc.beginEdit();
    if (auto* t = track()) gen::bakeTransforms (proc.getLoop(), *t);
    editOpen = true;
}

void PianoRoll::addNoteAt (double beat, int pitch, double len)
{
    auto* t = track();
    if (t == nullptr) return;
    auto& loop = proc.getLoop();
    if (beat >= loop.lengthBeats()) return;
    Note n { juce::jlimit (0, 127, pitch), beat, juce::jmin (len, loop.lengthBeats() - beat), 100, true };
    std::vector<Note> add = settings.chordMode ? gen::chordify (loop, n, settings.chordType) : std::vector<Note> { n };
    if (settings.assist && ! settings.assistPreset.empty())
    {
        std::vector<Note> expanded;
        for (auto& a : add) for (auto& x : gen::assist (loop, settings.assistPreset, a)) expanded.push_back (x);
        add = expanded;
    }
    for (auto& a : add) { a.selected = true; t->notes.push_back (a); }
}

//==============================================================================
void PianoRoll::paint (juce::Graphics& g)
{
    auto& th = drui::theme();
    auto& loop = proc.getLoop();
    auto* t = track();
    g.fillAll (th.panelAlt.darker (0.15f));
    if (t == nullptr) return;
    const auto ks = loop.ks();
    auto a = gridArea();
    auto r = rows();
    const float rh = rowHeight();
    const juce::Colour tc (t->colour);

    // rows + keys
    for (size_t i = 0; i < r.size(); ++i)
    {
        const int p = r[i];
        const float y = a.getY() + (float) i * rh;
        const bool root = dr::floorMod (p - loop.key, 12) == 0;
        const bool inScale = ks.contains (p);
        g.setColour (root ? th.accent.withAlpha (0.12f) : (i % 2 ? th.panelAlt.darker (0.05f) : th.panelAlt.darker (0.12f)));
        if (! inScale) g.setColour (th.danger.withAlpha (0.08f));
        g.fillRect (a.getX(), y, a.getWidth(), rh);
        const bool black = juce::MidiMessage::isMidiNoteBlack (p);
        g.setColour (black ? th.keyBlack : th.keyWhite);
        g.fillRect (0.0f, y, (float) keyW, rh - 0.5f);
        if (rh >= 9 && (root || dr::floorMod (p, 12) == 0))
        {
            g.setColour (black ? th.keyWhite : th.keyBlack);
            g.setFont (juce::Font (juce::FontOptions (juce::jmin (11.0f, rh - 1), root ? juce::Font::bold : juce::Font::plain)));
            g.drawText (juce::String (dr::midiName (p)), juce::Rectangle<float> (2, y, (float) keyW - 3, rh), juce::Justification::centredRight);
        }
    }

    // grid lines
    const double L = loop.lengthBeats();
    const double bar = loop.barBeats();
    const double gstep = settings.grid > 0 ? settings.grid : 0.25;
    const double pxPerBeat = a.getWidth() / (L / zoomX);
    const double step = pxPerBeat * gstep < 5 ? 1.0 : gstep;
    for (double b = 0; b <= L + 1e-6; b += step)
    {
        const float x = beatToX (b);
        if (x < a.getX() - 1 || x > a.getRight() + 1) continue;
        const bool isBar = std::fmod (b + 1e-6, bar) < 2e-6;
        const bool isBeat = std::fmod (b + 1e-6, 1.0) < 2e-6;
        g.setColour (isBar ? th.gridStrong : isBeat ? th.grid.withMultipliedAlpha (1.6f) : th.grid);
        g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
    }

    // chord band
    auto band = juce::Rectangle<float> (a.getX(), 0, a.getWidth(), (float) chordH);
    g.setColour (th.panel.darker (0.1f));
    g.fillRect (band.withX (0).withWidth ((float) getWidth()));
    const int playing = proc.isPlaying() && ! proc.isPatternMode() ? loop.chordIndexAt (proc.getPositionBeats()) : -1;
    const double nowBeat = proc.isPlaying() && ! proc.isPatternMode() ? proc.getPositionBeats() : -1.0;
    juce::ignoreUnused (playing);
    for (const auto& sp : loop.chordSpans())
    {
        if (loop.progression.empty()) break;
        const auto& c = loop.progression[(size_t) sp.index];
        const float x0 = beatToX (sp.start), x1 = beatToX (sp.start + sp.length);
        auto cr = juce::Rectangle<float> (x0, 1, x1 - x0, (float) chordH - 2).reduced (1, 0);
        const bool cur = nowBeat >= sp.start && nowBeat < sp.start + sp.length;
        g.setColour (cur ? th.accent : th.panelAlt);
        g.fillRoundedRectangle (cr, 3.0f);
        g.setColour (cur ? th.panelAlt : th.text);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        const juce::String full = juce::String (ks.roman (c)) + "  " + juce::String (ks.chordName (c));
        g.drawText (cr.getWidth() > 60 ? full : juce::String (ks.roman (c)), cr, juce::Justification::centred, true);
    }

    // notes (show what will actually play when knobs are active)
    const bool transformed = std::abs (t->range - 1.0) > 1e-3 || std::abs (t->density - 0.5) > 1e-3 || (loop.strumOn && t->strum > 1e-3);
    const auto& shown = transformed ? effectiveNotes (loop, *t) : t->notes;
    g.saveState();
    g.reduceClipRegion (a.toNearestInt());
    for (auto& n : shown)
    {
        juce::Rectangle<float> nr (beatToX (n.start), pitchToY (n.pitch), juce::jmax (2.0f, beatToX (n.start + n.length) - beatToX (n.start)), rh);
        nr = nr.reduced (0.5f, juce::jmin (1.0f, rh * 0.1f));
        g.setColour (tc.withAlpha (0.45f + 0.55f * (float) n.velocity / 127.0f));
        g.fillRoundedRectangle (nr, juce::jmin (3.0f, rh * 0.3f));
        g.setColour (n.selected && ! transformed ? th.accent.brighter (0.5f) : tc.darker (0.6f));
        g.drawRoundedRectangle (nr, juce::jmin (3.0f, rh * 0.3f), n.selected ? 2.0f : 1.0f);
    }
    if (drag == Rubber)
    {
        g.setColour (th.accent.withAlpha (0.2f)); g.fillRect (rubber);
        g.setColour (th.accent); g.drawRect (rubber, 1.0f);
    }
    // playhead
    if (proc.isPlaying() && ! proc.isPatternMode())
    {
        const float x = beatToX (proc.getPositionBeats());
        g.setColour (th.accent);
        g.drawLine (x, a.getY(), x, a.getBottom(), 2.0f);
    }
    g.restoreState();

    // velocity lane
    if (getHeight() > 140)
    {
        auto v = juce::Rectangle<float> (a.getX(), a.getBottom(), a.getWidth(), (float) velH);
        g.setColour (th.panel.darker (0.2f));
        g.fillRect (v);
        g.setColour (th.textDim);
        g.setFont (juce::Font (juce::FontOptions (9.0f)));
        auto lbl = juce::Rectangle<float> (1, v.getY() + 2, (float) keyW - 2, v.getHeight() - 4);
        g.setColour (gateMode ? th.accent : th.panelAlt);
        g.fillRoundedRectangle (lbl, 3.0f);
        g.setColour (gateMode ? th.panelAlt : th.textDim);
        g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
        g.drawText (gateMode ? "GATE" : "VEL", lbl, juce::Justification::centred);
        for (size_t i = 0; i < t->notes.size(); ++i)
        {
            const auto& n = t->notes[i];
            const float x = beatToX (n.start);
            const float frac = gateMode ? (float) juce::jlimit (0.0, 1.0, n.length / nextOnsetGap (t->notes, i, loop.lengthBeats())) : (float) n.velocity / 127.0f;
            const float h = (v.getHeight() - 3) * frac;
            g.setColour (n.selected ? th.accent : tc);
            if (gateMode)
            {
                const float w = juce::jmax (3.0f, beatToX (n.start + n.length) - x);
                g.fillRect (x, v.getBottom() - h - 1, w, 2.0f);
                g.fillRect (x, v.getBottom() - h - 1, 2.0f, h);
            }
            else g.fillRect (x, v.getBottom() - h - 1, 3.0f, h);
        }
    }
    if (hasKeyboardFocus (false))
    {
        g.setColour (th.accent.withAlpha (0.5f));
        g.drawRect (getLocalBounds(), 1);
    }
}

//==============================================================================
void PianoRoll::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    if (onFocused) onFocused();
    auto* t = track();
    if (t == nullptr) return;
    auto a = gridArea();
    dragStart = e.position;
    const double beat = xToBeat (e.position.x);
    const int pitch = yToPitch (e.position.y);

    // VEL / GATE label toggles the lane mode
    if (getHeight() > 140 && e.position.y > a.getBottom() && e.position.x < (float) keyW)
    {
        gateMode = ! gateMode;
        repaint();
        return;
    }
    // chord band: click a chord to move the play position there
    if (e.position.y < (float) chordH && e.position.x >= a.getX())
    {
        const auto& lp = proc.getLoop();
        const auto sp = lp.spanAt (juce::jlimit (0.0, lp.lengthBeats() - 1e-3, xToBeat (e.position.x)));
        proc.seekTo (sp.start);
        repaint();
        return;
    }
    // velocity / gate lane
    if (getHeight() > 140 && e.position.y > a.getBottom())
    {
        ensureEditable();
        drag = Velocity;
        mouseDrag (e);
        return;
    }
    if (e.position.y < a.getY() || e.position.x < a.getX()) return;

    bool edge = false;
    const int hit = hitNote (e.position, edge);

    if (e.mods.isPopupMenu() || e.mods.isAltDown() || settings.tool == EditSettings::Erase)
    {
        ensureEditable();
        drag = EraseDrag;
        if (hit >= 0) t->notes.erase (t->notes.begin() + hit);
        repaint();
        return;
    }

    if (hit >= 0 && settings.tool != EditSettings::Paint)
    {
        ensureEditable();
        auto& n = t->notes[(size_t) hit];
        if (! n.selected && ! e.mods.isShiftDown()) for (auto& x : t->notes) x.selected = false;
        n.selected = e.mods.isShiftDown() ? ! n.selected : true;
        drag = edge ? Resize : Move;
        dragNote = hit;
        dragOrig = t->notes;
        repaint();
        return;
    }

    switch (settings.tool)
    {
        case EditSettings::Draw:
        {
            ensureEditable();
            for (auto& x : t->notes) x.selected = false;
            addNoteAt (snapBeat (beat), pitch, settings.snap ? juce::jmax (settings.grid, settings.defaultLength) : settings.defaultLength);
            drag = Create;
            dragOrig = t->notes;
            break;
        }
        case EditSettings::Paint:
        {
            ensureEditable();
            for (auto& x : t->notes) x.selected = false;
            paintLastBeat = snapBeat (beat);
            addNoteAt (paintLastBeat, pitch, juce::jmax (0.125, settings.grid));
            drag = PaintDrag;
            break;
        }
        case EditSettings::Select:
        {
            if (! e.mods.isShiftDown()) for (auto& x : t->notes) x.selected = false;
            drag = Rubber;
            rubber = {};
            break;
        }
        default: break;
    }
    repaint();
}

void PianoRoll::mouseDrag (const juce::MouseEvent& e)
{
    auto* t = track();
    if (t == nullptr) return;
    auto& loop = proc.getLoop();
    const double beat = xToBeat (e.position.x);
    switch (drag)
    {
        case Velocity:
        {
            auto a = gridArea();
            const float frac = juce::jlimit (0.02f, 1.0f, (getHeight() - e.position.y) / (float) velH);
            const int vel = juce::jlimit (1, 127, (int) (frac * 127.0f));
            const double b = xToBeat (e.position.x);
            const double tol = (loop.lengthBeats() / zoomX) * 4.0 / a.getWidth();
            for (size_t i = 0; i < t->notes.size(); ++i)
            {
                auto& n = t->notes[i];
                if (! (std::abs (n.start - b) <= tol || (n.selected && e.mods.isShiftDown()))) continue;
                if (gateMode) n.length = juce::jmax (0.03, nextOnsetGap (t->notes, i, loop.lengthBeats()) * frac);
                else n.velocity = vel;
            }
            break;
        }
        case Create:
        {
            const double start = [&] { double s = 1e9; for (auto& n : t->notes) if (n.selected) s = juce::jmin (s, n.start); return s; }();
            const double end = juce::jmax (start + (settings.snap ? settings.grid : 0.0625), settings.snap ? snapBeat (beat) + settings.grid : beat);
            const double len = juce::jmin (end, loop.lengthBeats()) - start;
            if (! settings.assist)
                for (auto& n : t->notes) if (n.selected) n.length = len;
            settings.defaultLength = len;
            break;
        }
        case Move:
        {
            const auto r = rows();
            auto rowIndex = [&] (int p) { for (size_t i = 0; i < r.size(); ++i) if (r[i] <= p) return (int) i; return (int) r.size() - 1; };
            double db = beat - xToBeat (dragStart.x);
            if (settings.snap) db = std::round (db / settings.grid) * settings.grid;
            const int drow = (int) std::floor ((e.position.y - dragStart.y) / rowHeight() + 0.5f);
            for (size_t i = 0; i < t->notes.size() && i < dragOrig.size(); ++i)
            {
                if (! dragOrig[i].selected) continue;
                auto& n = t->notes[i];
                n.start = juce::jlimit (0.0, loop.lengthBeats() - 0.0625, dragOrig[i].start + db);
                const int ri = juce::jlimit (0, (int) r.size() - 1, rowIndex (dragOrig[i].pitch) + drow);
                n.pitch = settings.scaleLock ? r[(size_t) ri] : juce::jlimit (0, 127, dragOrig[i].pitch - drow);
            }
            break;
        }
        case Resize:
        {
            if (dragNote < 0 || dragNote >= (int) t->notes.size()) break;
            const double origEnd = dragOrig[(size_t) dragNote].start + dragOrig[(size_t) dragNote].length;
            double newEnd = settings.snap ? std::round (beat / settings.grid) * settings.grid : beat;
            const double delta = newEnd - origEnd;
            for (size_t i = 0; i < t->notes.size() && i < dragOrig.size(); ++i)
                if (dragOrig[i].selected)
                    t->notes[i].length = juce::jlimit (0.0625, loop.lengthBeats() - t->notes[i].start, dragOrig[i].length + delta);
            break;
        }
        case PaintDrag:
        {
            const double sb = snapBeat (beat);
            if (sb != paintLastBeat && sb >= 0 && sb < loop.lengthBeats())
            {
                paintLastBeat = sb;
                const int pitch = yToPitch (e.position.y);
                bool exists = false;
                for (auto& n : t->notes) if (std::abs (n.start - sb) < 1e-6 && n.pitch == pitch) exists = true;
                if (! exists) addNoteAt (sb, pitch, juce::jmax (0.125, settings.grid));
            }
            break;
        }
        case EraseDrag:
        {
            bool edge = false;
            const int hit = hitNote (e.position, edge);
            if (hit >= 0) t->notes.erase (t->notes.begin() + hit);
            break;
        }
        case Rubber:
        {
            rubber = juce::Rectangle<float> (dragStart, e.position);
            for (auto& n : t->notes)
            {
                juce::Rectangle<float> nr (beatToX (n.start), pitchToY (n.pitch), beatToX (n.start + n.length) - beatToX (n.start), rowHeight());
                if (nr.intersects (rubber)) n.selected = true;
                else if (! e.mods.isShiftDown()) n.selected = false;
            }
            break;
        }
        default: break;
    }
    repaint();
}

void PianoRoll::mouseUp (const juce::MouseEvent&)
{
    if (auto* t = track())
        std::sort (t->notes.begin(), t->notes.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
    drag = None;
    dragOrig.clear();
    if (editOpen) { editOpen = false; proc.endEdit(); }
    repaint();
}

void PianoRoll::mouseMove (const juce::MouseEvent& e)
{
    bool edge = false;
    const int hit = hitNote (e.position, edge);
    if (e.position.y < (float) chordH || (getHeight() > 140 && e.position.y > gridArea().getBottom() && e.position.x < (float) keyW))
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    else if (settings.tool == EditSettings::Erase) setMouseCursor (juce::MouseCursor::CrosshairCursor);
    else if (hit >= 0) setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor);
    else setMouseCursor (settings.tool == EditSettings::Select ? juce::MouseCursor::NormalCursor : juce::MouseCursor::CrosshairCursor);
}

void PianoRoll::mouseDoubleClick (const juce::MouseEvent& e)
{
    bool edge = false;
    const int hit = hitNote (e.position, edge);
    if (hit < 0 || settings.tool == EditSettings::Paint) return;
    ensureEditable();
    if (auto* t = track()) t->notes.erase (t->notes.begin() + hit);
    editOpen = false;
    proc.endEdit();
    repaint();
}

void PianoRoll::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float dy = w.deltaY != 0 ? w.deltaY : w.deltaX;
    if (e.mods.isCommandDown() || e.mods.isCtrlDown())
    {
        const double anchor = xToBeat (e.position.x);
        zoomX = juce::jlimit (1.0, 16.0, zoomX * (dy > 0 ? 1.15 : 1.0 / 1.15));
        const double vis = proc.getLoop().lengthBeats() / zoomX;
        const auto a = gridArea();
        scrollX = juce::jlimit (0.0, juce::jmax (0.0, proc.getLoop().lengthBeats() - vis), anchor - (e.position.x - a.getX()) / a.getWidth() * vis);
    }
    else if (e.mods.isShiftDown())
    {
        const int d = dy > 0 ? 2 : -2;
        if (viewLow + d >= 0 && viewHigh + d <= 127) { viewLow += d; viewHigh += d; }
    }
    else if (e.mods.isAltDown())
    {
        const double vis = proc.getLoop().lengthBeats() / zoomX;
        scrollX = juce::jlimit (0.0, juce::jmax (0.0, proc.getLoop().lengthBeats() - vis), scrollX - dy * vis * 0.25);
    }
    else if (onResizeRequest) onResizeRequest (dy);
    repaint();
}

void PianoRoll::deleteSelected()
{
    auto* t = track();
    if (t == nullptr) return;
    proc.beginEdit();
    gen::bakeTransforms (proc.getLoop(), *t);
    t->notes.erase (std::remove_if (t->notes.begin(), t->notes.end(), [] (const Note& n) { return n.selected; }), t->notes.end());
    proc.endEdit();
}

void PianoRoll::selectAllNotes()
{
    if (auto* t = track()) for (auto& n : t->notes) n.selected = true;
    repaint();
}

bool PianoRoll::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { deleteSelected(); return true; }
    if (k == juce::KeyPress ('a', juce::ModifierKeys::commandModifier, 0)) { selectAllNotes(); return true; }
    if (k.getKeyCode() == juce::KeyPress::upKey || k.getKeyCode() == juce::KeyPress::downKey)
    {
        auto* t = track();
        if (t == nullptr) return false;
        const int dir = k.getKeyCode() == juce::KeyPress::upKey ? 1 : -1;
        const auto ks = proc.getLoop().ks();
        proc.beginEdit();
        for (auto& n : t->notes)
            if (n.selected)
                n.pitch = juce::jlimit (0, 127, k.getModifiers().isShiftDown() ? n.pitch + 12 * dir : ks.degreeToMidi (ks.midiToDegree (n.pitch) + dir));
        proc.endEdit();
        return true;
    }
    return false;
}
