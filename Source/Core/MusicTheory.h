// Dungeon Rogue - music theory core (keys, scales, modes, chords).
#pragma once
#include <string>
#include <vector>
#include <cmath>

namespace dr
{
inline int floorDiv (int a, int b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }
inline int floorMod (int a, int b) { int m = a % b; return m < 0 ? m + b : m; }

struct Scale
{
    std::string name;
    std::vector<int> steps;   // semitone offsets from root, ascending, first is 0
    int parent = -1;          // heptatonic scale used to build chords (-1 = itself)
};

const std::vector<Scale>& scales();
int scaleIndex (const std::string& name);   // -1 if not found
const char* pcName (int pitchClass);
std::string midiName (int midi);

enum class ChordQ { Diatonic, Major, Minor, Dim, Aug, Sus2, Sus4, Power };

struct ChordSym
{
    int degree = 0;       // 0-based degree of the (parent) heptatonic scale
    int accidental = 0;   // semitone shift of the root (e.g. -1 for bII)
    ChordQ q = ChordQ::Diatonic;
    bool seventh = false;
    double beats = 0.0;   // duration in quarter-note beats (0 = equal share of the loop)
    bool operator== (const ChordSym& o) const { return degree == o.degree && accidental == o.accidental && q == o.q && seventh == o.seventh && std::abs (beats - o.beats) < 1e-9; }
};

/** Parses compact progression text, e.g. "1 6 3 7", "1 4m 5M 1", "b2M 1", "1s2 6 7 1p".
    An optional ":beats" suffix sets the chord duration, e.g. "1:8 4:4 5:4". */
std::vector<ChordSym> parseProgression (const std::string& text);
std::string progressionToText (const std::vector<ChordSym>& prog);

struct KeyScale
{
    int root = 2;   // pitch class (0 = C)
    int scale = 1;  // index into scales()

    const Scale& sc() const;
    int size() const;
    KeyScale parentKs() const;
    int degreeToMidi (int absDegree, int baseOctave = 4) const;
    int midiToDegree (int midi, int baseOctave = 4) const; // nearest degree
    int snap (int midi) const;
    bool contains (int midi) const;

    std::vector<int> chordPitchClasses (const ChordSym& c) const;   // root, 3rd, 5th (, 7th)
    /** Chord tone by index: idx 0..2 (or 3) = chord tones, idx 4+ = next octave, negatives go below. */
    int chordTone (const ChordSym& c, int idx, int baseOctave) const;
    int chordRootMidi (const ChordSym& c, int octave) const;
    bool isChordTone (const ChordSym& c, int midi) const;
    int nearestChordTone (const ChordSym& c, int midi) const;
    int accidentalPreference() const;  // -1 flats, +1 sharps, 0 neutral
    std::string noteName (int pitchClass) const;
    std::string chordName (const ChordSym& c) const;
    std::string roman (const ChordSym& c) const;
};

int mapDegreeBetweenScales (int absDeg, int fromSize, int toSize);
} // namespace dr
