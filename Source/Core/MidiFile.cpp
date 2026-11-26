#include "MidiFile.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <iterator>

namespace dr
{
namespace
{
constexpr int ppq = 480;

void put32 (std::vector<uint8_t>& v, uint32_t x) { for (int i = 3; i >= 0; --i) v.push_back ((uint8_t) (x >> (i * 8))); }
void put16 (std::vector<uint8_t>& v, uint16_t x) { v.push_back ((uint8_t) (x >> 8)); v.push_back ((uint8_t) x); }
void putVar (std::vector<uint8_t>& v, uint32_t x)
{
    uint8_t buf[5]; int n = 0;
    buf[n++] = x & 0x7f;
    while ((x >>= 7) != 0) buf[n++] = (uint8_t) ((x & 0x7f) | 0x80);
    while (n > 0) v.push_back (buf[--n]);
}

struct Ev { uint32_t tick; int order; std::vector<uint8_t> bytes; };

std::vector<uint8_t> chunk (const char* id, const std::vector<uint8_t>& body)
{
    std::vector<uint8_t> out (id, id + 4);
    put32 (out, (uint32_t) body.size());
    out.insert (out.end(), body.begin(), body.end());
    return out;
}

std::vector<uint8_t> trackChunk (std::vector<Ev> evs, uint32_t endTick)
{
    std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.tick < b.tick || (a.tick == b.tick && a.order < b.order); });
    std::vector<uint8_t> body;
    uint32_t last = 0;
    for (auto& e : evs)
    {
        putVar (body, e.tick - last);
        last = e.tick;
        body.insert (body.end(), e.bytes.begin(), e.bytes.end());
    }
    putVar (body, endTick > last ? endTick - last : 0);
    body.push_back (0xff); body.push_back (0x2f); body.push_back (0x00);
    return chunk ("MTrk", body);
}

Ev meta (uint32_t tick, uint8_t type, const std::vector<uint8_t>& data)
{
    Ev e { tick, 0, { 0xff, type } };
    putVar (e.bytes, (uint32_t) data.size());
    e.bytes.insert (e.bytes.end(), data.begin(), data.end());
    return e;
}

std::vector<Ev> conductor (const Loop& loop, uint32_t tick)
{
    std::vector<Ev> ev;
    const uint32_t us = (uint32_t) std::lround (60000000.0 / loop.effectiveBpm());
    ev.push_back (meta (tick, 0x51, { (uint8_t) (us >> 16), (uint8_t) (us >> 8), (uint8_t) us }));
    uint8_t dd = 2;
    switch (loop.tsDen) { case 2: dd = 1; break; case 8: dd = 3; break; case 16: dd = 4; break; default: dd = 2; }
    ev.push_back (meta (tick, 0x58, { (uint8_t) loop.tsNum, dd, 24, 8 }));
    // key signature (sharps/flats approximated from the parent scale's relative major)
    const auto& st = loop.ks().parentKs().sc().steps;
    const bool minorish = st.size() == 7 && st[2] == 3;
    int majorRoot = minorish ? (loop.key + 3) % 12 : loop.key;
    static const int sf[12] = { 0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5 };
    ev.push_back (meta (tick, 0x59, { (uint8_t) (int8_t) sf[majorRoot], (uint8_t) (minorish ? 1 : 0) }));
    return ev;
}

void addTrackNotes (std::vector<Ev>& ev, const Loop& loop, const Track& t, int channel, uint32_t offsetTick, int repeats)
{
    const auto notes = effectiveNotes (loop, t);
    const double L = loop.lengthBeats();
    for (int r = 0; r < repeats; ++r)
        for (auto& n : notes)
        {
            const uint32_t on = offsetTick + (uint32_t) std::lround ((n.start + r * L) * ppq);
            const uint32_t off = offsetTick + (uint32_t) std::lround ((n.start + n.length + r * L) * ppq);
            ev.push_back ({ on, 2, { (uint8_t) (0x90 | channel), (uint8_t) n.pitch, (uint8_t) std::clamp (n.velocity, 1, 127) } });
            ev.push_back ({ std::max (on + 1, off), 1, { (uint8_t) (0x80 | channel), (uint8_t) n.pitch, 0 } });
        }
}

std::vector<uint8_t> nameBytes (const std::string& s) { return std::vector<uint8_t> (s.begin(), s.end()); }
} // namespace

std::vector<uint8_t> writeMidi (const Loop& loop, int trackIndex, int repeats, bool includeMuted)
{
    std::vector<std::vector<uint8_t>> chunks;
    const uint32_t endTick = (uint32_t) std::lround (loop.lengthBeats() * repeats * ppq);
    auto cond = conductor (loop, 0);
    cond.push_back (meta (0, 0x03, nameBytes (loop.name)));
    chunks.push_back (trackChunk (cond, endTick));
    for (int i = 0; i < (int) loop.tracks.size(); ++i)
    {
        if (trackIndex >= 0 && i != trackIndex) continue;
        const auto& t = loop.tracks[(size_t) i];
        if (! includeMuted && ! trackAudible (loop, t)) continue;
        std::vector<Ev> ev;
        ev.push_back (meta (0, 0x03, nameBytes (t.name)));
        addTrackNotes (ev, loop, t, i % 16, 0, repeats);
        chunks.push_back (trackChunk (ev, endTick));
    }
    std::vector<uint8_t> hdr;
    put16 (hdr, 1); put16 (hdr, (uint16_t) chunks.size()); put16 (hdr, ppq);
    auto out = chunk ("MThd", hdr);
    for (auto& c : chunks) out.insert (out.end(), c.begin(), c.end());
    return out;
}

bool writeMidiFile (const std::string& path, const Loop& loop, int trackIndex, int repeats)
{
    auto data = writeMidi (loop, trackIndex, repeats);
    std::ofstream f (path, std::ios::binary);
    if (! f) return false;
    f.write ((const char*) data.data(), (std::streamsize) data.size());
    return (bool) f;
}

std::vector<uint8_t> writePatternMidi (const std::vector<std::pair<Loop, int>>& blocks)
{
    std::vector<Ev> cond;
    std::map<int, std::vector<Ev>> perRole;
    uint32_t tick = 0;
    for (auto& [loop, reps] : blocks)
    {
        auto c = conductor (loop, tick);
        cond.insert (cond.end(), c.begin(), c.end());
        for (auto& t : loop.tracks)
        {
            if (! trackAudible (loop, t)) continue;
            auto& ev = perRole[(int) t.role];
            addTrackNotes (ev, loop, t, (int) t.role % 16, tick, std::max (1, reps));
        }
        tick += (uint32_t) std::lround (loop.lengthBeats() * std::max (1, reps) * ppq);
    }
    std::vector<std::vector<uint8_t>> chunks;
    chunks.push_back (trackChunk (cond, tick));
    for (auto& [role, ev] : perRole)
    {
        ev.push_back (meta (0, 0x03, nameBytes (roleName ((Role) role))));
        chunks.push_back (trackChunk (ev, tick));
    }
    std::vector<uint8_t> hdr;
    put16 (hdr, 1); put16 (hdr, (uint16_t) chunks.size()); put16 (hdr, ppq);
    auto out = chunk ("MThd", hdr);
    for (auto& c : chunks) out.insert (out.end(), c.begin(), c.end());
    return out;
}

//==============================================================================
bool readMidi (const std::vector<uint8_t>& d, ImportedMidi& out)
{
    out = ImportedMidi();
    size_t pos = 0;
    auto rd32 = [&] () -> uint32_t { if (pos + 4 > d.size()) throw 1; uint32_t v = (uint32_t) d[pos] << 24 | (uint32_t) d[pos + 1] << 16 | (uint32_t) d[pos + 2] << 8 | d[pos + 3]; pos += 4; return v; };
    auto rd16 = [&] () -> uint16_t { if (pos + 2 > d.size()) throw 1; uint16_t v = (uint16_t) (d[pos] << 8 | d[pos + 1]); pos += 2; return v; };
    try
    {
        if (d.size() < 14 || std::string (d.begin(), d.begin() + 4) != "MThd") return false;
        pos = 4;
        const uint32_t hlen = rd32();
        const uint16_t format = rd16(); (void) format;
        const uint16_t ntrk = rd16();
        const uint16_t div = rd16();
        pos = 8 + hlen;
        const double tpq = (div & 0x8000) ? 480.0 : (double) div;
        bool tempoSet = false;
        for (int tr = 0; tr < ntrk && pos + 8 <= d.size(); ++tr)
        {
            if (std::string (d.begin() + (long) pos, d.begin() + (long) pos + 4) != "MTrk") break;
            pos += 4;
            const uint32_t len = rd32();
            const size_t end = std::min (d.size(), pos + len);
            uint32_t tick = 0; uint8_t status = 0;
            std::string name = "Track " + std::to_string (tr + 1);
            std::map<int, std::vector<Note>> byChannel;
            std::map<int, std::pair<uint32_t, int>> open[16];
            auto var = [&] () { uint32_t v = 0; uint8_t c; do { if (pos >= end) throw 1; c = d[pos++]; v = (v << 7) | (c & 0x7f); } while (c & 0x80); return v; };
            while (pos < end)
            {
                tick += var();
                uint8_t b = d[pos];
                if (b & 0x80) { status = b; ++pos; }
                if (status == 0xff)
                {
                    const uint8_t type = d[pos++];
                    const uint32_t l = var();
                    if (type == 0x51 && l == 3 && ! tempoSet)
                    {
                        const uint32_t us = (uint32_t) d[pos] << 16 | (uint32_t) d[pos + 1] << 8 | d[pos + 2];
                        if (us > 0) { out.bpm = 60000000.0 / us; tempoSet = true; }
                    }
                    else if (type == 0x58 && l >= 2) { out.tsNum = d[pos]; out.tsDen = 1 << d[pos + 1]; }
                    else if (type == 0x03) name = std::string (d.begin() + (long) pos, d.begin() + (long) (pos + l));
                    pos += l;
                }
                else if (status == 0xf0 || status == 0xf7) { pos += var(); }
                else
                {
                    const int type = status & 0xf0, ch = status & 0x0f;
                    const int a = d[pos++];
                    int bb = 0;
                    if (type != 0xc0 && type != 0xd0) bb = d[pos++];
                    if (type == 0x90 && bb > 0) open[ch][a] = { tick, bb };
                    else if (type == 0x80 || (type == 0x90 && bb == 0))
                    {
                        auto it = open[ch].find (a);
                        if (it != open[ch].end())
                        {
                            Note n;
                            n.pitch = a; n.start = it->second.first / tpq;
                            n.length = std::max (1.0 / 32.0, (tick - it->second.first) / tpq);
                            n.velocity = it->second.second;
                            byChannel[ch].push_back (n);
                            open[ch].erase (it);
                        }
                    }
                }
            }
            pos = end;
            for (auto& [ch, notes] : byChannel)
            {
                std::sort (notes.begin(), notes.end(), [] (const Note& x, const Note& y) { return x.start < y.start; });
                out.tracks.push_back ({ byChannel.size() > 1 ? name + " ch" + std::to_string (ch + 1) : name, notes });
            }
        }
        return ! out.tracks.empty();
    }
    catch (...) { return false; }
}

bool readMidiFile (const std::string& path, ImportedMidi& out)
{
    std::ifstream f (path, std::ios::binary);
    if (! f) return false;
    std::vector<uint8_t> data ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>());
    return readMidi (data, out);
}
} // namespace dr
