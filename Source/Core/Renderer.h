// Dungeon Rogue - playback event lists, offline rendering and audio file writers.
#pragma once
#include "Model.h"
#include <functional>
#include <string>
#include <vector>

namespace dr
{
struct PlayEvent
{
    double beat;
    int pitch;
    int velocity;   // 0 = note off
};

/** Sorted note-on/off events for a track (offs before ons at equal times), effective transforms applied. */
std::vector<PlayEvent> buildEvents (const Loop& loop, const Track& t);

/** Calls fn for every event with beat in [from, to). */
void eventsInRange (const std::vector<PlayEvent>& ev, double from, double to, const std::function<void (const PlayEvent&)>& fn);

struct StereoBuffer
{
    std::vector<float> L, R;
    double sampleRate = 44100.0;
    size_t size() const { return L.size(); }
    void resize (size_t n) { L.assign (n, 0.0f); R.assign (n, 0.0f); }
};

struct RenderOptions
{
    double sampleRate = 44100.0;
    int repeats = 1;
    double tailSeconds = 4.0;
    bool normalize = false;   // the master limiter already keeps peaks at -1 dBFS
};

/** Renders a loop with the built-in Dungeon Synth on every track. */
StereoBuffer renderLoop (const Loop& loop, const RenderOptions& opt);
/** Renders a pattern (list of loop + repeat count) back to back. */
StereoBuffer renderSequence (const std::vector<std::pair<Loop, int>>& blocks, const RenderOptions& opt);

void normalizeBuffer (StereoBuffer& b, float peak = 0.89f);
bool writeWav (const std::string& path, const StereoBuffer& b, int bits = 24);
std::vector<uint8_t> encodeMp3 (const StereoBuffer& b, int kbps = 192);
bool writeMp3 (const std::string& path, const StereoBuffer& b, int kbps = 192);
} // namespace dr
