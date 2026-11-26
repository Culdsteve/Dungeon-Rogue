#include "Model.h"
#include <algorithm>
#include <cmath>

namespace dr
{
const char* roleName (Role r)
{
    static const char* n[] = { "Melody", "Counter Melody", "Chords", "Pads/Strings", "Bass", "Arpeggio", "Rhythm", "Drone" };
    return n[std::clamp ((int) r, 0, (int) Role::Count - 1)];
}

Role roleFromName (const std::string& n)
{
    for (int i = 0; i < (int) Role::Count; ++i)
        if (n == roleName ((Role) i)) return (Role) i;
    return Role::Melody;
}

std::vector<Role> allRoles()
{
    std::vector<Role> r;
    for (int i = 0; i < (int) Role::Count; ++i) r.push_back ((Role) i);
    return r;
}

const char* loopTypeName (LoopType t)
{
    static const char* n[] = { "Loop", "Intro", "Verse", "Chorus", "Bridge", "Breakdown", "Build-Up", "Ending" };
    return n[std::clamp ((int) t, 0, (int) LoopType::Count - 1)];
}

LoopType loopTypeFromName (const std::string& n)
{
    for (int i = 0; i < (int) LoopType::Count; ++i)
        if (n == loopTypeName ((LoopType) i)) return (LoopType) i;
    return LoopType::Full;
}

bool Loop::hasChordDurations() const
{
    if (progression.empty()) return false;
    for (auto& c : progression) if (c.beats <= 0) return false;
    return true;
}

double Loop::progressionBeats() const
{
    if (! hasChordDurations()) return lengthBeats();
    double s = 0;
    for (auto& c : progression) s += c.beats;
    return s;
}

std::vector<Loop::ChordSpan> Loop::chordSpans() const
{
    std::vector<ChordSpan> out;
    const double L = lengthBeats();
    if (progression.empty()) { out.push_back ({ 0.0, L, 0 }); return out; }
    if (! hasChordDurations())
    {
        const double each = L / (double) progression.size();
        for (size_t i = 0; i < progression.size(); ++i) out.push_back ({ i * each, each, (int) i });
        return out;
    }
    double t = 0;
    size_t i = 0;
    while (t < L - 1e-9 && out.size() < 4096)
    {
        const double len = std::min (progression[i].beats, L - t);
        out.push_back ({ t, len, (int) i });
        t += progression[i].beats;
        i = (i + 1) % progression.size();
    }
    return out;
}

Loop::ChordSpan Loop::spanAt (double beat) const
{
    const auto spans = chordSpans();
    for (auto& s : spans)
        if (beat >= s.start - 1e-9 && beat < s.start + s.length - 1e-9) return s;
    return spans.empty() ? ChordSpan { 0, lengthBeats(), 0 } : spans.back();
}

int Loop::chordIndexAt (double beat) const
{
    if (progression.empty()) return 0;
    return spanAt (beat).index;
}

const ChordSym& Loop::chordAt (double beat) const
{
    static const ChordSym tonic;
    if (progression.empty()) return tonic;
    return progression[(size_t) std::clamp (chordIndexAt (beat), 0, (int) progression.size() - 1)];
}

int barsForProgression (double seconds, double bpm, double barBeats, double progBeats)
{
    const double progBars = std::max (1.0, progBeats / barBeats);
    const double barSec = barBeats * 60.0 / std::max (1.0, bpm);
    const int repeats = std::max (1, (int) std::ceil (seconds / (progBars * barSec) - 0.3));   // prefer slightly longer than the target
    return std::max (1, (int) std::lround (progBars * repeats));
}

int barsForSeconds (double seconds, double bpm, double barBeats, int progLen)
{
    const double barSec = barBeats * 60.0 / std::max (1.0, bpm);
    int bars = std::max (1, (int) std::lround (seconds / barSec));
    progLen = std::max (1, progLen);
    if (bars < progLen) return progLen;
    // whole bars per chord
    const int perChord = std::max (1, (int) std::lround ((double) bars / progLen));
    return perChord * progLen;
}

static uint32_t hash32 (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16;
    return x;
}

std::vector<Note> effectiveNotes (const Loop& loop, const Track& t)
{
    std::vector<Note> notes = t.notes;
    const auto ks = loop.ks();

    // RANGE: scale distance from the track centre pitch, keep in scale
    if (std::abs (t.range - 1.0) > 1e-3 && ! notes.empty())
    {
        double centre = 0;
        for (auto& n : notes) centre += n.pitch;
        centre /= (double) notes.size();
        for (auto& n : notes)
        {
            int p = (int) std::lround (centre + (n.pitch - centre) * t.range);
            n.pitch = std::clamp (ks.snap (p), 0, 127);
        }
    }

    // DENSITY: < 0.5 removes weak notes, > 0.5 adds passing tones
    if (std::abs (t.density - 0.5) > 1e-3 && ! notes.empty())
    {
        if (t.density < 0.5)
        {
            const double keep = t.density * 2.0; // 0..1
            std::vector<Note> out;
            for (size_t i = 0; i < notes.size(); ++i)
            {
                const auto& n = notes[i];
                const double beatPos = std::fmod (n.start, loop.barBeats());
                const bool strong = beatPos < 1e-3 || std::abs (std::fmod (n.start, 2.0)) < 1e-3;
                const double r = (hash32 ((uint32_t) (i * 7919 + t.seed)) & 0xffff) / 65535.0;
                const double weight = strong ? r * 0.5 + 0.5 : r * 0.9;
                if (weight < keep || (strong && keep > 0.15)) out.push_back (n);
            }
            notes = out;
        }
        else
        {
            const double add = (t.density - 0.5) * 2.0;
            std::vector<Note> sorted = notes;
            std::sort (sorted.begin(), sorted.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
            std::vector<Note> out;
            for (size_t i = 0; i < sorted.size(); ++i)
            {
                Note n = sorted[i];
                const double r = (hash32 ((uint32_t) (i * 104729 + t.seed)) & 0xffff) / 65535.0;
                const int nextPitch = i + 1 < sorted.size() ? sorted[i + 1].pitch : n.pitch;
                if (n.length >= 0.5 && r < add)
                {
                    const double half = n.length * 0.5;
                    Note a = n; a.length = half;
                    Note b = n; b.start = n.start + half; b.length = half; b.velocity = std::max (30, n.velocity - 15);
                    int dir = nextPitch > n.pitch ? 1 : nextPitch < n.pitch ? -1 : (r < add * 0.5 ? 1 : -1);
                    b.pitch = std::clamp (ks.degreeToMidi (ks.midiToDegree (n.pitch) + dir), 0, 127);
                    out.push_back (a); out.push_back (b);
                }
                else out.push_back (n);
            }
            notes = out;
        }
    }

    // STRUM: offset simultaneous notes
    if (loop.strumOn && t.strum > 1e-3)
    {
        std::sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
        const double maxSpread = 1.0 * t.strum; // up to a whole beat across the chord
        size_t i = 0; int groupIdx = 0;
        while (i < notes.size())
        {
            size_t j = i;
            while (j < notes.size() && std::abs (notes[j].start - notes[i].start) < 1e-3) ++j;
            const size_t count = j - i;
            if (count > 1)
            {
                const bool up = loop.strumDir == 1 || (loop.strumDir == 2 && (groupIdx % 2) == 1);
                for (size_t k = 0; k < count; ++k)
                {
                    const size_t order = up ? (count - 1 - k) : k;
                    const double off = maxSpread * (double) order / (double) count;
                    auto& n = notes[i + k];
                    const double end = n.start + n.length;
                    n.start += off;
                    if (loop.strumEnds == 1) n.length = n.length;                       // ends strummed with the starts
                    else if (loop.strumEnds == 2)                                       // ends reversed: first struck rings longest
                        n.length = std::max (0.05, end + (maxSpread - off) - n.start - maxSpread * 0.5);
                    else n.length = std::max (0.05, end - n.start);                     // ends together
                    n.length = std::max (0.05, std::min (n.length, loop.lengthBeats() - n.start));
                }
                ++groupIdx;
            }
            i = j;
        }
    }
    return notes;
}

bool anySolo (const Loop& loop)
{
    for (auto& t : loop.tracks) if (t.solo) return true;
    return false;
}

bool trackAudible (const Loop& loop, const Track& t)
{
    if (t.mute) return false;
    return anySolo (loop) ? t.solo : true;
}
} // namespace dr
