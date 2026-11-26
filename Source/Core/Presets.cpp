// Dungeon Rogue - factory content library.
// Presets are built from hand-written rhythm cells, contours, voicings and progressions,
// combined into a large named library. All pitches are scale-degree / chord-tone relative.
#include "Presets.h"
#include <algorithm>
#include <cmath>

namespace dr
{
namespace
{
using Cell = std::vector<std::pair<double, double>>;

int complexityOf (size_t notesPerBar) { return notesPerBar <= 2 ? 0 : notesPerBar <= 4 ? 1 : 2; }

void addMotifs (std::vector<PartPreset>& out, Role role, int octave,
                const std::vector<Cell>& rhythms, const std::vector<std::vector<int>>& contours,
                const std::vector<const char*>& adj, const std::vector<const char*>& noun, const char* tags)
{
    for (size_t r = 0; r < rhythms.size(); ++r)
        for (size_t c = 0; c < contours.size(); ++c)
        {
            PartPreset p;
            p.role = role; p.kind = PresetKind::Motif; p.octave = octave;
            p.name = std::string (adj[r % adj.size()]) + " " + noun[c % noun.size()];
            double len = 4.0;
            for (auto& h : rhythms[r]) len = std::max (len, std::ceil ((h.first + h.second) / 4.0 - 1e-9) * 4.0);
            p.lengthBeats = len;
            const auto& con = contours[c];
            for (size_t i = 0; i < rhythms[r].size(); ++i)
            {
                const auto& h = rhythms[r][i];
                const bool strong = std::fmod (h.first, 2.0) < 1e-6;
                p.notes.push_back ({ h.first, h.second, con[i % con.size()], strong ? 104 : 86 });
            }
            p.complexity = complexityOf ((size_t) (rhythms[r].size() * 4.0 / len));
            p.tags = tags;
            out.push_back (p);
        }
}
} // namespace

PresetLibrary::PresetLibrary()
{
    //==========================================================================
    // MELODY: 16 rhythm cells x 14 contours = 224
    const double t3 = 2.0 / 3.0;
    std::vector<Cell> melR = {
        { { 0, 2 }, { 2, 2 } },
        { { 0, 1 }, { 1, 1 }, { 2, 2 } },
        { { 0, 3 }, { 3, 1 } },
        { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 2 } },
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } },
        { { 0, 2 }, { 2, 1 }, { 3, 1 } },
        { { 0, 4 } },
        { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 1 }, { 2, 2 } },
        { { 0, 1 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 2 } },
        { { 0, 2.5 }, { 2.5, 0.5 }, { 3, 1 } },
        { { 0, 0.75 }, { 0.75, 0.25 }, { 1, 1 }, { 2, 1.5 }, { 3.5, 0.5 } },
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 0.5 }, { 3.5, 0.5 } },
        { { 0, 3 }, { 3, 1 }, { 4, 4 } },
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 2 }, { 6, 2 } },
        { { 0, t3 }, { t3, t3 }, { 2 * t3, t3 }, { 2, 2 } },
        { { 1, 1 }, { 2, 1 }, { 3, 1 } },
    };
    std::vector<std::vector<int>> melC = {
        { 0, 1, 2, 4, 2, 1 }, { 4, 3, 2, 1, 0 }, { 0, 2, 4, 7, 4, 2 }, { 2, 1, 0, -1, 0 },
        { 4, 5, 4, 2, 0 }, { 0, -1, -3, -1, 0 }, { 7, 6, 4, 2 }, { 2, 4, 3, 1, 2 },
        { 0, 4, 2, 3, 1 }, { 4, 2, 0, 2, 4, 7 }, { 0, 0, 1, 2, 2 }, { 2, 3, 4, 5, 4, 2 },
        { 0, -3, -1, 0, 2 }, { 4, 7, 6, 4, 3, 2 },
    };
    addMotifs (parts, Role::Melody, 5, melR, melC,
               { "Hollow", "Ashen", "Moonlit", "Forsaken", "Silver", "Weeping", "Ancient", "Frozen", "Gilded", "Shadowed", "Wandering", "Solemn", "Ember", "Mournful", "Starlit", "Veiled" },
               { "Lament", "Hymn", "Ballad", "Vigil", "Psalm", "Air", "Dirge", "Canticle", "Reverie", "Litany", "Elegy", "Requiem", "Carol", "Rune" },
               "melody");

    //==========================================================================
    // COUNTER MELODY: 14 x 12 = 168 (longer values, answering phrases)
    std::vector<Cell> ctrR = {
        { { 0, 4 } },
        { { 0, 2 }, { 2, 2 } },
        { { 1, 1 }, { 2, 2 } },
        { { 0.5, 1.5 }, { 2, 2 } },
        { { 2, 2 } },
        { { 0, 3 }, { 3, 1 } },
        { { 1, 3 } },
        { { 0, 1 }, { 1, 3 } },
        { { 2, 1 }, { 3, 1 } },
        { { 0, 2 }, { 3, 1 } },
        { { 0, 1.5 }, { 1.5, 2.5 } },
        { { 0, 2 }, { 2, 1 }, { 3, 1 } },
        { { 2, 2 }, { 4, 4 } },
        { { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 4 } },
    };
    std::vector<std::vector<int>> ctrC = {
        { 2, 0 }, { 4, 2 }, { 2, 1, 0 }, { -1, 0 }, { 4, 3, 2 }, { 0, 2 },
        { 2, 4, 2 }, { 4, 5, 4 }, { -3, -1 }, { 2, 2, 1 }, { 0, -1, 0, 2 }, { 4, 2, 3, 1 },
    };
    addMotifs (parts, Role::Counter, 4, ctrR, ctrC,
               { "Echoing", "Distant", "Mirrored", "Whispered", "Answering", "Drifting", "Pale", "Hidden", "Fading", "Woven", "Twilight", "Murmured", "Lantern", "Smoke" },
               { "Reply", "Shadow", "Refrain", "Thread", "Response", "Undertow", "Murmur", "Wake", "Trail", "Breath", "Ripple", "Spiral" },
               "counter");

    //==========================================================================
    // BASS: 12 x 10 = 120
    std::vector<Cell> bassR = {
        { { 0, 4 } },
        { { 0, 2 }, { 2, 2 } },
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } },
        { { 0, 3 }, { 3, 1 } },
        { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 2 } },
        { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 0.5 }, { 2.5, 0.5 }, { 3, 0.5 }, { 3.5, 0.5 } },
        { { 0, 2 }, { 2, 1 }, { 3, 1 } },
        { { 0, 1 }, { 1, 1 }, { 2, 2 } },
        { { 0, 0.75 }, { 0.75, 0.25 }, { 1, 1 }, { 2, 0.75 }, { 2.75, 0.25 }, { 3, 1 } },
        { { 0, 3.5 }, { 3.5, 0.5 } },
        { { 0, 1 }, { 2, 1 } },
        { { 0, 8 } },
    };
    std::vector<std::vector<int>> bassC = {
        { 0 }, { 0, 7 }, { 0, 4 }, { 0, 4, 7, 4 }, { 0, 0, 4, 0 },
        { 0, 6, 5, 4 }, { 0, 2, 4, 2 }, { 0, -3 }, { 0, 4, 0, -3 }, { 0, 1, 2, 4 },
    };
    addMotifs (parts, Role::Bass, 2, bassR, bassC,
               { "Deep", "Iron", "Grave", "Stone", "Rumbling", "Pulsing", "Marching", "Heavy", "Galloping", "Sunken", "Sparse", "Abyssal" },
               { "Root", "Pillar", "Foundation", "Crypt Floor", "Keel", "Anchor", "Descent", "Pedal", "Tread", "Ascent" },
               "bass");

    //==========================================================================
    // CHORDS (comping): 10 hit patterns x 10 voicings = 100
    std::vector<std::pair<const char*, Cell>> compR = {
        { "Held", { { 0, 4 } } },
        { "Halves", { { 0, 2 }, { 2, 2 } } },
        { "Quarters", { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } } },
        { "Dotted", { { 0, 1.5 }, { 1.5, 2.5 } } },
        { "Long-Short", { { 0, 3 }, { 3, 1 } } },
        { "Stabs", { { 0, 0.5 }, { 1, 0.5 }, { 2, 0.5 }, { 3, 0.5 } } },
        { "Processional", { { 0, 2 }, { 2, 1 }, { 3, 1 } } },
        { "Offbeat", { { 1, 1 }, { 3, 1 } } },
        { "Lilt", { { 0, 0.75 }, { 0.75, 0.25 }, { 1, 3 } } },
        { "Triplet Halves", { { 0, 4.0 / 3 }, { 4.0 / 3, 4.0 / 3 }, { 8.0 / 3, 4.0 / 3 } } },
    };
    std::vector<std::pair<const char*, std::vector<int>>> compV = {
        { "Triad", { 0, 1, 2 } }, { "1st Inv", { 1, 2, 4 } }, { "2nd Inv", { 2, 4, 5 } }, { "Open", { 0, 2, 5 } },
        { "Spread", { 0, 2, 4, 5 } }, { "Full", { 0, 1, 2, 4 } }, { "Power", { 0, 2, 4 } }, { "Add9", { 0, 1, 2, 3 } },
        { "Low Shell", { -4, 0, 1 } }, { "High", { 4, 5, 6 } },
    };
    for (auto& r : compR)
        for (auto& v : compV)
        {
            PartPreset p;
            p.role = Role::Chords; p.kind = PresetKind::ChordHits; p.octave = 4;
            p.name = std::string (r.first) + " " + v.first;
            for (auto& h : r.second) p.notes.push_back ({ h.first, h.second, 0, std::fmod (h.first, 2.0) < 1e-6 ? 96 : 80 });
            p.voicing = v.second;
            p.complexity = complexityOf (r.second.size());
            p.tags = "chords";
            parts.push_back (p);
        }

    //==========================================================================
    // PADS / STRINGS: 9 shapes x 12 voicings = 108 (relative to chord span, voice-led)
    std::vector<std::pair<const char*, Cell>> padShapes = {
        { "Sustained", { { 0, 1 } } },
        { "Twin Swell", { { 0, 0.5 }, { 0.5, 0.5 } } },
        { "Long Breath", { { 0, 0.75 }, { 0.75, 0.25 } } },
        { "Late Bloom", { { 0, 0.25 }, { 0.25, 0.75 } } },
        { "Tidal", { { 0, 0.5 }, { 0.5, 0.25 }, { 0.75, 0.25 } } },
        { "Fading", { { 0, 0.875 } } },
        { "Rising Mist", { { 0.125, 0.875 } } },
        { "Three Winds", { { 0, 1.0 / 3 }, { 1.0 / 3, 1.0 / 3 }, { 2.0 / 3, 1.0 / 3 } } },
        { "Heartbeat", { { 0, 0.5 }, { 0.5, 0.5 } } },
    };
    std::vector<std::pair<const char*, std::vector<int>>> padV = {
        { "Veil", { 0, 1, 2 } }, { "Cathedral", { 0, 2, 4 } }, { "Abyss", { -2, 0, 1 } }, { "Halo", { 0, 1, 2, 4 } },
        { "Aurora", { 0, 2, 4, 5 } }, { "Mist", { 1, 2, 4 } }, { "Tenth", { 0, 2, 5 } }, { "Throne", { -4, 0, 1, 2 } },
        { "Nebula", { 0, 1, 2, 3 } }, { "Lantern", { 0, 2, 3, 5 } }, { "Spire", { 2, 4, 5 } }, { "Glacier", { 0, 4, 5, 6 } },
    };
    for (auto& s : padShapes)
        for (auto& v : padV)
        {
            PartPreset p;
            p.role = Role::Pads; p.kind = PresetKind::ChordHits; p.octave = 3; p.relativeToChord = true;
            p.name = std::string (v.first) + " " + s.first;
            for (size_t i = 0; i < s.second.size(); ++i)
                p.notes.push_back ({ s.second[i].first, s.second[i].second, 0, i == 0 ? 92 : (std::string (s.first) == "Heartbeat" ? 70 : 82) });
            p.voicing = v.second;
            p.complexity = complexityOf (s.second.size());
            p.tags = "pads";
            parts.push_back (p);
        }

    //==========================================================================
    // ARPEGGIOS: 12 shapes x 5 rates x 2 gates = 120
    std::vector<std::pair<const char*, std::vector<int>>> arpSeq = {
        { "Ascend", { 0, 1, 2, 4 } }, { "Descend", { 4, 2, 1, 0 } }, { "Wave", { 0, 1, 2, 4, 2, 1 } },
        { "Broken", { 0, 2, 1, 4 } }, { "Harp Roll", { 0, 1, 2, 4, 5, 6, 8 } }, { "Alberti", { 0, 2, 1, 2 } },
        { "Pinky", { 0, 4, 2, 4 } }, { "Tremolo", { 0, 2, 0, 2 } }, { "Cascade", { 6, 5, 4, 2, 1, 0 } },
        { "Wide", { -4, 0, 2, 5 } }, { "Pedal", { 0, 4, 1, 4, 2, 4 } }, { "Spiral", { 0, 1, 2, 4, 5, 6 } },
    };
    std::vector<std::pair<const char*, double>> arpRate = { { "16ths", 0.25 }, { "8ths", 0.5 }, { "Triplets", 1.0 / 3 }, { "Quarters", 1.0 }, { "Dotted 8ths", 0.75 } };
    for (auto& s : arpSeq)
        for (auto& r : arpRate)
            for (int g = 0; g < 2; ++g)
            {
                PartPreset p;
                p.role = Role::Arp; p.kind = PresetKind::Arp; p.octave = 4;
                p.name = std::string (s.first) + " " + r.first + (g == 0 ? " Legato" : " Staccato");
                p.seq = s.second; p.step = r.second; p.gate = g == 0 ? 0.98 : 0.45;
                p.complexity = r.second <= 0.34 ? 2 : r.second <= 0.5 ? 1 : 0;
                p.tags = "arp";
                parts.push_back (p);
                arpAssist.push_back (p);
            }

    //==========================================================================
    // RHYTHM PRESETS: 25 base cells x 4 variations = 100
    std::vector<std::pair<const char*, Cell>> rBase = {
        { "March", { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } } },
        { "Processional", { { 0, 2 }, { 2, 1 }, { 3, 1 } } },
        { "Waltz", { { 0, 2 }, { 2, 1 }, { 3, 1 } } },
        { "Lilting Six", { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 1.5 }, { 3.5, 0.5 } } },
        { "Sparse Ambient", { { 0, 4 } } },
        { "Heartbeat", { { 0, 0.5 }, { 0.5, 1.5 }, { 2, 0.5 }, { 2.5, 1.5 } } },
        { "Ritual Drum", { { 0, 1 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 1 }, { 3, 1 } } },
        { "Triplet Gallop", { { 0, 1.0 / 3 }, { 1.0 / 3, 1.0 / 3 }, { 2.0 / 3, 1.0 / 3 }, { 1, 1 }, { 2, 1.0 / 3 }, { 7.0 / 3, 1.0 / 3 }, { 8.0 / 3, 1.0 / 3 }, { 3, 1 } } },
        { "Dotted Pulse", { { 0, 1.5 }, { 1.5, 1.5 }, { 3, 1 } } },
        { "Tolling Bell", { { 0, 2 }, { 2, 2 } } },
        { "Funeral Step", { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 2 } } },
        { "Hunter's Run", { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 1 }, { 3, 1 } } },
        { "Siege Engine", { { 0, 0.75 }, { 0.75, 0.25 }, { 1, 0.75 }, { 1.75, 0.25 }, { 2, 1 }, { 3, 1 } } },
        { "Candle Flicker", { { 0, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 3, 1 } } },
        { "Offbeat Echo", { { 0.5, 0.5 }, { 1.5, 0.5 }, { 2.5, 0.5 }, { 3.5, 0.5 } } },
        { "Long Short", { { 0, 3 }, { 3, 1 } } },
        { "Syncopated Rune", { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 0.5 }, { 2, 2 } } },
        { "Tavern Jig", { { 0, 2.0 / 3 }, { 2.0 / 3, 1.0 / 3 }, { 1, 2.0 / 3 }, { 5.0 / 3, 1.0 / 3 }, { 2, 2.0 / 3 }, { 8.0 / 3, 1.0 / 3 }, { 3, 1 } } },
        { "Slow Chant", { { 0, 2 }, { 2, 1.5 }, { 3.5, 0.5 } } },
        { "Forge Hammer", { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 1 }, { 2, 0.5 }, { 2.5, 0.5 }, { 3, 1 } } },
        { "Drip Echo", { { 0, 0.25 }, { 0.75, 0.25 }, { 1.5, 0.25 }, { 2.25, 0.25 }, { 3, 1 } } },
        { "Pilgrim", { { 0, 1 }, { 1, 2 }, { 3, 1 } } },
        { "Watchtower", { { 0, 1 }, { 2, 1 } } },
        { "Moth Wings", { { 0, 0.5 }, { 0.5, 0.5 }, { 2, 0.5 }, { 2.5, 0.5 } } },
        { "Crown Fanfare", { { 0, 0.75 }, { 0.75, 0.25 }, { 1, 0.75 }, { 1.75, 0.25 }, { 2, 2 } } },
    };
    for (auto& b : rBase)
    {
        for (int var = 0; var < 4; ++var)
        {
            RhythmPreset r;
            Cell c = b.second;
            std::string suffix;
            if (var == 1) // sparse: drop off-beat hits, extend previous
            {
                Cell s;
                for (auto& h : c) if (std::fmod (h.first, 1.0) < 1e-6) s.push_back (h);
                if (s.empty()) s.push_back ({ 0, 4 });
                for (size_t i = 0; i < s.size(); ++i) s[i].second = (i + 1 < s.size() ? s[i + 1].first : 4.0) - s[i].first;
                c = s; suffix = " Sparse";
            }
            else if (var == 2) // pickup into the next bar
            {
                if (c.back().first < 3.75 - 1e-6)
                {
                    c.back().second = std::min (c.back().second, 3.75 - c.back().first);
                    c.push_back ({ 3.75, 0.25 });
                }
                suffix = " Pickup";
            }
            else if (var == 3) // doubled: twice as fast
            {
                Cell d;
                for (auto& h : c) d.push_back ({ h.first * 0.5, h.second * 0.5 });
                for (auto& h : c) d.push_back ({ 2.0 + h.first * 0.5, h.second * 0.5 });
                c = d; suffix = " Doubled";
            }
            r.name = std::string (b.first) + suffix;
            r.hits = c;
            for (auto& h : c) r.accents.push_back (std::fmod (h.first, 2.0) < 1e-6 ? 110 : std::fmod (h.first, 1.0) < 1e-6 ? 92 : 76);
            rhythms.push_back (r);

            // every rhythm also exists as a pitched percussion part for Rhythm tracks
            PartPreset p;
            p.role = Role::Rhythm; p.kind = PresetKind::Motif; p.octave = 2;
            p.name = r.name;
            for (size_t i = 0; i < c.size(); ++i)
                p.notes.push_back ({ c[i].first, std::max (0.25, c[i].second * 0.8), (i % 4 == 3 && c.size() > 3) ? -3 : 0, r.accents[i] });
            p.complexity = complexityOf (c.size());
            p.tags = "rhythm";
            parts.push_back (p);
        }
    }

    //==========================================================================
    // DRONES
    std::vector<std::pair<const char*, std::vector<int>>> drones = {
        { "Root Drone", { 0 } }, { "Root + Fifth", { 0, 2 } }, { "Root + Octave", { 0, 4 } }, { "Open Fifths", { 0, 2, 4 } },
        { "Low Root Rumble", { -4, 0 } }, { "Fifth Pedal", { 2 } }, { "Wide Drone", { -4, 2, 4 } }, { "Organ Point", { -4, 0, 2, 4 } },
    };
    for (int pedal = 0; pedal < 2; ++pedal)
        for (auto& d : drones)
        {
            PartPreset p;
            p.role = Role::Drone; p.kind = PresetKind::Drone; p.octave = 2;
            p.name = std::string (d.first) + (pedal ? " (Tonic Pedal)" : " (Follows Chords)");
            p.voicing = d.second;
            p.relativeToChord = pedal == 0;
            p.complexity = 0;
            p.tags = "drone";
            parts.push_back (p);
        }

    //==========================================================================
    // PROGRESSIONS: 52 hand-written x 3 variations = 156
    std::vector<ProgressionPreset> base = {
        { "Crypt Descent", "1 6 3 7", "crypt ruins throne" },
        { "Tomb Procession", "1 4 1 5", "crypt throne" },
        { "Neapolitan Shadow", "1 b2M 1 b2M", "crypt tower" },
        { "Lament Bass", "1 7 6 5", "crypt ruins winter" },
        { "Haunted Hall", "1 6 4 5", "crypt tower winter" },
        { "Plague Bells", "1 1 6 7", "crypt" },
        { "Black Chapel", "1 4 6 5M", "crypt throne" },
        { "Dungeon Stair", "1 7 6 7", "crypt ruins" },
        { "Grave Moss", "1 3 6 4", "crypt forest" },
        { "Lich King", "1 6 2d 5M", "crypt tower throne" },
        { "Elder Forest", "1 4 1 7", "forest celestial" },
        { "Mossy Path", "1 3 4 1", "forest tavern" },
        { "Hollow Oak", "1 7 4 1", "forest ruins" },
        { "Fairy Ring", "1 2 4 1", "forest celestial" },
        { "Moonlit Glade", "1 6 7 1", "forest winter" },
        { "Druid Circle", "1 5m 4 1", "forest ruins" },
        { "Whispering Pines", "1 4 7 3", "forest winter" },
        { "Wizard's Study", "1 4 2d 5M", "tower" },
        { "Arcane Spiral", "1 b6M b7M 1", "tower celestial" },
        { "Star Chart", "1 2 3 2", "tower celestial" },
        { "Grimoire", "1 3 4 5M", "tower crypt" },
        { "Spellbound", "1 6 2 5M", "tower throne" },
        { "Astral Door", "1 4m 1 4m", "tower celestial" },
        { "Frozen Keep", "1 6 3 4", "winter" },
        { "Snowbound Wall", "1 7 3 4", "winter ruins" },
        { "Ice Throne", "1 5 6 3", "winter throne" },
        { "Long Night", "1 1 4 4", "winter crypt" },
        { "Blizzard Watch", "1 6 1 7", "winter" },
        { "Hearthfire", "1 4 5 1", "tavern" },
        { "Mead Hall", "1 5 6 4", "tavern throne" },
        { "Bard's Tale", "1 6 4 5", "tavern forest" },
        { "Wandering Minstrel", "1 4 1 5 6 4 5 1", "tavern" },
        { "Crossroads Inn", "1 7 6 5M", "tavern ruins" },
        { "Crowned Hall", "1 4 5 6", "throne" },
        { "Royal Decree", "1 6 4 5M", "throne" },
        { "Coronation", "1 3 4 5", "throne celestial" },
        { "Banner Raised", "1 7 6 7 1 4 5 1", "throne tavern" },
        { "Kingdom's Fall", "1 6 3 7 4 1 5M 1", "throne ruins" },
        { "Fallen Citadel", "1 7 6 3", "ruins" },
        { "Dusk on Stone", "1 4 6 7", "ruins forest" },
        { "Forgotten Shrine", "1 b2M 7 1", "ruins crypt" },
        { "Broken Aqueduct", "1 3 7 4", "ruins" },
        { "Sunken Temple", "1 6 7 5", "ruins winter" },
        { "Celestial Gate", "1 2 4 6", "celestial" },
        { "Starlit Bridge", "1 5 4 4", "celestial forest" },
        { "Moon Choir", "1 4 6 4", "celestial winter" },
        { "Aether Drift", "1s2 4 1s2 5s4", "celestial tower" },
        { "Nebula Hymn", "1 3 6 4", "celestial" },
        { "Single Drone", "1 1", "crypt celestial winter" },
        { "Two-Chord Trance", "1 7", "ruins forest crypt" },
        { "Pendulum", "1 6", "winter tower" },
        { "Three Torches", "1 4 7", "crypt tavern" },
    };
    for (auto& b : base)
    {
        progressions.push_back (b);
        auto prog = parseProgression (b.text);
        // Cadence variant: dominant major at the end (harmonic flavour)
        {
            auto p2 = prog;
            if (p2.size() > 1) p2.back() = parseProgression ("5M")[0];
            progressions.push_back ({ b.name + " (Cadence)", progressionToText (p2), b.moods });
        }
        // Suspended variant: tonic chords become sus2, very ambient
        {
            auto p3 = prog;
            for (auto& c : p3) if (c.degree == 0 && c.accidental == 0) c.q = ChordQ::Sus2;
            progressions.push_back ({ b.name + " (Suspended)", progressionToText (p3), b.moods + " celestial" });
        }
    }

    //==========================================================================
    // MOODS
    moods = {
        { "Crypt", { "Phrygian", "Natural Minor", "Harmonic Minor", "Locrian", "In Sen" }, 50, 72, { 404, 304 },
          { Role::Pads, Role::Melody, Role::Bass, Role::Counter, Role::Drone },
          { "Crypt Choir", "Ritual Bells", "Catacomb Bass", "Shadow Oboe", "Abyss Drone" },
          "Cold stone, chanting monks and tolling bells.", "" },
        { "Enchanted Forest", { "Dorian", "Pentatonic Minor", "Mixolydian", "Natural Minor" }, 64, 92, { 404, 608, 304 },
          { Role::Arp, Role::Melody, Role::Pads, Role::Bass, Role::Counter },
          { "Forest Harp", "Ancient Flute", "Velvet Shroud", "Dungeon Sub", "Glass Lute" },
          "Harp arpeggios, flutes and soft moss-green pads.", "" },
        { "Wizard's Tower", { "Harmonic Minor", "Melodic Minor", "Hungarian Minor", "Double Harmonic" }, 70, 96, { 404, 304, 708 },
          { Role::Chords, Role::Melody, Role::Arp, Role::Bass, Role::Pads },
          { "Dark Harpsichord", "Wizard Organ", "Rune Arp", "Grim Cello Bass", "Starfall Pad" },
          "Arcane harpsichords, organs and spiralling arps.", "" },
        { "Winter Keep", { "Natural Minor", "Dorian", "Pentatonic Minor", "Hirajoshi" }, 48, 68, { 404, 304 },
          { Role::Pads, Role::Melody, Role::Drone, Role::Counter, Role::Bass },
          { "Frozen Pad", "Moonlit Celesta", "Ember Drone", "Winter Strings", "Dungeon Sub" },
          "Icy pads, celesta and endless snow drones.", "" },
        { "Tavern", { "Dorian", "Mixolydian", "Major (Ionian)", "Pentatonic Major" }, 88, 120, { 608, 304, 404 },
          { Role::Chords, Role::Melody, Role::Bass, Role::Rhythm, Role::Counter },
          { "Dulcimer Rune", "Ancient Flute", "Grim Cello Bass", "Ritual Frame Drum", "Reed Harmonium" },
          "Dulcimers, jigs and the warmth of the hearth.", "" },
        { "Throne Room", { "Natural Minor", "Harmonic Minor", "Major (Ionian)" }, 60, 84, { 404, 304 },
          { Role::Pads, Role::Melody, Role::Bass, Role::Rhythm, Role::Chords },
          { "Castle Strings", "Horn of the Keep", "Catacomb Bass", "Timpani Doom", "Chapel Organ" },
          "Brass fanfares, timpani and regal strings.", "" },
        { "Ruins at Dusk", { "Natural Minor", "Dorian", "Phrygian Dominant", "Phrygian" }, 56, 78, { 404, 608 },
          { Role::Pads, Role::Melody, Role::Bass, Role::Counter, Role::Drone },
          { "Mellotron Mist", "Bone Whistle", "Grim Cello Bass", "Cassette Keep", "Lich Breath" },
          "Worn tape, dusty mellotron and a fading sun.", "" },
        { "Celestial", { "Lydian", "Major (Ionian)", "Pentatonic Major", "Mixolydian" }, 46, 70, { 404, 304 },
          { Role::Pads, Role::Arp, Role::Melody, Role::Drone, Role::Counter },
          { "Celestial Shimmer", "Fairy Ring Arp", "Moonlit Celesta", "Elven Glow", "Cathedral Ah" },
          "Starlight, shimmering bells and endless reverb.", "" },
    };
    addMoodContent();
}

const PresetLibrary& PresetLibrary::get()
{
    static const PresetLibrary lib;
    return lib;
}

std::vector<const PartPreset*> PresetLibrary::partsFor (Role r) const
{
    std::vector<const PartPreset*> out;
    for (auto& p : parts) if (p.role == r) out.push_back (&p);
    return out;
}

const PartPreset* PresetLibrary::findPart (const std::string& name) const
{
    for (auto& p : parts) if (p.name == name) return &p;
    return nullptr;
}

const RhythmPreset* PresetLibrary::findRhythm (const std::string& name) const
{
    for (auto& r : rhythms) if (r.name == name) return &r;
    return nullptr;
}

const ProgressionPreset* PresetLibrary::findProgression (const std::string& name) const
{
    for (auto& p : progressions) if (p.name == name) return &p;
    return nullptr;
}

const MoodPreset* PresetLibrary::findMood (const std::string& name) const
{
    for (auto& m : moods) if (m.name == name) return &m;
    return nullptr;
}

std::vector<std::string> PresetLibrary::namesFor (Role r) const
{
    std::vector<std::string> n;
    for (auto& p : parts) if (p.role == r) n.push_back (p.name);
    return n;
}

std::vector<std::string> PresetLibrary::rhythmNames() const
{
    std::vector<std::string> n;
    for (auto& r : rhythms) n.push_back (r.name);
    return n;
}

std::vector<std::string> PresetLibrary::progressionNames() const
{
    std::vector<std::string> n;
    for (auto& p : progressions) n.push_back (p.name);
    return n;
}

std::vector<std::string> PresetLibrary::moodNames() const
{
    std::vector<std::string> n;
    for (auto& m : moods) n.push_back (m.name);
    return n;
}

std::string defaultPatchFor (Role r, const std::string& mood)
{
    if (auto* m = PresetLibrary::get().findMood (mood))
        for (size_t i = 0; i < m->roles.size() && i < m->patches.size(); ++i)
            if (m->roles[i] == r) return m->patches[i];
    switch (r)
    {
        case Role::Melody:  return "Ancient Flute";
        case Role::Counter: return "Shadow Oboe";
        case Role::Chords:  return "Dark Harpsichord";
        case Role::Pads:    return "Crypt Choir";
        case Role::Bass:    return "Catacomb Bass";
        case Role::Arp:     return "Forest Harp";
        case Role::Rhythm:  return "War Drum";
        case Role::Drone:   return "Ember Drone";
        default:            return "Crypt Choir";
    }
}
} // namespace dr
