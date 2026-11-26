// Dungeon Rogue - data model: notes, tracks, loops and patterns.
#pragma once
#include "MusicTheory.h"
#include "DungeonSynth.h"
#include <string>
#include <vector>
#include <cstdint>

namespace dr
{
struct Note
{
    int pitch = 60;
    double start = 0;     // in quarter-note beats
    double length = 1;    // in quarter-note beats
    int velocity = 100;
    bool selected = false;
};

enum class Role { Melody, Counter, Chords, Pads, Bass, Arp, Rhythm, Drone, Count };
const char* roleName (Role r);
Role roleFromName (const std::string& n);
std::vector<Role> allRoles();

// ---- Mixer channel settings (see Mixer.h for the DSP)
struct EqSettings
{
    bool on = true;
    float hpf = 100.0f;  int hpfSlope = 24;           // Hz, 12 or 24 dB/oct
    float mudFreq = 300.0f, mudGain = -1.5f, mudQ = 1.0f;
    float harshFreq = 3500.0f, harshGain = -2.0f, harshQ = 2.5f;
    float carveFreq = 1500.0f, carveGain = 0.0f, carveQ = 1.2f;
    float lpf = 16000.0f;
    std::string preset = "Role Default";
};

struct CompSettings
{
    bool on = true;
    float threshold = -20.0f, ratio = 3.0f, attackMs = 20.0f, releaseMs = 80.0f, makeup = 0.0f;
};

struct FxSettings
{
    float reverb = 0.0f, delay = 0.0f, echo = 0.0f, unison = 0.0f, chorus = 0.0f;  // 0..1 wet amounts
};

struct ChannelSettings
{
    float trimDb = -9.0f;
    EqSettings eq;
    CompSettings comp;
    FxSettings fx;
};

struct MasterSettings
{
    float trimDb = 0.0f;
    bool dynEq = true;
    float lowMaxDb = 2.0f, harshMaxDb = 3.0f;
    float limiterGainDb = 0.0f;
    float ceilingDb = -1.0f;
};

enum class LoopType { Full, Intro, Verse, Chorus, Bridge, Breakdown, BuildUp, Ending, Count };
const char* loopTypeName (LoopType t);
LoopType loopTypeFromName (const std::string& n);

struct Track
{
    std::string name = "Melody";
    Role role = Role::Melody;
    std::vector<Note> notes;
    bool mute = false, solo = false, locked = false, selected = true;
    float volume = 1.0f, pan = 0.0f;   // volume = channel fader (linear, 1 = 0 dB)
    ChannelSettings mix;
    // non-destructive transforms (knobs)
    double range = 1.0;     // 0.25 .. 2 (1 = unchanged)
    double density = 0.5;   // 0 .. 1 (0.5 = unchanged)
    double strum = 0.0;     // 0 .. 1 (strum spread)
    std::string preset;     // generation preset name
    std::string rhythm;     // last applied rhythm preset
    uint32_t seed = 1;
    SynthPatch patch;       // built-in synth sound (used when no plugin is loaded)
    std::string pluginDesc; // XML description of hosted plugin (plugin layer)
    std::string pluginState;// base64 state of hosted plugin (plugin layer)
    uint32_t colour = 0xffe8c547;
};

struct Loop
{
    std::string name = "Untitled Loop";
    int key = 2;              // D
    int scale = 1;            // Natural minor
    double bpm = 66.0;
    int tsNum = 4, tsDen = 4;
    std::vector<ChordSym> progression;
    std::string progressionName;
    int bars = 8;
    double speed = 1.0;
    std::string mood = "Crypt";
    float complexity = 0.5f;
    uint32_t seed = 1;
    bool seedLocked = false;
    bool autoLength = true;   // keep the loop near 30 seconds when BPM changes
    double targetSeconds = 30.0;
    bool strumOn = false;
    int strumDir = 0;         // 0=down(low->high) 1=up 2=alternate
    int strumEnds = 0;        // 0=ends together 1=ends strummed 2=ends reverse
    LoopType loopType = LoopType::Full;
    MasterSettings master;
    std::vector<Track> tracks;

    KeyScale ks() const { return { key, scale }; }
    double barBeats() const { return tsNum * 4.0 / tsDen; }
    double lengthBeats() const { return bars * barBeats(); }
    double effectiveBpm() const { return bpm * speed; }
    double seconds() const { return lengthBeats() * 60.0 / effectiveBpm(); }
    struct ChordSpan { double start, length; int index; };
    bool hasChordDurations() const;           // true if every chord has its own duration
    double progressionBeats() const;          // one pass through the progression
    std::vector<ChordSpan> chordSpans() const; // the whole loop, repeating the progression as needed
    ChordSpan spanAt (double beat) const;
    int chordIndexAt (double beat) const;
    const ChordSym& chordAt (double beat) const;
};

int barsForSeconds (double seconds, double bpm, double barBeats, int progLen);
/** Loop bars for a progression with its own durations: whole repeats of the progression, near the target length. */
int barsForProgression (double seconds, double bpm, double barBeats, double progBeats);

/** Applies a track's range / density / strum knobs (and the loop's strum switch) non-destructively. */
std::vector<Note> effectiveNotes (const Loop& loop, const Track& t);
bool anySolo (const Loop& loop);
bool trackAudible (const Loop& loop, const Track& t);

struct PatternBlock
{
    std::string loopName;
    std::string loopJson;   // embedded loop so patterns are self-contained
    int repeats = 1;
};

struct Pattern
{
    std::string name = "Untitled Pattern";
    std::vector<PatternBlock> blocks;
};
} // namespace dr
