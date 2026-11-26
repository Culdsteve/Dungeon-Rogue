#include "Renderer.h"
#include "Mixer.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>

extern "C"
{
#include <layer3.h>
}

namespace dr
{
std::vector<PlayEvent> buildEvents (const Loop& loop, const Track& t)
{
    std::vector<PlayEvent> ev;
    const double L = loop.lengthBeats();
    for (auto& n : effectiveNotes (loop, t))
    {
        if (n.start >= L) continue;
        const double end = std::min (L - 1e-4, n.start + n.length);
        ev.push_back ({ n.start, n.pitch, std::clamp (n.velocity, 1, 127) });
        ev.push_back ({ std::max (n.start + 1e-4, end), n.pitch, 0 });
    }
    std::stable_sort (ev.begin(), ev.end(), [] (const PlayEvent& a, const PlayEvent& b)
    {
        if (a.beat != b.beat) return a.beat < b.beat;
        return a.velocity < b.velocity; // offs first
    });
    return ev;
}

void eventsInRange (const std::vector<PlayEvent>& ev, double from, double to, const std::function<void (const PlayEvent&)>& fn)
{
    auto it = std::lower_bound (ev.begin(), ev.end(), from, [] (const PlayEvent& e, double b) { return e.beat < b; });
    for (; it != ev.end() && it->beat < to; ++it) fn (*it);
}

namespace
{
/** Renders every track through its channel strip into `bus` (pre-master). */
void renderInto (const Loop& loop, int repeats, StereoBuffer& bus, size_t offset, double sr, double tail)
{
    const double spb = 60.0 / loop.effectiveBpm() * sr; // samples per beat
    const double L = loop.lengthBeats();
    const size_t bodySamples = (size_t) std::ceil (L * repeats * spb);
    const size_t total = bodySamples + (size_t) (tail * sr);
    if (bus.L.size() < offset + total) { bus.L.resize (offset + total, 0.0f); bus.R.resize (offset + total, 0.0f); }

    std::vector<float> tl (512), tr (512);
    for (auto& t : loop.tracks)
    {
        if (! trackAudible (loop, t) || t.notes.empty()) continue;
        auto ev = buildEvents (loop, t);
        DungeonSynth synth;
        synth.prepare (sr);
        synth.setPatch (t.patch);
        synth.setTempo (loop.effectiveBpm());
        ChannelStrip strip;
        strip.prepare (sr, 512);
        strip.set (t.mix, t.volume, t.pan, loop.effectiveBpm());
        size_t s = 0, evIdx = 0;
        int rep = 0;
        while (s < total)
        {
            size_t nextEv = total;
            if (rep < repeats && evIdx < ev.size())
                nextEv = (size_t) std::llround ((ev[evIdx].beat + rep * L) * spb);
            if (nextEv <= s)
            {
                auto& e = ev[evIdx];
                if (e.velocity > 0) synth.noteOn (e.pitch, e.velocity); else synth.noteOff (e.pitch);
                if (++evIdx >= ev.size()) { evIdx = 0; ++rep; }
                continue;
            }
            const int n = (int) std::min<size_t> ({ (size_t) 512, nextEv - s, total - s });
            synth.render (tl.data(), tr.data(), n);
            strip.process (tl.data(), tr.data(), n);
            for (int i = 0; i < n; ++i)
            {
                bus.L[offset + s + (size_t) i] += tl[(size_t) i];
                bus.R[offset + s + (size_t) i] += tr[(size_t) i];
            }
            s += (size_t) n;
        }
    }
}

void applyMaster (StereoBuffer& b, const MasterSettings& m)
{
    MasterBus master;
    master.prepare (b.sampleRate, 512);
    master.set (m);
    for (size_t i = 0; i < b.size(); i += 512)
    {
        const int n = (int) std::min<size_t> (512, b.size() - i);
        master.process (b.L.data() + i, b.R.data() + i, n);
    }
}
} // namespace

StereoBuffer renderLoop (const Loop& loop, const RenderOptions& opt)
{
    StereoBuffer b;
    b.sampleRate = opt.sampleRate;
    renderInto (loop, std::max (1, opt.repeats), b, 0, opt.sampleRate, opt.tailSeconds);
    applyMaster (b, loop.master);
    if (opt.normalize) normalizeBuffer (b);
    return b;
}

StereoBuffer renderSequence (const std::vector<std::pair<Loop, int>>& blocks, const RenderOptions& opt)
{
    StereoBuffer b;
    b.sampleRate = opt.sampleRate;
    size_t offset = 0;
    for (auto& [loop, reps] : blocks)
    {
        const int r = std::max (1, reps) * std::max (1, opt.repeats);
        renderInto (loop, r, b, offset, opt.sampleRate, opt.tailSeconds);
        offset += (size_t) std::ceil (loop.lengthBeats() * r * 60.0 / loop.effectiveBpm() * opt.sampleRate);
    }
    applyMaster (b, blocks.empty() ? MasterSettings() : blocks.front().first.master);
    if (opt.normalize) normalizeBuffer (b);
    return b;
}

void normalizeBuffer (StereoBuffer& b, float peak)
{
    float m = 0;
    for (size_t i = 0; i < b.size(); ++i) m = std::max ({ m, std::abs (b.L[i]), std::abs (b.R[i]) });
    if (m < 1e-6f) return;
    const float g = peak / m;
    for (size_t i = 0; i < b.size(); ++i) { b.L[i] *= g; b.R[i] *= g; }
    // fade the final 50 ms to avoid a click at the end of the tail
    const size_t fade = std::min (b.size(), (size_t) (b.sampleRate * 0.05));
    for (size_t i = 0; i < fade; ++i)
    {
        const float f = (float) i / (float) fade;
        b.L[b.size() - 1 - i] *= f; b.R[b.size() - 1 - i] *= f;
    }
}

bool writeWav (const std::string& path, const StereoBuffer& b, int bits)
{
    std::ofstream f (path, std::ios::binary);
    if (! f) return false;
    const int bytes = bits == 16 ? 2 : 3;
    const uint32_t dataSize = (uint32_t) (b.size() * 2 * (size_t) bytes);
    auto w32 = [&] (uint32_t v) { f.put ((char) v); f.put ((char) (v >> 8)); f.put ((char) (v >> 16)); f.put ((char) (v >> 24)); };
    auto w16 = [&] (uint16_t v) { f.put ((char) v); f.put ((char) (v >> 8)); };
    f.write ("RIFF", 4); w32 (36 + dataSize); f.write ("WAVE", 4);
    f.write ("fmt ", 4); w32 (16); w16 (1); w16 (2); w32 ((uint32_t) b.sampleRate);
    w32 ((uint32_t) b.sampleRate * 2 * (uint32_t) bytes); w16 ((uint16_t) (2 * bytes)); w16 ((uint16_t) (bytes * 8));
    f.write ("data", 4); w32 (dataSize);
    for (size_t i = 0; i < b.size(); ++i)
        for (float x : { b.L[i], b.R[i] })
        {
            const float c = std::clamp (x, -1.0f, 1.0f);
            if (bytes == 2) w16 ((uint16_t) (int16_t) std::lround (c * 32767.0f));
            else
            {
                const int32_t v = (int32_t) std::lround (c * 8388607.0f);
                f.put ((char) v); f.put ((char) (v >> 8)); f.put ((char) (v >> 16));
            }
        }
    return (bool) f;
}

std::vector<uint8_t> encodeMp3 (const StereoBuffer& b, int kbps)
{
    std::vector<uint8_t> out;
    shine_config_t cfg;
    cfg.wave.channels = 2;
    cfg.wave.samplerate = (int) b.sampleRate;
    shine_set_config_mpeg_defaults (&cfg.mpeg);
    cfg.mpeg.mode = SHINE_JOINT_STEREO;
    cfg.mpeg.bitrate = kbps;
    if (shine_check_config (cfg.wave.samplerate, cfg.mpeg.bitrate) < 0) return out;
    shine_t enc = shine_initialise (&cfg);
    if (enc == nullptr) return out;
    const int spp = shine_samples_per_pass (enc);
    std::vector<int16_t> frame ((size_t) spp * 2);
    for (size_t pos = 0; pos < b.size(); pos += (size_t) spp)
    {
        for (int i = 0; i < spp; ++i)
        {
            const size_t k = pos + (size_t) i;
            const float l = k < b.size() ? b.L[k] : 0.0f, r = k < b.size() ? b.R[k] : 0.0f;
            frame[(size_t) i * 2] = (int16_t) std::lround (std::clamp (l, -1.0f, 1.0f) * 32767.0f);
            frame[(size_t) i * 2 + 1] = (int16_t) std::lround (std::clamp (r, -1.0f, 1.0f) * 32767.0f);
        }
        int written = 0;
        unsigned char* data = shine_encode_buffer_interleaved (enc, frame.data(), &written);
        out.insert (out.end(), data, data + written);
    }
    int written = 0;
    unsigned char* data = shine_flush (enc, &written);
    out.insert (out.end(), data, data + written);
    shine_close (enc);
    return out;
}

bool writeMp3 (const std::string& path, const StereoBuffer& b, int kbps)
{
    auto data = encodeMp3 (b, kbps);
    if (data.empty()) return false;
    std::ofstream f (path, std::ios::binary);
    if (! f) return false;
    f.write ((const char*) data.data(), (std::streamsize) data.size());
    return (bool) f;
}
} // namespace dr
