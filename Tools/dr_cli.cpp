// Dungeon Rogue command-line renderer: generates or renders loops/patterns to .drloop/.mid/.wav/.mp3.
// Used by CI to regenerate the audio examples, and handy for batch loop creation.
#include "../Source/Core/Generator.h"
#include "../Source/Core/MidiFile.h"
#include "../Source/Core/Renderer.h"
#include "../Source/Core/Serialization.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace dr;

static void usage()
{
    std::puts (
        "Dungeon Rogue CLI\n"
        "  dr_cli new     [--mood NAME] [--seed N] [--complexity 0..1] [--key D] [--scale NAME]\n"
        "                 [--bpm N] [--ts 4/4] [--progression NAME] [--type Intro|Verse|Chorus|...] [--tracks role:preset:patch,...] --out BASE\n"
        "  dr_cli render  FILE.drloop [--repeats N] --out BASE\n"
        "  dr_cli pattern FILE.drloop ... [--seed N] [--blocks N] [--key D] [--scale NAME] --out BASE\n"
        "  dr_cli info\n"
        "Outputs BASE.drloop/.drpat, BASE.mid, BASE.wav and BASE.mp3");
}

static int keyFromName (const std::string& k)
{
    for (int i = 0; i < 12; ++i) if (k == pcName (i)) return i;
    static const std::map<std::string, int> alt = { { "Db", 1 }, { "D#", 3 }, { "Gb", 6 }, { "G#", 8 }, { "A#", 10 } };
    auto it = alt.find (k);
    return it != alt.end() ? it->second : -1;
}

static void writeOutputs (const std::string& base, const StereoBuffer& audio, const std::vector<uint8_t>& midi)
{
    FILE* f = std::fopen ((base + ".mid").c_str(), "wb");
    if (f) { std::fwrite (midi.data(), 1, midi.size(), f); std::fclose (f); }
    writeWav (base + ".wav", audio, 16);
    if (! writeMp3 (base + ".mp3", audio, 192)) std::cerr << "MP3 encode failed\n";
    std::printf ("wrote %s.{mid,wav,mp3} (%.1f s)\n", base.c_str(), audio.size() / audio.sampleRate);
}

int main (int argc, char** argv)
{
    if (argc < 2) { usage(); return 1; }
    const std::string cmd = argv[1];
    std::map<std::string, std::string> opt;
    std::vector<std::string> files;
    for (int i = 2; i < argc; ++i)
    {
        std::string a = argv[i];
        if (a.rfind ("--", 0) == 0 && i + 1 < argc) opt[a.substr (2)] = argv[++i];
        else files.push_back (a);
    }
    auto get = [&] (const char* k, const std::string& def) { auto it = opt.find (k); return it == opt.end() ? def : it->second; };

    if (cmd == "info")
    {
        auto& lib = PresetLibrary::get();
        for (auto r : allRoles()) std::printf ("%-16s %zu presets\n", roleName (r), lib.partsFor (r).size());
        std::printf ("%-16s %zu\n%-16s %zu\n%-16s %zu\n%-16s %zu\n", "Progressions", lib.progressions.size(), "Rhythms", lib.rhythms.size(),
                     "Synth patches", factoryPatches().size(), "Moods", lib.moods.size());
        return 0;
    }

    const std::string out = get ("out", "");
    if (out.empty()) { usage(); return 1; }

    if (cmd == "new")
    {
        const uint32_t seed = (uint32_t) std::strtoul (get ("seed", "1").c_str(), nullptr, 10);
        Loop loop = gen::newLoop (get ("mood", "Crypt"), seed, std::stof (get ("complexity", "0.5")));
        if (opt.count ("scale")) { int s = scaleIndex (opt["scale"]); if (s >= 0) gen::changeKeyScale (loop, loop.key, s); }
        if (opt.count ("key")) { int k = keyFromName (opt["key"]); if (k >= 0) gen::changeKeyScale (loop, k, loop.scale); }
        if (opt.count ("ts")) { int n = 4, d = 4; std::sscanf (opt["ts"].c_str(), "%d/%d", &n, &d); gen::changeTimeSig (loop, n, d); }
        if (opt.count ("progression"))
            if (auto* p = PresetLibrary::get().findProgression (opt["progression"]))
            {
                auto prog = parseProgression (p->text);
                Rng prng (seed * 17 + 3);
                gen::assignChordDurations (prog, prng, loop.barBeats(), loop.complexity);
                gen::changeProgression (loop, prog, p->name);
            }
        if (opt.count ("bpm")) gen::changeBpm (loop, std::stod (opt["bpm"]));
        if (opt.count ("type")) gen::setLoopType (loop, loopTypeFromName (opt["type"]), seed);
        if (opt.count ("tracks"))
        {
            loop.tracks.clear();
            std::string spec = opt["tracks"];
            size_t pos = 0; Rng rng (seed * 31 + 7);
            while (pos <= spec.size())
            {
                size_t e = spec.find (',', pos);
                std::string item = spec.substr (pos, e == std::string::npos ? std::string::npos : e - pos);
                pos = e == std::string::npos ? spec.size() + 1 : e + 1;
                if (item.empty()) continue;
                auto c1 = item.find (':'), c2 = item.find (':', c1 == std::string::npos ? 0 : c1 + 1);
                std::string role = item.substr (0, c1);
                std::string preset = c1 == std::string::npos ? "" : item.substr (c1 + 1, c2 == std::string::npos ? std::string::npos : c2 - c1 - 1);
                std::string patch = c2 == std::string::npos ? "" : item.substr (c2 + 1);
                Track t = gen::makeTrack (roleFromName (role), loop.mood);
                if (! patch.empty()) if (auto* sp = findFactoryPatch (patch)) t.patch = *sp;
                gen::generateTrack (loop, t, preset.empty() ? gen::randomPresetName (t.role, rng, loop.complexity) : preset, rng.next());
                loop.tracks.push_back (t);
            }
        }
        if (opt.count ("name")) loop.name = opt["name"];
        writeTextFile (out + ".drloop", loopToJson (loop));
        RenderOptions ro; ro.repeats = std::stoi (get ("repeats", "1"));
        writeOutputs (out, renderLoop (loop, ro), writeMidi (loop, -1, ro.repeats));
        std::printf ("%s | %s %s | %.0f BPM %d/%d | %s (%s) | %d bars\n", loop.name.c_str(), pcName (loop.key), scales()[(size_t) loop.scale].name.c_str(),
                     loop.bpm, loop.tsNum, loop.tsDen, loop.progressionName.c_str(), progressionToText (loop.progression).c_str(), loop.bars);
        for (auto& t : loop.tracks) std::printf ("   %-15s %-34s %s (%zu notes)\n", roleName (t.role), t.preset.c_str(), t.patch.name.c_str(), t.notes.size());
        return 0;
    }
    if (cmd == "render")
    {
        if (files.empty()) { usage(); return 1; }
        std::string text; Loop loop;
        if (! readTextFile (files[0], text) || ! loopFromJson (text, loop)) { std::cerr << "cannot read loop\n"; return 2; }
        RenderOptions ro; ro.repeats = std::stoi (get ("repeats", "1"));
        writeOutputs (out, renderLoop (loop, ro), writeMidi (loop, -1, ro.repeats));
        return 0;
    }
    if (cmd == "pattern")
    {
        std::vector<Loop> lib;
        for (auto& f : files) { std::string text; Loop l; if (readTextFile (f, text) && loopFromJson (text, l)) lib.push_back (l); }
        if (lib.empty()) { std::cerr << "no loops\n"; return 2; }
        int key = lib[0].key, scale = lib[0].scale;
        if (opt.count ("key")) key = std::max (0, keyFromName (opt["key"]));
        if (opt.count ("scale")) scale = std::max (0, scaleIndex (opt["scale"]));
        Pattern p = pattern::build (lib, key, scale, (uint32_t) std::stoul (get ("seed", "1")), std::stoi (get ("blocks", "6")));
        writeTextFile (out + ".drpat", patternToJson (p));
        std::vector<std::pair<Loop, int>> blocks;
        for (auto& b : p.blocks) { Loop l; loopFromJson (b.loopJson, l); blocks.push_back ({ l, b.repeats }); }
        RenderOptions ro; ro.tailSeconds = 4.0;
        writeOutputs (out, renderSequence (blocks, ro), writePatternMidi (blocks));
        return 0;
    }
    usage();
    return 1;
}
