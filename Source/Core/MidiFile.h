// Dungeon Rogue - Standard MIDI File reader/writer (no external dependencies).
#pragma once
#include "Model.h"
#include <string>
#include <vector>
#include <cstdint>

namespace dr
{
/** Writes a type-1 SMF with tempo (bpm * speed), time signature and one track per loop track.
    If trackIndex >= 0 only that track is written. Muted tracks are skipped unless includeMuted. */
std::vector<uint8_t> writeMidi (const Loop& loop, int trackIndex = -1, int repeats = 1, bool includeMuted = true);
bool writeMidiFile (const std::string& path, const Loop& loop, int trackIndex = -1, int repeats = 1);

/** Writes a whole pattern (sequence of loops) as one multitrack SMF. */
std::vector<uint8_t> writePatternMidi (const std::vector<std::pair<Loop, int>>& blocks);

struct ImportedMidi
{
    double bpm = 120;
    int tsNum = 4, tsDen = 4;
    std::vector<std::pair<std::string, std::vector<Note>>> tracks;
};
bool readMidi (const std::vector<uint8_t>& data, ImportedMidi& out);
bool readMidiFile (const std::string& path, ImportedMidi& out);
} // namespace dr
