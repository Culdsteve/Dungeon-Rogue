// Dungeon Rogue - factory content library (scale-degree based so it works in any key).
#pragma once
#include "Model.h"
#include <string>
#include <vector>

namespace dr
{
struct MotifNote
{
    double start, length;
    int deg;          // scale steps relative to the chord root (Motif kind) or chord-tone index (Hits/Arp kinds)
    int velocity = 96;
};

enum class PresetKind { Motif, ChordHits, Arp, Drone };

struct PartPreset
{
    std::string name;
    Role role = Role::Melody;
    PresetKind kind = PresetKind::Motif;
    double lengthBeats = 4.0;          // length of one cycle in 4/4 beats (scaled to bar length)
    std::vector<MotifNote> notes;      // Motif: timed degrees. ChordHits: hits (deg ignored)
    std::vector<int> voicing;          // ChordHits/Drone: chord-tone indices
    bool relativeToChord = false;      // ChordHits: hit times are fractions (0..1) of the chord span
    double step = 0.5;                 // Arp: step length in beats
    double gate = 0.9;                 // Arp: gate fraction
    std::vector<int> seq;              // Arp: chord-tone index sequence
    int octave = 4;                    // register
    int complexity = 1;                // 0 simple .. 2 complex
    std::string tags;
};

struct ProgressionPreset
{
    std::string name;
    std::string text;                  // see parseProgression
    std::string moods;                 // space-separated mood tags
};

struct RhythmPreset
{
    std::string name;
    std::vector<std::pair<double, double>> hits; // start,len within a 4-beat bar
    std::vector<int> accents;                    // velocity per hit (optional)
};

struct MoodPreset
{
    std::string name;
    std::vector<std::string> scales;
    double bpmLo, bpmHi;
    std::vector<int> timeSigs;         // encoded num*100+den
    std::vector<Role> roles;           // default track layout
    std::vector<std::string> patches;  // per role order matching roles
    std::string description;
    std::string presetTags;            // preferred preset tags (bright / epic / dreamy / mysterious); empty = dark moods
};

class PresetLibrary
{
public:
    static const PresetLibrary& get();

    std::vector<PartPreset> parts;
    std::vector<ProgressionPreset> progressions;
    std::vector<RhythmPreset> rhythms;
    std::vector<PartPreset> arpAssist;   // arps usable as input assist
    std::vector<MoodPreset> moods;

    std::vector<const PartPreset*> partsFor (Role r) const;
    const PartPreset* findPart (const std::string& name) const;
    const RhythmPreset* findRhythm (const std::string& name) const;
    const ProgressionPreset* findProgression (const std::string& name) const;
    const MoodPreset* findMood (const std::string& name) const;
    std::vector<std::string> namesFor (Role r) const;
    std::vector<std::string> rhythmNames() const;
    std::vector<std::string> progressionNames() const;
    std::vector<std::string> moodNames() const;

private:
    PresetLibrary();
    void addMoodContent();   // PresetsMoods.cpp
};

std::string defaultPatchFor (Role r, const std::string& mood);
} // namespace dr
