// Dungeon Rogue - generation engine: presets -> MIDI, dice, rerolls and transforms.
#pragma once
#include "Model.h"
#include "Presets.h"
#include <cstdint>

namespace dr
{
class Rng
{
public:
    explicit Rng (uint32_t seed = 1) : s ((uint64_t) seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) { next(); }
    uint32_t next()
    {
        s ^= s >> 12; s ^= s << 25; s ^= s >> 27;
        return (uint32_t) ((s * 0x2545F4914F6CDD1Dull) >> 32);
    }
    double uni() { return next() / 4294967296.0; }
    int range (int lo, int hi) { return hi <= lo ? lo : lo + (int) (next() % (uint32_t) (hi - lo + 1)); }
    bool chance (double p) { return uni() < p; }
    template <typename T> const T& pick (const std::vector<T>& v) { return v[(size_t) range (0, (int) v.size() - 1)]; }
private:
    uint64_t s;
};

std::string moodTag (const std::string& mood);

namespace gen
{
    // ---- building tracks
    std::vector<Note> renderPart (const Loop& loop, const PartPreset& preset, uint32_t seed);
    void generateTrack (Loop& loop, Track& t, const std::string& presetName, uint32_t seed);
    std::string randomPresetName (Role r, Rng& rng, float complexity, const std::string& mood = {});
    Track makeTrack (Role r, const std::string& mood);
    void randomPresetForTrack (Loop& loop, Track& t, uint32_t seed);

    /** Regenerates a track so it closely resembles what it replaces (same rhythm, register and contour). */
    void reroll (Loop& loop, Track& t, uint32_t seed, double amount = 0.6);

    // ---- per-track transforms (destructive)
    void applyRhythm (Loop& loop, Track& t, const RhythmPreset& r);
    void setNoteLengths (Loop& loop, Track& t, double lengthBeats);
    void octave (Track& t, int direction);
    void quantize (Track& t, double grid, double strength);
    void humanize (Track& t, uint32_t seed, double timingBeats, int velocityRange);
    void bakeTransforms (const Loop& loop, Track& t);

    // ---- global changes (rewrite MIDI to fit)
    void changeKeyScale (Loop& loop, int key, int scale);
    void changeTimeSig (Loop& loop, int num, int den);
    void changeProgression (Loop& loop, const std::vector<ChordSym>& prog, const std::string& name);
    void setBars (Loop& loop, int bars);
    void changeBpm (Loop& loop, double bpm);

    // ---- dice
    void randomKey (Loop& loop, Rng& rng);
    void randomScale (Loop& loop, Rng& rng);
    void randomBpm (Loop& loop, Rng& rng);
    void randomTimeSig (Loop& loop, Rng& rng);
    void randomProgression (Loop& loop, Rng& rng);
    void randomMood (Loop& loop, Rng& rng);
    void assignChordDurations (std::vector<ChordSym>& prog, Rng& rng, double barBeats, float complexity);
    int autoBars (const Loop& loop);
    std::string loopName (const std::string& mood, uint32_t seed);

    /** Shapes a loop like a song section (intro fades in, ending fades out, ...). */
    void applyLoopType (Loop& loop, LoopType type, uint32_t seed);
    /** Regenerates preset-based unlocked tracks, then applies the loop type. */
    void setLoopType (Loop& loop, LoopType type, uint32_t seed);

    SynthPatch randomPatchForRole (Role r, const std::string& mood, uint32_t seed);
    void randomFx (Track& t, uint32_t seed);   // every amount stays at or below 50%
    void bigDice (Loop& loop, uint32_t seed);
    Loop newLoop (const std::string& mood, uint32_t seed, float complexity);
    Loop variation (const Loop& loop, uint32_t seed);

    // ---- input helpers (chord mode, arp/motif assist)
    enum ChordType { Triad, Seventh, Sus2, Sus4, Power, Add9, Octaves, Sixth, Ninth, Maj7, Min7, Add11, SixNine, Quartal,
                     Inv1, Inv2, OpenSpread, Cluster, Drop2, NumChordTypes };
    const char* chordTypeName (int t);
    std::vector<Note> chordify (const Loop& loop, const Note& n, int chordType);
    /** Pitches of a chord built on `root` (fills up to 6, returns count) - allocation free for the audio thread. */
    int chordPitches (const KeyScale& ks, int root, int chordType, int* out);
    /** Turns every onset on the track into a chord of the given type (built on the lowest note). */
    void chordifyTrack (Loop& loop, Track& t, int chordType);
    std::vector<Note> assist (const Loop& loop, const std::string& presetName, const Note& n);
    std::vector<std::string> assistPresetNames();

    // ---- MIDI import helpers
    void detectKeyScale (const std::vector<Note>& notes, int& key, int& scale);
    void conformToScale (Loop& loop);
} // namespace gen
} // namespace dr
