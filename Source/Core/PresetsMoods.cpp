// Dungeon Rogue - content for the cheerful, mysterious, nostalgic, epic and dreamy moods.
#include "Presets.h"
#include <algorithm>
#include <cmath>

namespace dr
{
namespace
{
using Cell = std::vector<std::pair<double, double>>;

int complexityOf (size_t notesPerBar) { return notesPerBar <= 2 ? 0 : notesPerBar <= 4 ? 1 : 2; }

void motifs (std::vector<PartPreset>& out, Role role, int octave, const std::vector<Cell>& rhythms, const std::vector<std::vector<int>>& contours,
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
            for (size_t i = 0; i < rhythms[r].size(); ++i)
            {
                const auto& h = rhythms[r][i];
                const bool strong = std::fmod (h.first, 2.0) < 1e-6;
                p.notes.push_back ({ h.first, h.second, contours[c][i % contours[c].size()], strong ? 104 : 88 });
            }
            p.complexity = complexityOf ((size_t) (rhythms[r].size() * 4.0 / len));
            p.tags = tags;
            out.push_back (p);
        }
}

void hits (std::vector<PartPreset>& out, Role role, int octave, bool relative, const std::vector<std::pair<const char*, Cell>>& shapes,
           const std::vector<std::pair<const char*, std::vector<int>>>& voicings, bool voicingFirst, const char* tags)
{
    for (auto& s : shapes)
        for (auto& v : voicings)
        {
            PartPreset p;
            p.role = role; p.kind = PresetKind::ChordHits; p.octave = octave; p.relativeToChord = relative;
            p.name = voicingFirst ? std::string (v.first) + " " + s.first : std::string (s.first) + " " + v.first;
            for (size_t i = 0; i < s.second.size(); ++i)
                p.notes.push_back ({ s.second[i].first, s.second[i].second, 0, i == 0 ? 96 : 84 });
            p.voicing = v.second;
            p.complexity = complexityOf (s.second.size());
            p.tags = tags;
            out.push_back (p);
        }
}
} // namespace

void PresetLibrary::addMoodContent()
{
    const double t3 = 1.0 / 3.0;

    // ---------------- melodies
    motifs (parts, Role::Melody, 5,
            { { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 1 }, { 2, 0.5 }, { 2.5, 0.5 }, { 3, 1 } },
              { { 0, 1 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 1 }, { 3, 1 } },
              { { 0, 0.75 }, { 0.75, 0.25 }, { 1, 0.75 }, { 1.75, 0.25 }, { 2, 2 } },
              { { 0, 1 }, { 1, 0.5 }, { 1.5, 1 }, { 2.5, 0.5 }, { 3, 1 } },
              { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 2 } },
              { { 0, 2 }, { 2, 0.5 }, { 2.5, 0.5 }, { 3, 1 } } },
            { { 0, 2, 4, 7, 4, 2 }, { 4, 2, 4, 7, 9, 7 }, { 0, 4, 2, 5, 4, 7 }, { 7, 6, 4, 5, 4, 2 }, { 2, 4, 5, 4, 2, 0 }, { 0, 1, 2, 4, 5, 7 }, { 4, 4, 5, 7, 4, 2 }, { 0, 4, 7, 4, 9, 7 } },
            { "Merry", "Golden", "Sunny", "Jolly", "Bright", "Nimble" },
            { "Jig", "Reel", "Morning", "Festival", "Meadow", "Ribbon", "Song", "Garland" }, "bright");
    motifs (parts, Role::Melody, 5,
            { { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 2 } },
              { { 0, 0.75 }, { 0.75, 0.25 }, { 1, 1 }, { 2, 1 }, { 3, 1 } },
              { { 0, 3 }, { 3, 0.5 }, { 3.5, 0.5 } },
              { { 0, 1 }, { 1, 1 }, { 2, 1.5 }, { 3.5, 0.5 } } },
            { { 0, 4, 7, 7, 9, 7 }, { 0, 0, 4, 7, 4 }, { 7, 9, 7, 4, 2, 4 }, { 0, -3, 0, 4, 7 }, { 4, 7, 9, 11, 9, 7 }, { 7, 4, 2, 0, 2, 4 } },
            { "Valiant", "Thundering", "Soaring", "Heroic" },
            { "Anthem", "Charge", "Banner", "Oath", "Triumph", "Fanfare" }, "epic");
    motifs (parts, Role::Melody, 5,
            { { { 0, 4 } }, { { 0, 3 }, { 3, 1 } }, { { 0, 2 }, { 2, 2 } }, { { 1, 3 } } },
            { { 4, 6 }, { 2, 4, 6 }, { 7, 6 }, { 4, 3, 1 }, { 0, 2, 1 }, { 6, 4 } },
            { "Hazy", "Floating", "Silken", "Lunar" },
            { "Daydream", "Lullaby", "Cloud", "Halo", "Petal", "Wish" }, "dreamy");
    motifs (parts, Role::Melody, 5,
            { { { 0, 1 }, { 1, 1 }, { 2, 0.5 }, { 2.5, 1.5 } }, { { 0, 0.5 }, { 1, 0.5 }, { 1.5, 1 }, { 3, 1 } }, { { 0, 1.5 }, { 2, 0.5 }, { 2.5, 0.5 }, { 3, 1 } } },
            { { 0, 1, -2, 0 }, { 4, 5, 1, 2 }, { 0, -1, 3, 2 }, { 2, 3, 0, -2 }, { 7, 8, 6, 4 } },
            { "Veiled", "Cryptic", "Masked" },
            { "Riddle", "Cipher", "Secret", "Omen", "Enigma" }, "mysterious");

    // ---------------- counter melodies
    motifs (parts, Role::Counter, 4,
            { { { 0, 2 }, { 2, 2 } }, { { 1, 1 }, { 2, 1 }, { 3, 1 } }, { { 0, 1 }, { 1, 1 }, { 2, 2 } }, { { 2, 1 }, { 3, 0.5 }, { 3.5, 0.5 } }, { { 0, 4 } }, { { 0.5, 1.5 }, { 2, 1 }, { 3, 1 } } },
            { { 2, 4, 2 }, { 4, 5, 4, 2 }, { 0, -1, 0, 2 }, { 2, 1, 2, 4 }, { 4, 2, 0 }, { 7, 4, 5 } },
            { "Gentle", "Playful", "Soft", "Rosy", "Feathered", "Breezy" },
            { "Harmony", "Chime", "Duet", "Whisper", "Glow", "Bloom" }, "bright dreamy");

    // ---------------- bass
    motifs (parts, Role::Bass, 2,
            { { { 0, 1 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 1 }, { 3, 1 } },
              { { 0, 0.5 }, { 0.5, 0.25 }, { 0.75, 0.25 }, { 1, 0.5 }, { 1.5, 0.25 }, { 1.75, 0.25 }, { 2, 0.5 }, { 2.5, 0.25 }, { 2.75, 0.25 }, { 3, 1 } },
              { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } },
              { { 0, 0.5 }, { 0.5, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 0.5 }, { 2.5, 0.5 }, { 3, 0.5 }, { 3.5, 0.5 } },
              { { 0, 1.5 }, { 1.5, 1.5 }, { 3, 1 } },
              { { 0, 2 }, { 2, 1.5 }, { 3.5, 0.5 } } },
            { { 0, 4, 0, 4 }, { 0, 7, 0, 7 }, { 0, 2, 4, 5 }, { 0, 4, 5, 4 }, { 0, 0, -3, -1 } },
            { "Bouncing", "Rolling", "Thunder", "Hopping", "Proud", "Steady" },
            { "Step", "Drum", "Bridge", "Wheel", "Stride" }, "bright epic");

    // ---------------- chords
    hits (parts, Role::Chords, 4, false,
          { { "Skip", { { 0, 0.5 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 0.5 }, { 3, 0.5 } } },
            { "Bounce", { { 0, 1 }, { 1, 0.5 }, { 2, 1 }, { 3, 0.5 } } },
            { "Strum Pulse", { { 0, 0.75 }, { 0.75, 0.75 }, { 1.5, 0.5 }, { 2, 0.75 }, { 2.75, 0.75 }, { 3.5, 0.5 } } },
            { "Gallop", { { 0, 0.5 }, { 0.5, 0.25 }, { 0.75, 0.25 }, { 1, 1 }, { 2, 0.5 }, { 2.5, 0.25 }, { 2.75, 0.25 }, { 3, 1 } } },
            { "Anthem Hits", { { 0, 1.5 }, { 1.5, 1 }, { 2.5, 1.5 } } },
            { "Sparkle", { { 0.5, 0.5 }, { 1.5, 0.5 }, { 2.5, 0.5 }, { 3.5, 0.5 } } } },
          { { "Bright", { 1, 2, 4 } }, { "Wide", { 0, 2, 5 } }, { "Shimmer", { 2, 4, 5, 6 } }, { "Open Ninth", { 0, 2, 3, 5 } } }, false, "bright epic");

    // ---------------- pads
    hits (parts, Role::Pads, 3, true,
          { { "Cloud Swell", { { 0, 1 } } }, { "Breathing Tide", { { 0, 0.6 }, { 0.6, 0.4 } } }, { "Morning Haze", { { 0.125, 0.875 } } },
            { "Halo Pulse", { { 0, 0.25 }, { 0.25, 0.25 }, { 0.5, 0.25 }, { 0.75, 0.25 } } } },
          { { "Dream", { 0, 1, 2, 3 } }, { "Lullaby", { 1, 2, 3, 4 } }, { "Glow", { 0, 2, 3, 5 } }, { "Silk", { 2, 3, 4, 5 } }, { "Mirage", { -2, 0, 3 } }, { "Opal", { 0, 3, 4, 6 } } },
          true, "dreamy bright");

    // ---------------- arpeggios
    const std::vector<std::pair<const char*, std::vector<int>>> seqs = {
        { "Twinkle", { 0, 4, 1, 4, 2, 4, 1, 4 } }, { "Bounce", { 0, 2, 4, 2 } }, { "Skyward", { 0, 1, 2, 3, 4, 5, 6, 7 } },
        { "Raindrop", { 8, 6, 5, 4, 2, 1 } }, { "Lantern", { 0, 3, 1, 3, 2, 3 } }, { "Fountain", { 0, 2, 5, 6, 5, 2 } },
    };
    const std::vector<std::pair<const char*, double>> rates = { { "8ths", 0.5 }, { "16ths", 0.25 }, { "Triplets", t3 } };
    for (auto& s : seqs)
        for (auto& r : rates)
        {
            PartPreset p;
            p.role = Role::Arp; p.kind = PresetKind::Arp; p.octave = 4;
            p.name = std::string (s.first) + " " + r.first + " Glide";
            p.seq = s.second; p.step = r.second; p.gate = 0.85;
            p.complexity = r.second <= 0.34 ? 2 : 1;
            p.tags = "bright dreamy";
            parts.push_back (p);
            arpAssist.push_back (p);
        }

    // ---------------- rhythms (+ percussion parts)
    const std::vector<std::pair<const char*, Cell>> rb = {
        { "Jig Step", { { 0, 2 * t3 }, { 2 * t3, t3 }, { 1, 2 * t3 }, { 1 + 2 * t3, t3 }, { 2, 2 * t3 }, { 2 + 2 * t3, t3 }, { 3, 2 * t3 }, { 3 + 2 * t3, t3 } } },
        { "Hornpipe", { { 0, 0.75 }, { 0.75, 0.25 }, { 1, 0.75 }, { 1.75, 0.25 }, { 2, 0.75 }, { 2.75, 0.25 }, { 3, 1 } } },
        { "Battle Drums", { { 0, 0.5 }, { 0.5, 0.25 }, { 0.75, 0.25 }, { 1, 0.5 }, { 1.5, 0.5 }, { 2, 0.5 }, { 2.5, 0.25 }, { 2.75, 0.25 }, { 3, 0.5 }, { 3.5, 0.5 } } },
        { "Heroic Pulse", { { 0, 1.5 }, { 1.5, 0.5 }, { 2, 1 }, { 3, 0.5 }, { 3.5, 0.5 } } },
        { "Village Clap", { { 1, 1 }, { 3, 1 } } },
        { "Cloud Steps", { { 0, 2.5 }, { 2.5, 1.5 } } },
        { "Mystic Tap", { { 0, 0.25 }, { 1.5, 0.25 }, { 2.25, 0.25 }, { 3, 0.5 } } },
        { "Memory Tick", { { 0, 1 }, { 1.5, 0.5 }, { 2, 1 }, { 3, 1 } } },
    };
    for (auto& b : rb)
        for (int var = 0; var < 4; ++var)
        {
            Cell c = b.second;
            std::string suffix;
            if (var == 1)
            {
                Cell s;
                for (auto& h : c) if (std::fmod (h.first, 1.0) < 1e-6) s.push_back (h);
                if (s.empty()) s.push_back ({ 0, 4 });
                for (size_t i = 0; i < s.size(); ++i) s[i].second = (i + 1 < s.size() ? s[i + 1].first : 4.0) - s[i].first;
                c = s; suffix = " Sparse";
            }
            else if (var == 2)
            {
                if (c.back().first < 3.75 - 1e-6) { c.back().second = std::min (c.back().second, 3.75 - c.back().first); c.push_back ({ 3.75, 0.25 }); }
                suffix = " Pickup";
            }
            else if (var == 3)
            {
                Cell d;
                for (auto& h : c) d.push_back ({ h.first * 0.5, h.second * 0.5 });
                for (auto& h : c) d.push_back ({ 2.0 + h.first * 0.5, h.second * 0.5 });
                c = d; suffix = " Doubled";
            }
            RhythmPreset r;
            r.name = std::string (b.first) + suffix;
            r.hits = c;
            for (auto& h : c) r.accents.push_back (std::fmod (h.first, 2.0) < 1e-6 ? 110 : std::fmod (h.first, 1.0) < 1e-6 ? 92 : 76);
            rhythms.push_back (r);
            PartPreset p;
            p.role = Role::Rhythm; p.kind = PresetKind::Motif; p.octave = 2; p.name = r.name;
            for (size_t i = 0; i < c.size(); ++i)
                p.notes.push_back ({ c[i].first, std::max (0.25, c[i].second * 0.8), (i % 4 == 3 && c.size() > 3) ? -3 : 0, r.accents[i] });
            p.complexity = complexityOf (c.size());
            p.tags = "bright epic";
            parts.push_back (p);
        }

    // ---------------- progressions (x3 variations each)
    const std::vector<ProgressionPreset> base = {
        { "Market Morning", "1 4 5 1", "cheerful tavern" }, { "Maypole Dance", "1 5 6 4", "cheerful" }, { "Harvest Song", "1 4 1 5", "cheerful nostalgic" },
        { "Sunny Path", "1 2 4 5", "cheerful" }, { "Village Green", "1 6 4 5", "cheerful nostalgic" }, { "Jolly Ferry", "1 5 4 5", "cheerful tavern" },
        { "Festival Lanterns", "1 3 4 5", "cheerful epic" }, { "Bakery Lane", "1 4 2 5", "cheerful" }, { "Little Shire", "4 5 1 1", "cheerful dreamy" },
        { "Spring Fair", "1 4 6 5", "cheerful" }, { "Kite Hill", "1 2 1 4", "cheerful dreamy" }, { "Merry Bells", "1 5 1 4", "cheerful" },
        { "Hidden Door", "1 b2M 1 7", "mysterious" }, { "Whispering Cave", "1 2M 1 2M", "mysterious dreamy" }, { "Riddle of Runes", "1 b6M 1 b2M", "mysterious" },
        { "Fog Lantern", "1 4m 3 b2M", "mysterious" }, { "Crystal Echo", "1s2 b2M 1s4 7", "mysterious" }, { "Sphinx Gate", "1 5M b6M 5M", "mysterious epic" },
        { "Moonwell", "1 3a 6 4", "mysterious dreamy" }, { "Secret Library", "1 7 b6M 5M", "mysterious" }, { "Mirror Maze", "1 2d 1 2d", "mysterious" },
        { "Veiled Oracle", "1 4 b2M 5M", "mysterious" }, { "Shadow Market", "1 6 2d 5M", "mysterious" }, { "Dripping Grotto", "1 1 b2M 1", "mysterious" },
        { "Old Photograph", "6 4 1 5", "nostalgic" }, { "Grandmother's Song", "1 3 4 4m", "nostalgic" }, { "Faded Map", "1 5 6 3 4 1 4 5", "nostalgic" },
        { "Childhood Fields", "4 1 5 6", "nostalgic cheerful" }, { "Hearthside", "1 6 2 5", "nostalgic" }, { "Rainy Window", "4 5 3 6", "nostalgic dreamy" },
        { "Letters Home", "1 4m 1 4m", "nostalgic" }, { "Autumn Road", "6 5 4 5", "nostalgic" }, { "Carousel Memory", "1 3 6 4", "nostalgic" },
        { "Lost Summer", "1 5 4 4m", "nostalgic" }, { "Music Box Waltz", "1 6 2 5", "nostalgic dreamy" }, { "Twilight Porch", "4 4m 1 1", "nostalgic" },
        { "Call to Arms", "1 6 3 7", "epic" }, { "Dragon's Ascent", "6 7 1 1", "epic" }, { "Siege of Dawn", "1 6 7 5", "epic" },
        { "Hero's Oath", "1 3 7 4", "epic" }, { "Banner of Kings", "6 7 1 5", "epic" }, { "March of Giants", "1 7 6 5M", "epic" },
        { "Final Stand", "1 6 4 5M", "epic" }, { "Sky Fortress", "1 b6M b7M 1", "epic" }, { "Last Battle", "6 4 1 5", "epic" },
        { "Legend Reborn", "1 5 6 4", "epic cheerful" }, { "Titan's Path", "1 4 6 5", "epic" }, { "Crown of Fire", "1 b7M b6M b7M", "epic" },
        { "Cloud Drift", "1 4", "dreamy" }, { "Starlit Lullaby", "1 3 4 4m", "dreamy nostalgic" }, { "Floating Lanterns", "1 2 4 1", "dreamy" },
        { "Silk Sky", "4 1", "dreamy" }, { "Pillow Moon", "1 6 4 1", "dreamy" }, { "Dandelion", "1s2 4 1s2 5s4", "dreamy" },
        { "Aurora Veil", "1 2M 1 2M", "dreamy" }, { "Sleepy Meadow", "1 3 6 4", "dreamy" }, { "Glass Ocean", "4 5 3 6", "dreamy" },
        { "Feather Fall", "1 5 6 4", "dreamy" }, { "Night Garden", "1 4 2 5", "dreamy" }, { "Dream Bridge", "1 6 2 4", "dreamy" },
    };
    for (auto& b : base)
    {
        progressions.push_back (b);
        auto prog = parseProgression (b.text);
        auto p2 = prog;
        if (p2.size() > 1) p2.back() = parseProgression ("5M")[0];
        progressions.push_back ({ b.name + " (Cadence)", progressionToText (p2), b.moods });
        auto p3 = prog;
        for (auto& c : p3) if (c.degree == 0 && c.accidental == 0 && c.q == ChordQ::Diatonic) c.q = ChordQ::Sus2;
        progressions.push_back ({ b.name + " (Suspended)", progressionToText (p3), b.moods + " dreamy" });
    }

    // ---------------- moods
    moods.push_back ({ "Cheerful Village", { "Major (Ionian)", "Mixolydian", "Pentatonic Major", "Lydian" }, 92, 126, { 404, 608, 304 },
                       { Role::Chords, Role::Melody, Role::Bass, Role::Arp, Role::Rhythm },
                       { "Village Lute", "Pan Flute", "Round Bass", "Glockenspiel", "Hand Drum" },
                       "Lutes, flutes and bouncing bass on a sunny market day.", "bright" });
    moods.push_back ({ "Mysterious Grotto", { "Phrygian Dominant", "Hungarian Minor", "Double Harmonic", "Dorian #4" }, 56, 84, { 404, 708, 304 },
                       { Role::Pads, Role::Arp, Role::Melody, Role::Bass, Role::Drone },
                       { "Grotto Mist", "Crystal Drip", "Riddle Harp", "Dungeon Sub", "Oracle Glass" },
                       "Dripping crystals, riddles and hidden doors.", "mysterious" });
    moods.push_back ({ "Nostalgic Hearth", { "Major (Ionian)", "Dorian", "Mixolydian", "Pentatonic Major" }, 66, 92, { 404, 304, 608 },
                       { Role::Chords, Role::Melody, Role::Pads, Role::Bass, Role::Counter },
                       { "Tape Keys", "Faded Flute", "Memory Pad", "Round Bass", "Warm EP" },
                       "Warm tape keys and half-remembered tunes by the fire.", "dreamy bright" });
    moods.push_back ({ "Epic Quest", { "Natural Minor", "Dorian", "Harmonic Minor", "Major (Ionian)" }, 80, 120, { 404, 304 },
                       { Role::Pads, Role::Melody, Role::Bass, Role::Rhythm, Role::Chords },
                       { "Epic Strings", "Heroic Horn", "Catacomb Bass", "Thunder Timpani", "Brass Section" },
                       "Heroic horns, thundering timpani and soaring strings.", "epic" });
    moods.push_back ({ "Dreamy Clouds", { "Lydian", "Major (Ionian)", "Pentatonic Major", "Mixolydian" }, 50, 76, { 404, 304, 608 },
                       { Role::Pads, Role::Arp, Role::Melody, Role::Drone, Role::Counter },
                       { "Dream Pad", "Kalimba", "Cloud Bells", "Silk Pad", "Choir Oh" },
                       "Floating pads, kalimbas and bells above the clouds.", "dreamy" });
}
} // namespace dr
