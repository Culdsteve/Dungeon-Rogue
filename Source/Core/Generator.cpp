#include "Generator.h"
#include "Mixer.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <map>

namespace dr
{
std::string moodTag (const std::string& mood)
{
    if (mood == "Enchanted Forest") return "forest";
    if (mood == "Wizard's Tower") return "tower";
    if (mood == "Winter Keep") return "winter";
    if (mood == "Tavern") return "tavern";
    if (mood == "Throne Room") return "throne";
    if (mood == "Ruins at Dusk") return "ruins";
    if (mood == "Celestial") return "celestial";
    if (mood == "Cheerful Village") return "cheerful";
    if (mood == "Mysterious Grotto") return "mysterious";
    if (mood == "Nostalgic Hearth") return "nostalgic";
    if (mood == "Epic Quest") return "epic";
    if (mood == "Dreamy Clouds") return "dreamy";
    return "crypt";
}

namespace gen
{
namespace
{
bool isChordal (Role r) { return r == Role::Chords || r == Role::Pads || r == Role::Drone; }

int registerCentre (const Loop& loop, int octave) { return 12 * (octave + 1) + loop.key + 5; }

int fitRegister (int pitch, int centre, int halfSpan = 12)
{
    while (pitch > centre + halfSpan) pitch -= 12;
    while (pitch < centre - halfSpan) pitch += 12;
    return std::clamp (pitch, 0, 127);
}

bool strongBeat (const Loop& loop, double t)
{
    const double inBar = std::fmod (t, loop.barBeats());
    if (loop.tsNum == 6 || loop.tsNum == 12 || loop.tsNum == 9) return std::fmod (inBar, 1.5) < 1e-6;
    return std::fmod (inBar, 2.0) < 1e-6;
}

std::vector<int> voiceLead (std::vector<int> chord, const std::vector<int>& prev, int centre)
{
    std::sort (chord.begin(), chord.end());
    if (chord.empty()) return chord;
    std::vector<std::vector<int>> cands;
    // inversions and octave shifts
    std::vector<int> c = chord;
    for (int inv = 0; inv < (int) chord.size(); ++inv)
    {
        for (int sh : { -12, 0, 12 })
        {
            std::vector<int> x = c;
            for (auto& v : x) v += sh;
            cands.push_back (x);
        }
        c[0] += 12;
        std::sort (c.begin(), c.end());
    }
    auto score = [&] (const std::vector<int>& x)
    {
        double s = 0;
        const double mean = std::accumulate (x.begin(), x.end(), 0.0) / (double) x.size();
        s += std::abs (mean - centre) * 0.6;
        if (! prev.empty())
        {
            for (int v : x)
            {
                int best = 127;
                for (int pv : prev) best = std::min (best, std::abs (pv - v));
                s += best;
            }
        }
        if (x.front() < 28 || x.back() > 100) s += 100;
        return s;
    };
    auto best = std::min_element (cands.begin(), cands.end(), [&] (auto& a, auto& b) { return score (a) < score (b); });
    return *best;
}

double barScale (const Loop& loop) { return loop.barBeats() / 4.0; }

void sortNotes (std::vector<Note>& n)
{
    std::sort (n.begin(), n.end(), [] (const Note& a, const Note& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
}

void clipToLoop (const Loop& loop, std::vector<Note>& notes)
{
    const double L = loop.lengthBeats();
    std::vector<Note> out;
    for (auto n : notes)
    {
        if (n.start >= L - 1e-6 || n.start < 0) continue;
        n.length = std::max (0.05, std::min (n.length, L - n.start));
        n.pitch = std::clamp (n.pitch, 0, 127);
        n.velocity = std::clamp (n.velocity, 1, 127);
        out.push_back (n);
    }
    sortNotes (out);
    // drop duplicates (same pitch and start), keeping the longer note
    notes.clear();
    for (auto& n : out)
    {
        if (! notes.empty() && notes.back().pitch == n.pitch && std::abs (notes.back().start - n.start) < 1e-6)
        {
            notes.back().length = std::max (notes.back().length, n.length);
            continue;
        }
        bool dup = false;
        for (auto it = notes.rbegin(); it != notes.rend() && std::abs (it->start - n.start) < 1e-6; ++it)
            if (it->pitch == n.pitch) { it->length = std::max (it->length, n.length); dup = true; break; }
        if (! dup) notes.push_back (n);
    }
}
} // namespace

//==============================================================================
std::vector<Note> renderPart (const Loop& loop, const PartPreset& p, uint32_t seed)
{
    Rng rng (seed);
    std::vector<Note> out;
    const auto ks = loop.ks();
    const auto pks = ks.parentKs();
    const double L = loop.lengthBeats();
    const double sc = barScale (loop);
    const int centre = registerCentre (loop, p.octave);

    if (p.kind == PresetKind::Motif)
    {
        const double cycle = p.lengthBeats * sc;
        const int cycles = (int) std::ceil (L / cycle - 1e-9);
        for (int c = 0; c < cycles; ++c)
        {
            const double base = c * cycle;
            const bool lastCycle = c == cycles - 1;
            for (size_t i = 0; i < p.notes.size(); ++i)
            {
                const auto& mn = p.notes[i];
                Note n;
                n.start = base + mn.start * sc;
                if (n.start >= L - 1e-6) continue;
                n.length = mn.length * sc * (p.role == Role::Rhythm ? 1.0 : 0.98);
                const auto& chord = loop.chordAt (n.start + 1e-6);
                int deg = chord.degree + mn.deg;
                // gentle variation on repeats (weak beats only) for melodic roles
                if (c % 2 == 1 && p.role != Role::Rhythm && p.role != Role::Bass && ! strongBeat (loop, n.start) && rng.chance (0.3 + loop.complexity * 0.3))
                    deg += rng.chance (0.5) ? 1 : -1;
                int pitch = ks.snap (pks.degreeToMidi (deg, p.octave)) ;
                if (chord.accidental != 0 && mn.deg == 0) pitch = ks.chordRootMidi (chord, p.octave);
                if (strongBeat (loop, n.start) && p.role != Role::Rhythm) pitch = ks.nearestChordTone (chord, pitch);
                if (p.role == Role::Bass || p.role == Role::Rhythm)
                    pitch = fitRegister (pitch, centre - 2, 7);
                else
                    pitch = fitRegister (pitch, centre, 12);
                n.pitch = pitch;
                n.velocity = std::clamp (mn.velocity + rng.range (-6, 6), 30, 127);
                out.push_back (n);
            }
            (void) lastCycle;
        }
        // echo space: melodic lines often stop short of the chord change so delays/echoes can be heard
        if (p.role == Role::Melody || p.role == Role::Counter)
        {
            sortNotes (out);
            std::vector<Note> kept;
            int spanNo = 0; double lastSpan = -1;
            for (auto n : out)
            {
                const auto sp = loop.spanAt (n.start + 1e-6);
                if (sp.start != lastSpan) { lastSpan = sp.start; ++spanNo; }
                const double spanEnd = sp.start + sp.length;
                const double gap = std::min (1.0, sp.length * 0.25);
                const bool breathe = (spanNo % 2 == 0) || rng.chance (0.35);
                if (breathe && sp.length >= 2.0)
                {
                    if (n.start >= spanEnd - gap - 1e-6 && n.start > sp.start + 1e-6) continue;   // drop notes in the gap
                    if (n.start + n.length > spanEnd - gap) n.length = std::max (0.25, spanEnd - gap - n.start);
                }
                kept.push_back (n);
            }
            out = kept;
        }
        // resolve the phrase: last melodic note goes to a chord tone of the final chord
        if (! out.empty() && (p.role == Role::Melody || p.role == Role::Counter))
        {
            sortNotes (out);
            auto& last = out.back();
            last.pitch = ks.nearestChordTone (loop.chordAt (last.start), last.pitch);
        }
    }
    else if (p.kind == PresetKind::ChordHits || p.kind == PresetKind::Drone)
    {
        std::vector<int> prev;
        const bool pedal = p.kind == PresetKind::Drone && ! p.relativeToChord;
        auto spans = loop.chordSpans();
        if (pedal) spans = { { 0.0, L, 0 } };
        for (const auto& sp : spans)
        {
            const double segStart = sp.start;
            const double span = sp.length;
            const ChordSym chord = pedal ? ChordSym() : (loop.progression.empty() ? ChordSym() : loop.progression[(size_t) sp.index]);
            std::vector<int> tones;
            for (int idx : p.voicing) tones.push_back (ks.chordTone (chord, idx, p.octave));
            if (p.kind == PresetKind::ChordHits) tones = voiceLead (tones, prev, centre);
            prev = tones;
            std::vector<std::pair<double, double>> hits;
            if (p.kind == PresetKind::Drone)
                hits.push_back ({ segStart, pedal ? L : span });
            else if (p.relativeToChord)
                for (auto& h : p.notes) hits.push_back ({ segStart + h.start * span, h.length * span });
            else
            {
                const double cycle = p.lengthBeats * sc;
                for (double b = 0; b < span - 1e-6; b += cycle)
                    for (auto& h : p.notes)
                        if (b + h.start * sc < span - 1e-6)
                            hits.push_back ({ segStart + b + h.start * sc, std::min (h.length * sc, span - b - h.start * sc) });
            }
            for (size_t h = 0; h < hits.size(); ++h)
                for (int t : tones)
                {
                    Note n;
                    n.start = hits[h].first;
                    n.length = hits[h].second * 0.98;
                    n.pitch = t;
                    const int baseVel = p.notes.empty() ? 90 : p.notes[h % p.notes.size()].velocity;
                    n.velocity = std::clamp (baseVel + rng.range (-4, 4), 30, 127);
                    out.push_back (n);
                }
        }
    }
    else if (p.kind == PresetKind::Arp)
    {
        int idx = 0; double lastSpan = -1; int spanCount = 0;
        const double step = p.step;
        for (double t = 0; t < L - 1e-6; t += step)
        {
            const auto sp = loop.spanAt (t + 1e-6);
            if (sp.start != lastSpan) { idx = 0; lastSpan = sp.start; ++spanCount; }
            // leave a breath before every second chord change so echoes and delays ring out
            if (spanCount % 2 == 0 && sp.length >= 2.0 && t >= sp.start + sp.length - std::max (step, 1.0) - 1e-6) { ++idx; continue; }
            const auto& chord = loop.chordAt (t + 1e-6);
            Note n;
            n.start = t;
            n.length = step * p.gate;
            n.pitch = fitRegister (ks.chordTone (chord, p.seq[(size_t) (idx % (int) p.seq.size())], p.octave), centre + 5, 14);
            n.velocity = std::clamp ((idx % (int) p.seq.size() == 0 ? 96 : 80) + rng.range (-5, 5), 30, 127);
            out.push_back (n);
            ++idx;
        }
    }
    clipToLoop (loop, out);
    return out;
}

void generateTrack (Loop& loop, Track& t, const std::string& presetName, uint32_t seed)
{
    auto& lib = PresetLibrary::get();
    const PartPreset* p = lib.findPart (presetName);
    if (p == nullptr || p->role != t.role)
    {
        auto list = lib.partsFor (t.role);
        if (list.empty()) return;
        p = list.front();
    }
    t.preset = p->name;
    t.seed = seed;
    t.notes = renderPart (loop, *p, seed);
}

std::string randomPresetName (Role r, Rng& rng, float complexity, const std::string& mood)
{
    auto list = PresetLibrary::get().partsFor (r);
    std::string prefer;
    if (auto* m = PresetLibrary::get().findMood (mood)) prefer = m->presetTags;
    if (list.empty()) return {};
    // weight presets toward the requested complexity (0..1 -> 0..2)
    const double target = complexity * 2.0;
    std::vector<double> w;
    double total = 0;
    for (auto* p : list)
    {
        const double d = std::abs (p->complexity - target);
        double x = std::exp (-d * d * 1.2);
        bool special = false, match = false;
        for (const char* tg : { "bright", "epic", "dreamy", "mysterious" })
            if (p->tags.find (tg) != std::string::npos)
            {
                special = true;
                if (prefer.find (tg) != std::string::npos) match = true;
            }
        if (match) x *= 5.0;                       // strongly prefer presets written for this mood
        else if (special && prefer.empty()) x *= 0.15; // dark moods rarely pick cheerful content
        else if (special) x *= 0.5;
        w.push_back (x); total += x;
    }
    double pick = rng.uni() * total;
    for (size_t i = 0; i < list.size(); ++i)
    {
        pick -= w[i];
        if (pick <= 0) return list[i]->name;
    }
    return list.back()->name;
}

Track makeTrack (Role r, const std::string& mood)
{
    static const uint32_t colours[] = { 0xffe8c547, 0xff7fd6c2, 0xffd98ad6, 0xff8fb8ff, 0xffff9966, 0xffb6e388, 0xffff6f7d, 0xffc9b6ff };
    Track t;
    t.role = r;
    t.name = roleName (r);
    t.colour = colours[(int) r % 8];
    if (auto* sp = findFactoryPatch (defaultPatchFor (r, mood))) t.patch = *sp;
    t.volume = 1.0f;   // fader at unity; levels come from the trim (gain staging)
    t.mix.eq = eqPresetForRole (r);
    t.mix.comp = compPresetForRole (r);
    t.mix.trimDb = r == Role::Drone ? -12.0f : r == Role::Pads ? -11.0f : r == Role::Melody ? -8.0f : -10.0f;
    return t;
}

void randomPresetForTrack (Loop& loop, Track& t, uint32_t seed)
{
    Rng rng (seed);
    generateTrack (loop, t, randomPresetName (t.role, rng, loop.complexity, loop.mood), rng.next());
}

//==============================================================================
void reroll (Loop& loop, Track& t, uint32_t seed, double amount)
{
    Rng rng (seed);
    auto& lib = PresetLibrary::get();
    const auto ks = loop.ks();
    bakeTransforms (loop, t);

    if (isChordal (t.role) || t.role == Role::Arp)
    {
        // pick a sibling preset sharing the same rhythm / rate but with a new voicing or shape
        const PartPreset* cur = lib.findPart (t.preset);
        if (cur != nullptr)
        {
            std::vector<const PartPreset*> sib;
            for (auto* p : lib.partsFor (t.role))
            {
                if (p == cur) continue;
                bool same = p->kind == cur->kind && p->relativeToChord == cur->relativeToChord;
                if (same && p->kind == PresetKind::Arp) same = std::abs (p->step - cur->step) < 1e-6 && std::abs (p->gate - cur->gate) < 1e-6;
                else if (same && p->notes.size() == cur->notes.size())
                    for (size_t i = 0; i < p->notes.size(); ++i)
                        same = same && std::abs (p->notes[i].start - cur->notes[i].start) < 1e-6 && std::abs (p->notes[i].length - cur->notes[i].length) < 1e-6;
                else if (same && p->kind != PresetKind::Drone) same = false;
                if (same) sib.push_back (p);
            }
            if (! sib.empty())
            {
                generateTrack (loop, t, rng.pick (sib)->name, rng.next());
                return;
            }
        }
        if (t.notes.empty()) { randomPresetForTrack (loop, t, rng.next()); return; }
        // fallback: re-voice existing chords by moving one voice per chord
        for (auto& n : t.notes)
            if (rng.chance (amount * 0.4))
                n.pitch = ks.nearestChordTone (loop.chordAt (n.start), n.pitch + (rng.chance (0.5) ? 2 : -2));
        return;
    }

    if (t.notes.empty()) { randomPresetForTrack (loop, t, rng.next()); return; }

    // melodic roles: keep timing, register and contour, mutate pitches gently
    int lo = 127, hi = 0;
    for (auto& n : t.notes) { lo = std::min (lo, n.pitch); hi = std::max (hi, n.pitch); }
    sortNotes (t.notes);
    for (size_t i = 0; i < t.notes.size(); ++i)
    {
        auto& n = t.notes[i];
        const auto& chord = loop.chordAt (n.start + 1e-6);
        const bool strong = strongBeat (loop, n.start);
        if (t.role == Role::Rhythm)
        {
            if (rng.chance (amount * 0.5)) n.pitch = ks.chordRootMidi (chord, 2) + (rng.chance (0.3) ? 7 : 0);
            n.velocity = std::clamp (n.velocity + rng.range (-12, 12), 40, 127);
            continue;
        }
        if (! rng.chance (amount)) continue;
        int d = ks.midiToDegree (n.pitch);
        const int r = rng.range (0, 9);
        d += (r < 4 ? 1 : r < 8 ? -1 : (r == 8 ? 2 : -2));
        int p = ks.degreeToMidi (d);
        if (strong || t.role == Role::Bass) p = ks.nearestChordTone (chord, p);
        p = std::clamp (p, lo - 2, hi + 2);
        n.pitch = ks.snap (p);
        if (rng.chance (0.25)) n.velocity = std::clamp (n.velocity + rng.range (-10, 10), 30, 127);
    }
    // occasionally split or merge a note for rhythmic freshness while keeping density close
    if (t.role == Role::Melody || t.role == Role::Counter)
    {
        std::vector<Note> out;
        for (size_t i = 0; i < t.notes.size(); ++i)
        {
            auto n = t.notes[i];
            if (n.length >= 1.0 && rng.chance (amount * 0.12))
            {
                Note a = n, b = n;
                a.length = n.length * 0.5; b.start = n.start + a.length; b.length = a.length;
                b.pitch = ks.degreeToMidi (ks.midiToDegree (n.pitch) + (rng.chance (0.5) ? 1 : -1));
                out.push_back (a); out.push_back (b);
            }
            else out.push_back (n);
        }
        t.notes = out;
    }
    t.seed = seed;
    clipToLoop (loop, t.notes);
}

//==============================================================================
void applyRhythm (Loop& loop, Track& t, const RhythmPreset& r)
{
    bakeTransforms (loop, t);
    if (t.notes.empty()) return;
    sortNotes (t.notes);
    // group simultaneous notes
    std::vector<std::pair<double, std::vector<int>>> groups;
    for (auto& n : t.notes)
    {
        if (groups.empty() || std::abs (groups.back().first - n.start) > 1e-3) groups.push_back ({ n.start, {} });
        groups.back().second.push_back (n.pitch);
    }
    const double sc = barScale (loop);
    const double L = loop.lengthBeats();
    std::vector<Note> out;
    size_t cursor = 0;
    for (double bar = 0; bar < L - 1e-6; bar += loop.barBeats())
        for (size_t h = 0; h < r.hits.size(); ++h)
        {
            const double st = bar + r.hits[h].first * sc;
            if (st >= L - 1e-6) continue;
            // the group sounding at this time (latest group starting at or before st)
            while (cursor + 1 < groups.size() && groups[cursor + 1].first <= st + 1e-6) ++cursor;
            for (int pitch : groups[cursor].second)
            {
                Note n;
                n.pitch = pitch; n.start = st; n.length = r.hits[h].second * sc * 0.97;
                n.velocity = h < r.accents.size() ? r.accents[h] : 96;
                out.push_back (n);
            }
        }
    t.notes = out;
    t.rhythm = r.name;
    clipToLoop (loop, t.notes);
}

void setNoteLengths (Loop& loop, Track& t, double len)
{
    bakeTransforms (loop, t);
    // re-grid: one onset per `len` step, keeping the pitches sounding at each step
    sortNotes (t.notes);
    if (t.notes.empty()) return;
    std::vector<Note> out;
    const double L = loop.lengthBeats();
    for (double s = 0; s < L - 1e-6; s += len)
    {
        std::vector<Note> sounding;
        for (auto& n : t.notes)
            if (n.start <= s + 1e-6 && n.start + n.length > s + 1e-6) sounding.push_back (n);
        if (sounding.empty())
        {
            // use the most recent onset before s, if any
            const Note* lastN = nullptr;
            for (auto& n : t.notes) if (n.start <= s + 1e-6) lastN = &n;
            if (lastN == nullptr) continue;
            for (auto& n : t.notes) if (std::abs (n.start - lastN->start) < 1e-3) sounding.push_back (n);
        }
        for (auto n : sounding) { n.start = s; n.length = len * 0.98; out.push_back (n); }
    }
    t.notes = out;
    clipToLoop (loop, t.notes);
}

void octave (Track& t, int dir)
{
    for (auto& n : t.notes) n.pitch = std::clamp (n.pitch + 12 * dir, 0, 127);
}

void quantize (Track& t, double grid, double strength)
{
    if (grid <= 0) return;
    for (auto& n : t.notes)
    {
        const double q = std::round (n.start / grid) * grid;
        n.start = std::max (0.0, n.start + (q - n.start) * strength);
        const double ql = std::max (grid, std::round (n.length / grid) * grid);
        n.length = n.length + (ql - n.length) * strength;
    }
    sortNotes (t.notes);
}

void humanize (Track& t, uint32_t seed, double timing, int vel)
{
    Rng rng (seed);
    for (auto& n : t.notes)
    {
        n.start = std::max (0.0, n.start + (rng.uni() * 2 - 1) * timing);
        n.velocity = std::clamp (n.velocity + rng.range (-vel, vel), 1, 127);
    }
    sortNotes (t.notes);
}

void bakeTransforms (const Loop& loop, Track& t)
{
    if (std::abs (t.range - 1.0) < 1e-3 && std::abs (t.density - 0.5) < 1e-3 && ! (loop.strumOn && t.strum > 1e-3)) return;
    t.notes = effectiveNotes (loop, t);
    t.range = 1.0; t.density = 0.5; t.strum = 0.0;
}

//==============================================================================
void changeKeyScale (Loop& loop, int key, int scale)
{
    const KeyScale oldKs = loop.ks();
    KeyScale nk { floorMod (key, 12), std::clamp (scale, 0, (int) scales().size() - 1) };
    int shift = floorMod (nk.root - oldKs.root, 12);
    if (shift > 6) shift -= 12;
    const int correction = shift - (nk.root - oldKs.root);
    for (auto& t : loop.tracks)
        for (auto& n : t.notes)
        {
            const int d = oldKs.midiToDegree (n.pitch);
            const int nd = mapDegreeBetweenScales (d, oldKs.size(), nk.size());
            n.pitch = std::clamp (nk.degreeToMidi (nd) + correction, 0, 127);
        }
    loop.key = nk.root; loop.scale = nk.scale;
    // chordal roles: make sure altered chord tones match the (possibly altered) chords
    for (auto& t : loop.tracks)
        if (isChordal (t.role))
            for (auto& n : t.notes) n.pitch = loop.ks().nearestChordTone (loop.chordAt (n.start + 1e-6), n.pitch);
}

void changeTimeSig (Loop& loop, int num, int den)
{
    const double oldBar = loop.barBeats();
    loop.tsNum = std::clamp (num, 1, 16);
    loop.tsDen = (den == 2 || den == 4 || den == 8 || den == 16) ? den : 4;
    const double newBar = loop.barBeats();
    const double f = newBar / oldBar;
    for (auto& t : loop.tracks)
    {
        for (auto& n : t.notes)
        {
            const double bar = std::floor (n.start / oldBar + 1e-9);
            const double pos = n.start - bar * oldBar;
            n.start = bar * newBar + std::round (pos * f * 24.0) / 24.0;
            n.length = std::max (1.0 / 24.0, std::round (n.length * f * 24.0) / 24.0);
        }
        clipToLoop (loop, t.notes);
    }
}

void changeProgression (Loop& loop, const std::vector<ChordSym>& prog, const std::string& name)
{
    if (prog.empty()) return;
    Loop old = loop;
    loop.progression = prog;
    loop.progressionName = name;
    // keep the loop a whole number of progression passes
    int wantBars = loop.bars;
    if (loop.hasChordDurations())
        wantBars = barsForProgression (loop.autoLength ? loop.targetSeconds : loop.seconds(), loop.bpm, loop.barBeats(), loop.progressionBeats());
    else if (loop.bars % (int) prog.size() != 0)
        wantBars = barsForSeconds (loop.seconds(), loop.bpm, loop.barBeats(), (int) prog.size());
    if (wantBars != loop.bars)
    {
        int bars = wantBars;
        setBars (loop, bars);
        old.bars = loop.bars;
        old.tracks = loop.tracks;
    }
    const auto ks = loop.ks();
    for (auto& t : loop.tracks)
    {
        if (t.locked) continue;
        for (auto& n : t.notes)
        {
            const auto& oc = old.chordAt (n.start + 1e-6);
            const auto& nc = loop.chordAt (n.start + 1e-6);
            int shift = nc.degree - oc.degree;
            if (shift > 3) shift -= 7;
            if (shift < -3) shift += 7;
            const auto pks = ks.parentKs();
            int d = pks.midiToDegree (n.pitch);
            int p = ks.snap (pks.degreeToMidi (d + shift));
            if (isChordal (t.role) || t.role == Role::Arp || t.role == Role::Bass || strongBeat (loop, n.start))
                p = ks.nearestChordTone (nc, p);
            n.pitch = std::clamp (p, 0, 127);
        }
    }
}

void setBars (Loop& loop, int bars)
{
    bars = std::clamp (bars, 1, 256);
    const double oldLen = loop.lengthBeats();
    loop.bars = bars;
    const double newLen = loop.lengthBeats();
    for (auto& t : loop.tracks)
    {
        if (newLen > oldLen + 1e-6 && ! t.notes.empty())
        {
            std::vector<Note> out;
            for (double off = 0; off < newLen - 1e-6; off += oldLen)
                for (auto n : t.notes) { n.start += off; out.push_back (n); }
            t.notes = out;
        }
        clipToLoop (loop, t.notes);
    }
}

void changeBpm (Loop& loop, double bpm)
{
    loop.bpm = std::clamp (bpm, 20.0, 300.0);
    if (loop.autoLength)
    {
        const int bars = autoBars (loop);
        if (bars != loop.bars)
        {
            // regenerate unlocked preset-based tracks so phrases fit the new length; tile others
            setBars (loop, bars);
            for (auto& t : loop.tracks)
                if (! t.locked && ! t.preset.empty() && PresetLibrary::get().findPart (t.preset) != nullptr)
                    generateTrack (loop, t, t.preset, t.seed);
        }
    }
}

//==============================================================================
void randomKey (Loop& loop, Rng& rng)
{
    static const std::vector<int> favoured = { 2, 4, 9, 0, 7, 5, 11, 3, 10, 6, 1, 8 };
    int k = rng.chance (0.7) ? favoured[(size_t) rng.range (0, 5)] : rng.range (0, 11);
    if (k == loop.key) k = (k + 5) % 12;
    changeKeyScale (loop, k, loop.scale);
}

void randomScale (Loop& loop, Rng& rng)
{
    int s = loop.scale;
    if (auto* m = PresetLibrary::get().findMood (loop.mood); m != nullptr && rng.chance (0.8))
    {
        std::vector<int> idx;
        for (auto& n : m->scales) if (int i = scaleIndex (n); i >= 0) idx.push_back (i);
        if (! idx.empty()) s = rng.pick (idx);
    }
    else s = rng.range (0, (int) scales().size() - 1);
    changeKeyScale (loop, loop.key, s);
}

void randomBpm (Loop& loop, Rng& rng)
{
    double lo = 50, hi = 90;
    if (auto* m = PresetLibrary::get().findMood (loop.mood)) { lo = m->bpmLo; hi = m->bpmHi; }
    changeBpm (loop, std::round (lo + rng.uni() * (hi - lo)));
}

void randomTimeSig (Loop& loop, Rng& rng)
{
    std::vector<int> ts = { 404, 304, 608, 504, 708, 1208 };
    if (auto* m = PresetLibrary::get().findMood (loop.mood); m != nullptr && rng.chance (0.75)) ts = m->timeSigs;
    const int v = rng.pick (ts);
    changeTimeSig (loop, v / 100, v % 100);
}

void randomProgression (Loop& loop, Rng& rng)
{
    auto& lib = PresetLibrary::get();
    const auto tag = moodTag (loop.mood);
    std::vector<const ProgressionPreset*> c;
    for (auto& p : lib.progressions)
        if (p.moods.find (tag) != std::string::npos) c.push_back (&p);
    if (c.empty() || rng.chance (0.2))
        for (auto& p : lib.progressions) c.push_back (&p);
    const auto* p = rng.pick (c);
    auto prog = parseProgression (p->text);
    // vary the number of chords: sometimes a short 2-3 chord fragment, sometimes doubled
    if (prog.size() >= 4 && rng.chance (0.3)) prog.resize ((size_t) rng.range (2, 3));
    assignChordDurations (prog, rng, loop.barBeats(), loop.complexity);
    changeProgression (loop, prog, p->name);
}

void assignChordDurations (std::vector<ChordSym>& prog, Rng& rng, double barBeats, float complexity)
{
    if (prog.empty()) return;
    const size_t n = prog.size();
    // harmonic rhythm patterns in bars
    std::vector<std::vector<double>> options;
    options.push_back (std::vector<double> (n, 1.0));
    options.push_back (std::vector<double> (n, 2.0));
    if (n <= 3) options.push_back (std::vector<double> (n, 4.0));
    if (n % 2 == 0 && complexity > 0.3f) options.push_back (std::vector<double> (n, 0.5));
    if (n >= 3)
    {
        std::vector<double> a (n, 1.0); a[0] = 2.0; options.push_back (a);                 // 2 + 1 + 1 ...
        std::vector<double> b (n, 1.0); b[n - 1] = 2.0; options.push_back (b);             // ... 1 + 2
        std::vector<double> c (n, 2.0); c[n - 2] = 1.0; c[n - 1] = 1.0; options.push_back (c); // 2 2 1 1
    }
    if (n == 2) { options.push_back ({ 3.0, 1.0 }); options.push_back ({ 1.5, 0.5 }); }
    if (n % 2 == 0 && n >= 4)
    {
        std::vector<double> d;
        for (size_t i = 0; i < n; ++i) d.push_back (i % 2 == 0 ? 1.5 : 0.5);             // anticipations
        options.push_back (d);
    }
    auto pat = rng.pick (options);
    double total = 0;
    for (auto v : pat) total += v;
    const double frac = total - std::floor (total);
    if (frac > 1e-6) pat.back() += 1.0 - frac;   // keep the progression a whole number of bars
    for (size_t i = 0; i < n; ++i) prog[i].beats = pat[i] * barBeats;
}

int autoBars (const Loop& loop)
{
    if (loop.hasChordDurations())
        return barsForProgression (loop.targetSeconds, loop.bpm, loop.barBeats(), loop.progressionBeats());
    return barsForSeconds (loop.targetSeconds, loop.bpm, loop.barBeats(), (int) loop.progression.size());
}

void randomMood (Loop& loop, Rng& rng)
{
    loop.mood = rng.pick (PresetLibrary::get().moodNames());
}

Loop newLoop (const std::string& mood, uint32_t seed, float complexity)
{
    Rng rng (seed);
    auto& lib = PresetLibrary::get();
    const auto* m = lib.findMood (mood);
    if (m == nullptr) m = &lib.moods.front();
    Loop loop;
    loop.mood = m->name;
    loop.seed = seed;
    loop.complexity = complexity;
    std::vector<int> scl;
    for (auto& n : m->scales) if (int i = scaleIndex (n); i >= 0) scl.push_back (i);
    loop.scale = scl.empty() ? 1 : rng.pick (scl);
    static const std::vector<int> keys = { 2, 4, 9, 0, 7, 5, 11, 3 };
    loop.key = rng.pick (keys);
    loop.bpm = std::round (m->bpmLo + rng.uni() * (m->bpmHi - m->bpmLo));
    const int ts = rng.pick (m->timeSigs);
    loop.tsNum = ts / 100; loop.tsDen = ts % 100;

    const auto tag = moodTag (m->name);
    std::vector<const ProgressionPreset*> c;
    for (auto& p : lib.progressions) if (p.moods.find (tag) != std::string::npos) c.push_back (&p);
    const auto* prog = c.empty() ? &lib.progressions.front() : rng.pick (c);
    loop.progression = parseProgression (prog->text);
    if (loop.progression.size() >= 4 && rng.chance (0.25)) loop.progression.resize ((size_t) rng.range (2, 3));
    assignChordDurations (loop.progression, rng, loop.barBeats(), complexity);
    loop.progressionName = prog->name;
    loop.bars = autoBars (loop);
    loop.name = loopName (m->name, rng.next());

    const int count = complexity < 0.34f ? 3 : complexity < 0.67f ? 4 : 5;
    for (int i = 0; i < count && i < (int) m->roles.size(); ++i)
    {
        Track t = makeTrack (m->roles[(size_t) i], m->name);
        if (i < (int) m->patches.size())
            if (auto* sp = findFactoryPatch (m->patches[(size_t) i])) t.patch = *sp;
        t.selected = i == 0;
        generateTrack (loop, t, randomPresetName (t.role, rng, complexity, loop.mood), rng.next());
        loop.tracks.push_back (t);
    }
    return loop;
}

void bigDice (Loop& loop, uint32_t seed)
{
    Rng rng (loop.seedLocked ? loop.seed : seed);
    if (! loop.seedLocked) loop.seed = seed;
    randomScale (loop, rng);
    randomKey (loop, rng);
    randomTimeSig (loop, rng);
    randomBpm (loop, rng);
    randomProgression (loop, rng);
    loop.name = loopName (loop.mood, rng.next());
    for (auto& t : loop.tracks)
    {
        if (t.locked) continue;
        t.range = 1.0; t.density = 0.5; t.strum = 0.0;
        generateTrack (loop, t, randomPresetName (t.role, rng, loop.complexity, loop.mood), rng.next());
    }
}

Loop variation (const Loop& src, uint32_t seed)
{
    Loop v = src;
    Rng rng (seed);
    for (auto& t : v.tracks)
        if (! t.locked && t.role != Role::Drone && t.role != Role::Rhythm)
            reroll (v, t, rng.next(), t.role == Role::Melody ? 0.35 : 0.2);   // pads/chords get a new voicing
    v.name = src.name + " (Variation)";
    return v;
}

//==============================================================================
namespace
{
struct ChordShape { const char* name; bool semis; std::vector<int> v; };
const std::vector<ChordShape>& chordShapes()
{
    static const std::vector<ChordShape> c = {
        { "Triad", false, { 0, 2, 4 } }, { "7th", false, { 0, 2, 4, 6 } }, { "Sus2", false, { 0, 1, 4 } }, { "Sus4", false, { 0, 3, 4 } },
        { "Power", false, { 0, 4, 7 } }, { "Add9", false, { 0, 2, 4, 8 } }, { "Octaves", false, { 0, 7 } }, { "6th", false, { 0, 2, 4, 5 } },
        { "9th", false, { 0, 2, 4, 6, 8 } }, { "Maj7", true, { 0, 4, 7, 11 } }, { "Min7", true, { 0, 3, 7, 10 } }, { "Add11", false, { 0, 2, 4, 10 } },
        { "6/9", false, { 0, 2, 4, 5, 8 } }, { "Quartal", false, { 0, 3, 6, 9 } }, { "1st Inversion", false, { 2, 4, 7 } }, { "2nd Inversion", false, { 4, 7, 9 } },
        { "Open Spread", false, { 0, 4, 9 } }, { "Cluster", false, { 0, 1, 2 } }, { "Drop-2", false, { -3, 0, 2, 6 } },
    };
    return c;
}
} // namespace

const char* chordTypeName (int t)
{
    return chordShapes()[(size_t) std::clamp (t, 0, (int) NumChordTypes - 1)].name;
}

int chordPitches (const KeyScale& ks, int root, int type, int* out)
{
    const auto& sh = chordShapes()[(size_t) std::clamp (type, 0, (int) NumChordTypes - 1)];
    const int d = ks.midiToDegree (root);
    const int n7 = ks.size();
    int count = 0;
    for (int k : sh.v)
    {
        if (count >= 6) break;
        int p = sh.semis ? root + k : ks.degreeToMidi (d + (int) std::lround (k * n7 / 7.0));
        out[count++] = std::clamp (p, 0, 127);
    }
    return count;
}

std::vector<Note> chordify (const Loop& loop, const Note& n, int type)
{
    int ps[6];
    const int c = chordPitches (loop.ks(), n.pitch, type, ps);
    std::vector<Note> out;
    for (int i = 0; i < c; ++i) { Note x = n; x.pitch = ps[i]; out.push_back (x); }
    return out;
}

void chordifyTrack (Loop& loop, Track& t, int type)
{
    bakeTransforms (loop, t);
    sortNotes (t.notes);
    std::vector<Note> out;
    size_t i = 0;
    while (i < t.notes.size())
    {
        size_t j = i;
        Note low = t.notes[i];
        while (j < t.notes.size() && std::abs (t.notes[j].start - t.notes[i].start) < 1e-3)
        {
            if (t.notes[j].pitch < low.pitch) low = t.notes[j];
            low.length = std::max (low.length, t.notes[j].length);
            ++j;
        }
        for (auto& c : chordify (loop, low, type)) out.push_back (c);
        i = j;
    }
    t.notes = out;
    clipToLoop (loop, t.notes);
}

//==============================================================================
std::string loopName (const std::string& mood, uint32_t seed)
{
    Rng rng (seed * 7919u + 13u);
    struct Words { std::vector<const char*> a, n; };
    static const std::map<std::string, Words> words = {
        { "crypt", { { "Ashen", "Hollow", "Silent", "Forsaken", "Pale", "Sunken", "Weeping", "Cold" }, { "Ossuary", "Crypt", "Catacomb", "Reliquary", "Tomb", "Vault", "Sepulchre", "Barrow" } } },
        { "forest", { { "Mossy", "Elder", "Whispering", "Hidden", "Moss-Lit", "Fern", "Twilit" }, { "Glade", "Grove", "Thicket", "Hollow", "Bower", "Wildwood", "Clearing" } } },
        { "tower", { { "Arcane", "Starbound", "Runed", "Gilded", "Spiral", "Astral" }, { "Spire", "Study", "Observatory", "Sanctum", "Library", "Athenaeum" } } },
        { "winter", { { "Frozen", "Frostbound", "Snowbound", "Icy", "Pale", "Silver" }, { "Keep", "Battlement", "Watch", "Pass", "Hall", "Rampart" } } },
        { "tavern", { { "Merry", "Crooked", "Golden", "Rowdy", "Smoky" }, { "Tankard", "Hearth", "Inn", "Cellar", "Jig" } } },
        { "throne", { { "Gilded", "Royal", "Crimson", "Ancient", "Sovereign" }, { "Throne", "Banner", "Court", "Decree", "Crown" } } },
        { "ruins", { { "Fallen", "Broken", "Forgotten", "Dusky", "Crumbling" }, { "Citadel", "Shrine", "Aqueduct", "Colonnade", "Archway" } } },
        { "celestial", { { "Starlit", "Celestial", "Radiant", "Lunar", "Astral" }, { "Gate", "Choir", "Bridge", "Firmament", "Halo" } } },
        { "cheerful", { { "Sunny", "Merry", "Jolly", "Bright", "Golden", "Honeyed", "Dancing" }, { "Market", "Meadow", "Maypole", "Village", "Orchard", "Fair", "Mill" } } },
        { "mysterious", { { "Veiled", "Hidden", "Whispering", "Shrouded", "Cryptic", "Moonless" }, { "Grotto", "Door", "Riddle", "Oracle", "Labyrinth", "Well" } } },
        { "nostalgic", { { "Faded", "Old", "Autumn", "Distant", "Sepia", "Gentle" }, { "Hearth", "Letter", "Photograph", "Lane", "Porch", "Carousel" } } },
        { "epic", { { "Valiant", "Thundering", "Mighty", "Undying", "Blazing", "Iron" }, { "Quest", "Siege", "Oath", "Crusade", "Vanguard", "Legend" } } },
        { "dreamy", { { "Drifting", "Silken", "Floating", "Hazy", "Velvet", "Sleepy" }, { "Clouds", "Lanterns", "Lullaby", "Daydream", "Skies", "Petals" } } },
    };
    auto it = words.find (moodTag (mood));
    const auto& w = it != words.end() ? it->second : words.at ("crypt");
    return std::string (rng.pick (w.a)) + " " + rng.pick (w.n);
}

//==============================================================================
static int roleRank (Role r)
{
    // order instruments enter in (intro) / leave in reverse (ending)
    switch (r)
    {
        case Role::Drone: return 0;
        case Role::Pads: return 1;
        case Role::Bass: return 2;
        case Role::Chords: return 3;
        case Role::Arp: return 4;
        case Role::Rhythm: return 5;
        case Role::Counter: return 6;
        case Role::Melody: return 7;
        default: return 4;
    }
}

void applyLoopType (Loop& loop, LoopType type, uint32_t seed)
{
    Rng rng (seed);
    loop.loopType = type;
    const double L = loop.lengthBeats();
    auto scaleVel = [] (Note& n, double f) { n.velocity = std::clamp ((int) std::lround (n.velocity * f), 1, 127); };
    auto thin = [&] (Track& t, double keep, bool weakOnly)
    {
        std::vector<Note> out;
        for (auto& n : t.notes)
        {
            const bool strong = std::fmod (n.start, loop.barBeats()) < 1e-6 || std::fmod (n.start, 2.0) < 1e-6;
            if ((weakOnly && strong) || rng.chance (keep)) out.push_back (n);
        }
        t.notes = out;
    };
    for (auto& t : loop.tracks) bakeTransforms (loop, t);

    switch (type)
    {
        case LoopType::Intro:
        {
            // instruments enter one by one (drone/pads first, melody last) and fade in
            int maxRank = 0;
            for (auto& t : loop.tracks) maxRank = std::max (maxRank, roleRank (t.role));
            for (auto& t : loop.tracks)
            {
                const double enter = maxRank > 0 ? std::floor ((double) roleRank (t.role) / (maxRank + 1) * loop.bars * 0.75) * loop.barBeats() : 0.0;
                std::vector<Note> out;
                for (auto n : t.notes)
                {
                    if (n.start < enter - 1e-6) continue;
                    scaleVel (n, 0.45 + 0.55 * std::min (1.0, n.start / (L * 0.6)));
                    out.push_back (n);
                }
                t.notes = out;
                if (t.role == Role::Melody || t.role == Role::Arp) thin (t, 0.65, true);
            }
            break;
        }
        case LoopType::Verse:
            for (auto& t : loop.tracks)
            {
                for (auto& n : t.notes) scaleVel (n, 0.9);
                if (t.role == Role::Melody) thin (t, 0.8, true);
                if (t.role == Role::Counter)
                    t.notes.erase (std::remove_if (t.notes.begin(), t.notes.end(), [L] (const Note& n) { return n.start < L * 0.5; }), t.notes.end());
            }
            break;
        case LoopType::Chorus:
            for (auto& t : loop.tracks)
            {
                for (auto& n : t.notes) scaleVel (n, 1.12);
                if (t.role == Role::Melody && ! t.notes.empty())
                {
                    double avg = 0;
                    for (auto& n : t.notes) avg += n.pitch;
                    avg /= (double) t.notes.size();
                    if (avg < 70) for (auto& n : t.notes) n.pitch = std::min (127, n.pitch + 12);
                }
                if (t.role == Role::Pads)
                {
                    // add a top voice an octave above the chord root for a fuller sound
                    std::vector<Note> add;
                    for (auto& sp : loop.chordSpans())
                    {
                        Note n;
                        n.pitch = loop.ks().chordRootMidi (loop.progression.empty() ? ChordSym() : loop.progression[(size_t) sp.index], 5);
                        n.start = sp.start; n.length = sp.length * 0.98; n.velocity = 78;
                        add.push_back (n);
                    }
                    for (auto& n : add) t.notes.push_back (n);
                }
            }
            break;
        case LoopType::Bridge:
        {
            if (! loop.progression.empty() && loop.progression[0].degree == 0 && loop.progression[0].accidental == 0)
            {
                auto prog = loop.progression;
                std::rotate (prog.begin(), prog.begin() + 1, prog.end());
                if (prog.size() == 1 || prog[0].degree == 0) { prog[0] = ChordSym(); prog[0].degree = 3; prog[0].beats = loop.progression[0].beats; }
                changeProgression (loop, prog, loop.progressionName + " (Bridge)");
            }
            for (auto& t : loop.tracks)
            {
                if (t.role == Role::Melody) { thin (t, 0.6, true); for (auto& n : t.notes) scaleVel (n, 0.85); }
                if (t.role == Role::Counter) for (auto& n : t.notes) scaleVel (n, 1.15);
            }
            break;
        }
        case LoopType::Breakdown:
            for (auto& t : loop.tracks)
            {
                if (t.role == Role::Pads || t.role == Role::Drone) { for (auto& n : t.notes) scaleVel (n, 0.85); continue; }
                if (t.role == Role::Counter) { thin (t, 0.4, false); continue; }
                t.notes.clear();
            }
            break;
        case LoopType::BuildUp:
            for (auto& t : loop.tracks)
            {
                std::vector<Note> out;
                for (auto n : t.notes)
                {
                    const double pos = n.start / L;
                    if (t.role != Role::Pads && t.role != Role::Drone && pos < 0.5 && ! rng.chance (0.3 + pos)) continue;
                    scaleVel (n, 0.5 + 0.65 * pos);
                    out.push_back (n);
                }
                t.notes = out;
                if (t.role == Role::Rhythm || t.role == Role::Bass)
                {
                    // drum/bass roll into the next section during the last bar
                    const double lastBar = L - loop.barBeats();
                    int pitch = loop.ks().chordRootMidi (loop.chordAt (lastBar), 2);
                    for (double b = lastBar; b < L - 1e-6; b += 0.25)
                        t.notes.push_back ({ pitch, b, 0.2, (int) std::lround (60 + 60 * (b - lastBar) / loop.barBeats()), false });
                }
            }
            break;
        case LoopType::Ending:
        {
            // instruments drop out in reverse order of importance and everything fades
            int maxRank = 0;
            for (auto& t : loop.tracks) maxRank = std::max (maxRank, roleRank (t.role));
            const double finalBar = std::max (0.0, L - loop.barBeats() * std::max (1, loop.bars / 4));
            for (auto& t : loop.tracks)
            {
                const double leave = finalBar * (0.45 + 0.55 * (1.0 - (double) roleRank (t.role) / (maxRank + 1)));
                std::vector<Note> out;
                for (auto n : t.notes)
                {
                    if (n.start >= leave && t.role != Role::Pads && t.role != Role::Drone && t.role != Role::Bass) continue;
                    if (n.start >= finalBar) continue;
                    n.length = std::min (n.length, finalBar - n.start);
                    scaleVel (n, 1.0 - 0.6 * (n.start / L));
                    out.push_back (n);
                }
                t.notes = out;
                // final long tonic chord on sustaining instruments
                if (t.role == Role::Pads || t.role == Role::Drone || t.role == Role::Bass || t.role == Role::Chords)
                {
                    const ChordSym tonic;
                    const int oct = t.role == Role::Bass || t.role == Role::Drone ? 2 : 4;
                    std::vector<int> idx = t.role == Role::Bass ? std::vector<int> { 0 } : std::vector<int> { 0, 1, 2 };
                    for (int i : idx)
                        t.notes.push_back ({ loop.ks().chordTone (tonic, i, oct), finalBar, L - finalBar - 0.05, 60, false });
                }
            }
            break;
        }
        default: break;
    }
    for (auto& t : loop.tracks) clipToLoop (loop, t.notes);
}

void setLoopType (Loop& loop, LoopType type, uint32_t seed)
{
    // undo a previous bridge rotation by regenerating from presets where possible
    for (auto& t : loop.tracks)
        if (! t.locked && PresetLibrary::get().findPart (t.preset) != nullptr)
            generateTrack (loop, t, t.preset, t.seed);
    if (type == LoopType::Full) { loop.loopType = type; return; }
    applyLoopType (loop, type, seed);
}

//==============================================================================
SynthPatch randomPatchForRole (Role r, const std::string& mood, uint32_t seed)
{
    Rng rng (seed);
    std::vector<std::string> cats;
    switch (r)
    {
        case Role::Melody:  cats = { "Wind", "Bell", "Keys", "Pluck", "Organ", "Brass", "Lo-Fi" }; break;
        case Role::Counter: cats = { "Wind", "Strings", "Choir", "Organ", "Brass" }; break;
        case Role::Chords:  cats = { "Keys", "Organ", "Pluck", "Strings" }; break;
        case Role::Pads:    cats = { "Pad", "Choir", "Strings", "Atmosphere", "Lo-Fi" }; break;
        case Role::Bass:    cats = { "Bass" }; break;
        case Role::Arp:     cats = { "Pluck", "Bell", "Keys" }; break;
        case Role::Rhythm:  cats = { "Percussion" }; break;
        case Role::Drone:   cats = { "Drone", "Atmosphere", "Pad" }; break;
        default: cats = { "Pad" }; break;
    }
    std::vector<const SynthPatch*> pool, preferred;
    const auto* m = PresetLibrary::get().findMood (mood);
    for (auto& p : factoryPatches())
    {
        if (std::find (cats.begin(), cats.end(), p.category) == cats.end()) continue;
        pool.push_back (&p);
        if (m != nullptr && std::find (m->patches.begin(), m->patches.end(), p.name) != m->patches.end()) preferred.push_back (&p);
    }
    if (pool.empty()) return factoryPatches().front();
    if (! preferred.empty() && rng.chance (0.4)) return *rng.pick (preferred);
    return *rng.pick (pool);
}

void randomFx (Track& t, uint32_t seed)
{
    Rng rng (seed);
    auto amt = [&] (double p) { return rng.chance (p) ? (float) (rng.uni() * 0.5) : 0.0f; };
    auto& fx = t.mix.fx;
    fx.reverb = amt (0.8);
    fx.delay = amt (0.45);
    fx.echo = amt (0.35);
    fx.unison = amt (0.4);
    fx.chorus = amt (0.45);
}

std::vector<std::string> assistPresetNames()
{
    std::vector<std::string> names;
    for (auto& a : PresetLibrary::get().arpAssist) names.push_back ("Arp: " + a.name);
    for (auto* p : PresetLibrary::get().partsFor (Role::Melody)) names.push_back ("Motif: " + p->name);
    return names;
}

std::vector<Note> assist (const Loop& loop, const std::string& presetName, const Note& n)
{
    auto& lib = PresetLibrary::get();
    const auto ks = loop.ks();
    std::vector<Note> out;
    const int d = ks.midiToDegree (n.pitch);
    const int n7 = ks.size();
    auto stepsFor = [n7] (int heptaSteps) { return (int) std::lround (heptaSteps * n7 / 7.0); };
    if (presetName.rfind ("Arp: ", 0) == 0)
    {
        const PartPreset* a = nullptr;
        for (auto& x : lib.arpAssist) if (x.name == presetName.substr (5)) a = &x;
        if (a == nullptr) return { n };
        static const int toneSteps[] = { 0, 2, 4, 8 };
        int i = 0;
        for (double t = 0; t < n.length - 1e-6; t += a->step, ++i)
        {
            const int idx = a->seq[(size_t) (i % (int) a->seq.size())];
            const int oct = floorDiv (idx, 4), tt = floorMod (idx, 4);
            Note x = n;
            x.start = n.start + t;
            x.length = std::min (a->step * a->gate, n.length - t);
            x.pitch = std::clamp (ks.degreeToMidi (d + stepsFor (toneSteps[tt]) + oct * n7), 0, 127);
            x.velocity = i == 0 ? n.velocity : std::max (30, n.velocity - 12);
            out.push_back (x);
        }
    }
    else if (presetName.rfind ("Motif: ", 0) == 0)
    {
        const PartPreset* m = lib.findPart (presetName.substr (7));
        if (m == nullptr || m->notes.empty()) return { n };
        const double sc = n.length / m->lengthBeats;
        const int base = m->notes.front().deg;
        for (auto& mn : m->notes)
        {
            Note x = n;
            x.start = n.start + mn.start * sc;
            x.length = mn.length * sc * 0.98;
            x.pitch = std::clamp (ks.degreeToMidi (d + stepsFor (mn.deg - base)), 0, 127);
            x.velocity = std::clamp (mn.velocity * n.velocity / 100, 20, 127);
            out.push_back (x);
        }
    }
    else out.push_back (n);
    return out;
}

void detectKeyScale (const std::vector<Note>& notes, int& key, int& scale)
{
    double hist[12] = {};
    for (auto& n : notes) hist[floorMod (n.pitch, 12)] += n.length;
    // weight the lowest note (bass) and the first/last notes as tonic hints
    double bestScore = -1;
    for (int s = 0; s < (int) scales().size(); ++s)
    {
        if (scales()[(size_t) s].steps.size() != 7) continue;
        for (int k = 0; k < 12; ++k)
        {
            double score = 0;
            for (int st : scales()[(size_t) s].steps) score += hist[(k + st) % 12];
            score += hist[k] * 0.6 + hist[(k + 7) % 12] * 0.2;
            if (s > 1) score *= 0.985; // prefer plain major/minor on ties
            if (score > bestScore) { bestScore = score; key = k; scale = s; }
        }
    }
}

void conformToScale (Loop& loop)
{
    const auto ks = loop.ks();
    for (auto& t : loop.tracks)
        for (auto& n : t.notes) n.pitch = std::clamp (ks.snap (n.pitch), 0, 127);
}
} // namespace gen
} // namespace dr
