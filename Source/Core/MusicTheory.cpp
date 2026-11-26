#include "MusicTheory.h"
#include <cmath>
#include <cstdlib>
#include <cctype>
#include <cstdio>
#include <sstream>
#include <algorithm>
#include <array>

namespace dr
{
const std::vector<Scale>& scales()
{
    static const std::vector<Scale> s = {
        { "Major (Ionian)",     { 0, 2, 4, 5, 7, 9, 11 }, -1 },
        { "Natural Minor",      { 0, 2, 3, 5, 7, 8, 10 }, -1 },
        { "Harmonic Minor",     { 0, 2, 3, 5, 7, 8, 11 }, -1 },
        { "Melodic Minor",      { 0, 2, 3, 5, 7, 9, 11 }, -1 },
        { "Dorian",             { 0, 2, 3, 5, 7, 9, 10 }, -1 },
        { "Phrygian",           { 0, 1, 3, 5, 7, 8, 10 }, -1 },
        { "Lydian",             { 0, 2, 4, 6, 7, 9, 11 }, -1 },
        { "Mixolydian",         { 0, 2, 4, 5, 7, 9, 10 }, -1 },
        { "Locrian",            { 0, 1, 3, 5, 6, 8, 10 }, -1 },
        { "Phrygian Dominant",  { 0, 1, 4, 5, 7, 8, 10 }, -1 },
        { "Hungarian Minor",    { 0, 2, 3, 6, 7, 8, 11 }, -1 },
        { "Double Harmonic",    { 0, 1, 4, 5, 7, 8, 11 }, -1 },
        { "Dorian #4",          { 0, 2, 3, 6, 7, 9, 10 }, -1 },
        { "Pentatonic Major",   { 0, 2, 4, 7, 9 }, 0 },
        { "Pentatonic Minor",   { 0, 3, 5, 7, 10 }, 1 },
        { "Hirajoshi",          { 0, 2, 3, 7, 8 }, 1 },
        { "In Sen",             { 0, 1, 5, 7, 10 }, 5 },
    };
    return s;
}

int scaleIndex (const std::string& name)
{
    auto& s = scales();
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i].name == name) return (int) i;
    return -1;
}

const char* pcName (int pc)
{
    static const char* n[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    return n[floorMod (pc, 12)];
}

std::string midiName (int midi)
{
    return std::string (pcName (midi)) + std::to_string (floorDiv (midi, 12) - 1);
}

std::vector<ChordSym> parseProgression (const std::string& text)
{
    std::vector<ChordSym> out;
    std::istringstream in (text);
    std::string tok;
    while (in >> tok)
    {
        ChordSym c;
        size_t i = 0;
        while (i < tok.size() && (tok[i] == 'b' || tok[i] == '#'))
            c.accidental += (tok[i++] == 'b') ? -1 : 1;
        int deg = 0;
        while (i < tok.size() && std::isdigit ((unsigned char) tok[i]))
            deg = deg * 10 + (tok[i++] - '0');
        c.degree = std::max (0, deg - 1) % 7;
        for (; i < tok.size(); ++i)
        {
            if (tok[i] == ':') { c.beats = std::atof (tok.c_str() + i + 1); break; }
            switch (tok[i])
            {
                case 'M': c.q = ChordQ::Major; break;
                case 'm': c.q = ChordQ::Minor; break;
                case 'd': c.q = ChordQ::Dim; break;
                case 'a': c.q = ChordQ::Aug; break;
                case 'p': c.q = ChordQ::Power; break;
                case '7': c.seventh = true; break;
                case 's':
                    if (i + 1 < tok.size()) { c.q = tok[i + 1] == '2' ? ChordQ::Sus2 : ChordQ::Sus4; ++i; }
                    break;
                default: break;
            }
        }
        out.push_back (c);
    }
    return out;
}

std::string progressionToText (const std::vector<ChordSym>& prog)
{
    std::string s;
    for (auto& c : prog)
    {
        if (! s.empty()) s += ' ';
        for (int a = 0; a < std::abs (c.accidental); ++a) s += c.accidental < 0 ? 'b' : '#';
        s += std::to_string (c.degree + 1);
        switch (c.q)
        {
            case ChordQ::Major: s += 'M'; break;
            case ChordQ::Minor: s += 'm'; break;
            case ChordQ::Dim:   s += 'd'; break;
            case ChordQ::Aug:   s += 'a'; break;
            case ChordQ::Power: s += 'p'; break;
            case ChordQ::Sus2:  s += "s2"; break;
            case ChordQ::Sus4:  s += "s4"; break;
            default: break;
        }
        if (c.seventh) s += '7';
        if (c.beats > 0)
        {
            char buf[32];
            std::snprintf (buf, sizeof (buf), ":%g", c.beats);
            s += buf;
        }
    }
    return s;
}

const Scale& KeyScale::sc() const
{
    auto& s = scales();
    return s[(size_t) std::clamp (scale, 0, (int) s.size() - 1)];
}

int KeyScale::size() const { return (int) sc().steps.size(); }

KeyScale KeyScale::parentKs() const
{
    KeyScale p = *this;
    if (sc().parent >= 0) p.scale = sc().parent;
    return p;
}

int KeyScale::degreeToMidi (int absDegree, int baseOctave) const
{
    const int n = size();
    const int oct = floorDiv (absDegree, n);
    const int idx = floorMod (absDegree, n);
    return 12 * (baseOctave + 1) + root + 12 * oct + sc().steps[(size_t) idx];
}

int KeyScale::midiToDegree (int midi, int baseOctave) const
{
    const int rel = midi - 12 * (baseOctave + 1) - root;
    int oct = floorDiv (rel, 12);
    const int pc = floorMod (rel, 12);
    const auto& st = sc().steps;
    int best = 0, bestDist = 100;
    for (int i = 0; i <= (int) st.size(); ++i)
    {
        const int v = i < (int) st.size() ? st[(size_t) i] : 12;
        const int d = std::abs (v - pc);
        if (d < bestDist) { bestDist = d; best = i; }
    }
    if (best == (int) st.size()) { best = 0; ++oct; }
    return oct * size() + best;
}

int KeyScale::snap (int midi) const { return degreeToMidi (midiToDegree (midi)); }
bool KeyScale::contains (int midi) const { return snap (midi) == midi; }

static std::vector<int> qualityIntervals (ChordQ q)
{
    switch (q)
    {
        case ChordQ::Major: return { 0, 4, 7 };
        case ChordQ::Minor: return { 0, 3, 7 };
        case ChordQ::Dim:   return { 0, 3, 6 };
        case ChordQ::Aug:   return { 0, 4, 8 };
        case ChordQ::Sus2:  return { 0, 2, 7 };
        case ChordQ::Sus4:  return { 0, 5, 7 };
        case ChordQ::Power: return { 0, 7, 12 };
        default:            return { 0, 4, 7 };
    }
}

std::vector<int> KeyScale::chordPitchClasses (const ChordSym& c) const
{
    const auto p = parentKs();
    const auto& st = p.sc().steps;
    const int d = floorMod (c.degree, 7);
    std::vector<int> pcs;
    const int rootPc = root + st[(size_t) d] + c.accidental;
    if (c.q == ChordQ::Diatonic && c.accidental == 0)
    {
        for (int k : { 0, 2, 4 })
            pcs.push_back (root + st[(size_t) ((d + k) % 7)] + ((d + k) >= 7 ? 12 : 0));
    }
    else
    {
        for (int iv : qualityIntervals (c.q == ChordQ::Diatonic ? ChordQ::Major : c.q))
            pcs.push_back (rootPc + iv);
    }
    if (c.seventh)
    {
        // diatonic 7th from the parent scale (minor 7 for altered chords)
        if (c.q == ChordQ::Diatonic && c.accidental == 0)
            pcs.push_back (root + st[(size_t) ((d + 6) % 7)] + ((d + 6) >= 7 ? 12 : 0));
        else
            pcs.push_back (rootPc + 10);
    }
    return pcs;  // ascending, root position, relative to octave of root pc (may exceed 12)
}

int KeyScale::chordRootMidi (const ChordSym& c, int octave) const
{
    auto pcs = chordPitchClasses (c);
    return 12 * (octave + 1) + floorMod (pcs[0], 12);
}

int KeyScale::chordTone (const ChordSym& c, int idx, int baseOctave) const
{
    auto pcs = chordPitchClasses (c);
    const int rootAbs = chordRootMidi (c, baseOctave);
    const int base = pcs[0];
    std::vector<int> iv;
    for (int p : pcs) iv.push_back (p - base);
    if (iv.size() < 4)
        iv.push_back (iv[0] + 14); // add9 colour when no 7th is present
    const int oct = floorDiv (idx, 4);
    const int t = floorMod (idx, 4);
    return rootAbs + 12 * oct + iv[(size_t) t];
}

bool KeyScale::isChordTone (const ChordSym& c, int midi) const
{
    for (int p : chordPitchClasses (c))
        if (floorMod (p, 12) == floorMod (midi, 12)) return true;
    return false;
}

int KeyScale::nearestChordTone (const ChordSym& c, int midi) const
{
    for (int d = 0; d < 7; ++d)
    {
        if (isChordTone (c, midi - d)) return midi - d;
        if (isChordTone (c, midi + d)) return midi + d;
    }
    return midi;
}

static int thirdOf (const std::vector<int>& pcs) { return pcs.size() > 1 ? pcs[1] - pcs[0] : 4; }
static int fifthOf (const std::vector<int>& pcs) { return pcs.size() > 2 ? pcs[2] - pcs[0] : 7; }

int KeyScale::accidentalPreference() const
{
    const auto& st = parentKs().sc().steps;
    const bool minorish = st.size() == 7 && st[2] == 3;
    const int majorRoot = floorMod (minorish ? root + 3 : root, 12);
    static const int sf[12] = { 0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5 };
    return sf[majorRoot] < 0 ? -1 : sf[majorRoot] > 0 ? 1 : 0;
}

std::string KeyScale::noteName (int pc) const
{
    static const char* flats[] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    static const char* sharps[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int pref = accidentalPreference();
    if (pref < 0) return flats[floorMod (pc, 12)];
    if (pref > 0) return sharps[floorMod (pc, 12)];
    return pcName (pc);
}

std::string KeyScale::chordName (const ChordSym& c) const
{
    auto pcs = chordPitchClasses (c);
    std::string n = c.accidental < 0 ? std::string (std::array<const char*, 12> { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" }[(size_t) floorMod (pcs[0], 12)])
                                     : noteName (pcs[0]);
    if (c.q == ChordQ::Sus2) return n + "sus2";
    if (c.q == ChordQ::Sus4) return n + "sus4";
    if (c.q == ChordQ::Power) return n + "5";
    const int t = thirdOf (pcs), f = fifthOf (pcs);
    if (t == 3 && f == 6) n += "dim";
    else if (t == 4 && f == 8) n += "aug";
    else if (t == 3) n += "m";
    if (c.seventh) n += "7";
    return n;
}

std::string KeyScale::roman (const ChordSym& c) const
{
    static const char* up[] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    static const char* lo[] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };
    auto pcs = chordPitchClasses (c);
    std::string s;
    for (int a = 0; a < std::abs (c.accidental); ++a) s += c.accidental < 0 ? "b" : "#";
    const int t = thirdOf (pcs), f = fifthOf (pcs);
    const int d = floorMod (c.degree, 7);
    const bool minorish = (c.q != ChordQ::Sus2 && c.q != ChordQ::Sus4 && c.q != ChordQ::Power) && t == 3;
    s += minorish ? lo[d] : up[d];
    if (t == 3 && f == 6) s += "\xC2\xB0"; // degree sign (UTF-8)
    if (t == 4 && f == 8) s += "+";
    if (c.q == ChordQ::Sus2) s += "sus2";
    if (c.q == ChordQ::Sus4) s += "sus4";
    if (c.q == ChordQ::Power) s += "5";
    if (c.seventh) s += "7";
    return s;
}

int mapDegreeBetweenScales (int absDeg, int fromSize, int toSize)
{
    if (fromSize == toSize) return absDeg;
    const int oct = floorDiv (absDeg, fromSize);
    const int idx = floorMod (absDeg, fromSize);
    const int mapped = (int) std::lround ((double) idx * toSize / fromSize);
    return oct * toSize + std::min (mapped, toSize - 1);
}
} // namespace dr
