#include "Serialization.h"
#include "Generator.h"
#include "Mixer.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>

using nlohmann::json;

namespace dr
{
static json patchJ (const SynthPatch& p)
{
    return json {
        { "name", p.name }, { "category", p.category },
        { "wave1", p.wave1 }, { "wave2", p.wave2 }, { "mix2", p.mix2 }, { "semi2", p.semi2 }, { "cents2", p.cents2 },
        { "pulseWidth", p.pulseWidth }, { "pwm", p.pwm }, { "unison", p.unison }, { "spread", p.spread }, { "noise", p.noise },
        { "fmIndex", p.fmIndex }, { "fmRatio", p.fmRatio }, { "vowel", p.vowel },
        { "filterType", p.filterType }, { "cutoff", p.cutoff }, { "resonance", p.resonance }, { "drive", p.drive },
        { "filterEnv", p.filterEnv }, { "keytrack", p.keytrack },
        { "fA", p.fA }, { "fD", p.fD }, { "fS", p.fS }, { "fR", p.fR },
        { "aA", p.aA }, { "aD", p.aD }, { "aS", p.aS }, { "aR", p.aR },
        { "lfoRate", p.lfoRate }, { "lfoPitch", p.lfoPitch }, { "lfoCutoff", p.lfoCutoff }, { "lfoAmp", p.lfoAmp },
        { "pitchEnv", p.pitchEnv }, { "pitchDecay", p.pitchDecay }, { "glide", p.glide },
        { "wow", p.wow }, { "crushBits", p.crushBits }, { "crushRate", p.crushRate }, { "hiss", p.hiss },
        { "chorus", p.chorus }, { "delayMix", p.delayMix }, { "delayBeats", p.delayBeats }, { "delayFeedback", p.delayFeedback },
        { "reverbMix", p.reverbMix }, { "reverbSize", p.reverbSize }, { "reverbDamp", p.reverbDamp },
        { "width", p.width }, { "gain", p.gain },
    };
}

template <typename T> static void rd (const json& j, const char* k, T& v)
{
    if (j.contains (k) && ! j[k].is_null()) v = j[k].get<T>();
}

static SynthPatch patchFromJ (const json& j)
{
    SynthPatch p;
    rd (j, "name", p.name); rd (j, "category", p.category);
    rd (j, "wave1", p.wave1); rd (j, "wave2", p.wave2); rd (j, "mix2", p.mix2); rd (j, "semi2", p.semi2); rd (j, "cents2", p.cents2);
    rd (j, "pulseWidth", p.pulseWidth); rd (j, "pwm", p.pwm); rd (j, "unison", p.unison); rd (j, "spread", p.spread); rd (j, "noise", p.noise);
    rd (j, "fmIndex", p.fmIndex); rd (j, "fmRatio", p.fmRatio); rd (j, "vowel", p.vowel);
    rd (j, "filterType", p.filterType); rd (j, "cutoff", p.cutoff); rd (j, "resonance", p.resonance); rd (j, "drive", p.drive);
    rd (j, "filterEnv", p.filterEnv); rd (j, "keytrack", p.keytrack);
    rd (j, "fA", p.fA); rd (j, "fD", p.fD); rd (j, "fS", p.fS); rd (j, "fR", p.fR);
    rd (j, "aA", p.aA); rd (j, "aD", p.aD); rd (j, "aS", p.aS); rd (j, "aR", p.aR);
    rd (j, "lfoRate", p.lfoRate); rd (j, "lfoPitch", p.lfoPitch); rd (j, "lfoCutoff", p.lfoCutoff); rd (j, "lfoAmp", p.lfoAmp);
    rd (j, "pitchEnv", p.pitchEnv); rd (j, "pitchDecay", p.pitchDecay); rd (j, "glide", p.glide);
    rd (j, "wow", p.wow); rd (j, "crushBits", p.crushBits); rd (j, "crushRate", p.crushRate); rd (j, "hiss", p.hiss);
    rd (j, "chorus", p.chorus); rd (j, "delayMix", p.delayMix); rd (j, "delayBeats", p.delayBeats); rd (j, "delayFeedback", p.delayFeedback);
    rd (j, "reverbMix", p.reverbMix); rd (j, "reverbSize", p.reverbSize); rd (j, "reverbDamp", p.reverbDamp);
    rd (j, "width", p.width); rd (j, "gain", p.gain);
    return p;
}

static json mixJ (const ChannelSettings& c)
{
    const auto& e = c.eq; const auto& k = c.comp; const auto& f = c.fx;
    return json {
        { "trimDb", c.trimDb },
        { "eq", { { "on", e.on }, { "hpf", e.hpf }, { "hpfSlope", e.hpfSlope }, { "mudFreq", e.mudFreq }, { "mudGain", e.mudGain }, { "mudQ", e.mudQ },
                  { "harshFreq", e.harshFreq }, { "harshGain", e.harshGain }, { "harshQ", e.harshQ }, { "carveFreq", e.carveFreq }, { "carveGain", e.carveGain },
                  { "carveQ", e.carveQ }, { "lpf", e.lpf }, { "preset", e.preset } } },
        { "comp", { { "on", k.on }, { "threshold", k.threshold }, { "ratio", k.ratio }, { "attackMs", k.attackMs }, { "releaseMs", k.releaseMs }, { "makeup", k.makeup } } },
        { "fx", { { "reverb", f.reverb }, { "delay", f.delay }, { "echo", f.echo }, { "unison", f.unison }, { "chorus", f.chorus } } },
    };
}

static ChannelSettings mixFromJ (const json& j, Role r)
{
    ChannelSettings c;
    c.eq = eqPresetForRole (r);
    c.comp = compPresetForRole (r);
    if (! j.is_object()) return c;
    rd (j, "trimDb", c.trimDb);
    if (j.contains ("eq"))
    {
        const auto& e = j["eq"]; auto& o = c.eq;
        rd (e, "on", o.on); rd (e, "hpf", o.hpf); rd (e, "hpfSlope", o.hpfSlope); rd (e, "mudFreq", o.mudFreq); rd (e, "mudGain", o.mudGain); rd (e, "mudQ", o.mudQ);
        rd (e, "harshFreq", o.harshFreq); rd (e, "harshGain", o.harshGain); rd (e, "harshQ", o.harshQ); rd (e, "carveFreq", o.carveFreq);
        rd (e, "carveGain", o.carveGain); rd (e, "carveQ", o.carveQ); rd (e, "lpf", o.lpf); rd (e, "preset", o.preset);
    }
    if (j.contains ("comp"))
    {
        const auto& k = j["comp"]; auto& o = c.comp;
        rd (k, "on", o.on); rd (k, "threshold", o.threshold); rd (k, "ratio", o.ratio); rd (k, "attackMs", o.attackMs); rd (k, "releaseMs", o.releaseMs); rd (k, "makeup", o.makeup);
    }
    if (j.contains ("fx"))
    {
        const auto& f = j["fx"]; auto& o = c.fx;
        rd (f, "reverb", o.reverb); rd (f, "delay", o.delay); rd (f, "echo", o.echo); rd (f, "unison", o.unison); rd (f, "chorus", o.chorus);
    }
    return c;
}

static json loopJ (const Loop& l)
{
    json tracks = json::array();
    for (auto& t : l.tracks)
    {
        json notes = json::array();
        for (auto& n : t.notes) notes.push_back ({ n.pitch, n.start, n.length, n.velocity });
        tracks.push_back ({
            { "name", t.name }, { "role", roleName (t.role) }, { "notes", notes },
            { "mute", t.mute }, { "solo", t.solo }, { "locked", t.locked }, { "selected", t.selected },
            { "volume", t.volume }, { "pan", t.pan }, { "range", t.range }, { "density", t.density }, { "strum", t.strum },
            { "preset", t.preset }, { "rhythm", t.rhythm }, { "seed", t.seed }, { "patch", patchJ (t.patch) },
            { "pluginDesc", t.pluginDesc }, { "pluginState", t.pluginState }, { "colour", t.colour }, { "mix", mixJ (t.mix) },
        });
    }
    return json {
        { "format", "DungeonRogueLoop" }, { "version", 1 },
        { "name", l.name }, { "key", l.key }, { "scale", scales()[(size_t) l.scale].name },
        { "bpm", l.bpm }, { "tsNum", l.tsNum }, { "tsDen", l.tsDen },
        { "progression", progressionToText (l.progression) }, { "progressionName", l.progressionName },
        { "bars", l.bars }, { "speed", l.speed }, { "mood", l.mood }, { "complexity", l.complexity },
        { "seed", l.seed }, { "seedLocked", l.seedLocked }, { "autoLength", l.autoLength }, { "targetSeconds", l.targetSeconds },
        { "strumOn", l.strumOn }, { "strumDir", l.strumDir }, { "strumEnds", l.strumEnds }, { "loopType", loopTypeName (l.loopType) },
        { "master", { { "trimDb", l.master.trimDb }, { "dynEq", l.master.dynEq }, { "lowMaxDb", l.master.lowMaxDb }, { "harshMaxDb", l.master.harshMaxDb },
                      { "limiterGainDb", l.master.limiterGainDb }, { "ceilingDb", l.master.ceilingDb } } },
        { "tracks", tracks },
    };
}

static bool loopFromJ (const json& j, Loop& l)
{
    if (! j.is_object()) return false;
    l = Loop();
    rd (j, "name", l.name); rd (j, "key", l.key);
    std::string sc; rd (j, "scale", sc);
    if (int i = scaleIndex (sc); i >= 0) l.scale = i;
    rd (j, "bpm", l.bpm); rd (j, "tsNum", l.tsNum); rd (j, "tsDen", l.tsDen);
    std::string prog; rd (j, "progression", prog);
    l.progression = parseProgression (prog);
    rd (j, "progressionName", l.progressionName);
    rd (j, "bars", l.bars); rd (j, "speed", l.speed); rd (j, "mood", l.mood); rd (j, "complexity", l.complexity);
    rd (j, "seed", l.seed); rd (j, "seedLocked", l.seedLocked); rd (j, "autoLength", l.autoLength); rd (j, "targetSeconds", l.targetSeconds);
    rd (j, "strumOn", l.strumOn); rd (j, "strumDir", l.strumDir); rd (j, "strumEnds", l.strumEnds);
    { std::string lt; rd (j, "loopType", lt); if (! lt.empty()) l.loopType = loopTypeFromName (lt); }
    if (j.contains ("master"))
    {
        const auto& m = j["master"];
        rd (m, "trimDb", l.master.trimDb); rd (m, "dynEq", l.master.dynEq); rd (m, "lowMaxDb", l.master.lowMaxDb); rd (m, "harshMaxDb", l.master.harshMaxDb);
        rd (m, "limiterGainDb", l.master.limiterGainDb); rd (m, "ceilingDb", l.master.ceilingDb);
    }
    if (j.contains ("tracks"))
        for (auto& tj : j["tracks"])
        {
            Track t;
            rd (tj, "name", t.name);
            std::string role; rd (tj, "role", role); t.role = roleFromName (role);
            if (tj.contains ("notes"))
                for (auto& nj : tj["notes"])
                    if (nj.is_array() && nj.size() >= 4)
                        t.notes.push_back ({ nj[0].get<int>(), nj[1].get<double>(), nj[2].get<double>(), nj[3].get<int>(), false });
            rd (tj, "mute", t.mute); rd (tj, "solo", t.solo); rd (tj, "locked", t.locked); rd (tj, "selected", t.selected);
            rd (tj, "volume", t.volume); rd (tj, "pan", t.pan); rd (tj, "range", t.range); rd (tj, "density", t.density); rd (tj, "strum", t.strum);
            rd (tj, "preset", t.preset); rd (tj, "rhythm", t.rhythm); rd (tj, "seed", t.seed);
            if (tj.contains ("patch")) t.patch = patchFromJ (tj["patch"]);
            rd (tj, "pluginDesc", t.pluginDesc); rd (tj, "pluginState", t.pluginState); rd (tj, "colour", t.colour);
            t.mix = mixFromJ (tj.contains ("mix") ? tj["mix"] : json(), t.role);
            l.tracks.push_back (t);
        }
    if (l.progression.empty()) l.progression = parseProgression ("1");
    l.bars = std::max (1, l.bars);
    return true;
}

std::string loopToJson (const Loop& loop, bool pretty) { return loopJ (loop).dump (pretty ? 1 : -1); }

bool loopFromJson (const std::string& s, Loop& out)
{
    try { return loopFromJ (json::parse (s), out); }
    catch (...) { return false; }
}

std::string patchToJson (const SynthPatch& p)
{
    json j = patchJ (p);
    j["format"] = "DungeonRoguePatch";
    return j.dump (1);
}

bool patchFromJson (const std::string& s, SynthPatch& out)
{
    try { out = patchFromJ (json::parse (s)); return true; }
    catch (...) { return false; }
}

std::string patternToJson (const Pattern& p)
{
    json blocks = json::array();
    for (auto& b : p.blocks)
    {
        json lj = json::object();
        try { lj = json::parse (b.loopJson); } catch (...) {}
        blocks.push_back ({ { "loopName", b.loopName }, { "repeats", b.repeats }, { "loop", lj } });
    }
    return json { { "format", "DungeonRoguePattern" }, { "version", 1 }, { "name", p.name }, { "blocks", blocks } }.dump (1);
}

bool patternFromJson (const std::string& s, Pattern& out)
{
    try
    {
        auto j = json::parse (s);
        out = Pattern();
        rd (j, "name", out.name);
        if (j.contains ("blocks"))
            for (auto& bj : j["blocks"])
            {
                PatternBlock b;
                rd (bj, "loopName", b.loopName); rd (bj, "repeats", b.repeats);
                if (bj.contains ("loop")) b.loopJson = bj["loop"].dump();
                out.blocks.push_back (b);
            }
        return true;
    }
    catch (...) { return false; }
}

bool writeTextFile (const std::string& path, const std::string& text)
{
    std::ofstream f (path, std::ios::binary);
    if (! f) return false;
    f << text;
    return (bool) f;
}

bool readTextFile (const std::string& path, std::string& text)
{
    std::ifstream f (path, std::ios::binary);
    if (! f) return false;
    std::stringstream ss; ss << f.rdbuf();
    text = ss.str();
    return true;
}

//==============================================================================
void History::push (const Loop& before)
{
    undoStack.push_back (loopToJson (before, false));
    if (undoStack.size() > maxDepth) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

bool History::undo (Loop& current)
{
    if (undoStack.empty()) return false;
    redoStack.push_back (loopToJson (current, false));
    Loop l;
    loopFromJson (undoStack.back(), l);
    undoStack.pop_back();
    current = l;
    return true;
}

bool History::redo (Loop& current)
{
    if (redoStack.empty()) return false;
    undoStack.push_back (loopToJson (current, false));
    Loop l;
    loopFromJson (redoStack.back(), l);
    redoStack.pop_back();
    current = l;
    return true;
}

//==============================================================================
namespace pattern
{
Loop conform (const Loop& src, int key, int scale)
{
    Loop l = src;
    if (l.key != key || l.scale != scale) gen::changeKeyScale (l, key, scale);
    return l;
}

static PatternBlock blockFor (const Loop& l, int repeats)
{
    PatternBlock b;
    b.loopName = l.name;
    b.loopJson = loopToJson (l, false);
    b.repeats = repeats;
    return b;
}

Pattern build (const std::vector<Loop>& library, int key, int scale, uint32_t seed, int blocks)
{
    Pattern p;
    if (library.empty()) return p;
    Rng rng (seed);
    // prefer loops that already share the scale; fall back to everything (conformed)
    std::vector<const Loop*> pool;
    for (auto& l : library) if (l.scale == scale) pool.push_back (&l);
    if (pool.size() < 2) { pool.clear(); for (auto& l : library) pool.push_back (&l); }

    const Loop* a = rng.pick (pool);
    const Loop* b = rng.pick (pool);
    // simple song shapes: intro A A' B A outro
    std::vector<int> shape;
    if (blocks <= 3) shape = { 0, 1, 0 };
    else if (blocks == 4) shape = { 0, 0, 1, 0 };
    else shape = { 0, 0, 1, 1, 0, 2 };
    for (int i = 0; i < blocks; ++i)
    {
        const int s = shape[(size_t) (i % (int) shape.size())];
        const Loop* src = s == 0 ? a : s == 1 ? b : rng.pick (pool);
        Loop l = conform (*src, key, scale);
        if (i > 0 && s == 0 && rng.chance (0.5)) l = gen::variation (l, rng.next());
        // song sections: Intro -> Verse -> Chorus -> Bridge -> Chorus -> Ending
        static const LoopType six[] = { LoopType::Intro, LoopType::Verse, LoopType::Chorus, LoopType::Bridge, LoopType::Chorus, LoopType::Ending };
        static const LoopType four[] = { LoopType::Intro, LoopType::Verse, LoopType::Chorus, LoopType::Ending };
        static const LoopType three[] = { LoopType::Intro, LoopType::Chorus, LoopType::Ending };
        LoopType type = LoopType::Full;
        if (blocks <= 3) type = three[std::min (i, 2)];
        else if (blocks == 4) type = four[i];
        else type = i == blocks - 1 ? LoopType::Ending : six[std::min (i, 4)];
        if (l.loopType == LoopType::Full && type != LoopType::Full) gen::applyLoopType (l, type, rng.next());
        l.name += std::string (" - ") + loopTypeName (type);
        p.blocks.push_back (blockFor (l, 1));
    }
    p.name = "Rogue Pattern " + std::to_string (seed % 1000);
    return p;
}

void randomizeLoops (Pattern& p, const std::vector<Loop>& library, int key, int scale, uint32_t seed)
{
    if (library.empty()) return;
    Rng rng (seed);
    if (p.blocks.empty()) { p = build (library, key, scale, seed); return; }
    for (auto& b : p.blocks)
    {
        const Loop& src = rng.pick (library);
        Loop l = conform (src, key, scale);
        b.loopName = l.name;
        b.loopJson = loopToJson (l, false);
    }
}

double lengthSeconds (const Pattern& p)
{
    double s = 0;
    for (auto& b : p.blocks)
    {
        Loop l;
        if (loopFromJson (b.loopJson, l)) s += l.seconds() * std::max (1, b.repeats);
    }
    return s;
}
} // namespace pattern
} // namespace dr
