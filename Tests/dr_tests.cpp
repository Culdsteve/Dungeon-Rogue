// Dungeon Rogue unit tests (music theory, generation, transforms, serialization, MIDI I/O).
#include "../Source/Core/Generator.h"
#include "../Source/Core/MidiFile.h"
#include "../Source/Core/Renderer.h"
#include "../Source/Core/Serialization.h"
#include "../Source/Core/Mixer.h"
#include <cmath>
#include <cstdio>
#include <set>
#include <algorithm>

using namespace dr;

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static bool allInScale (const Loop& l, bool includeChordal)
{
    const auto ks = l.ks();
    for (auto& t : l.tracks)
    {
        if (! includeChordal && (t.role == Role::Chords || t.role == Role::Pads || t.role == Role::Drone || t.role == Role::Arp)) continue;
        for (auto& n : t.notes)
            if (! ks.contains (n.pitch) && ! ks.isChordTone (l.chordAt (n.start + 1e-6), n.pitch)) return false;
    }
    return true;
}

static void testTheory()
{
    KeyScale dMinor { 2, scaleIndex ("Natural Minor") };
    CHECK (dMinor.degreeToMidi (0) == 62);           // D4
    CHECK (dMinor.degreeToMidi (2) == 65);           // F4
    CHECK (dMinor.degreeToMidi (-1) == 60);          // C4
    CHECK (dMinor.degreeToMidi (7) == 74);           // D5
    CHECK (dMinor.snap (63) == 62 || dMinor.snap (63) == 64);
    CHECK (dMinor.contains (70));                    // Bb
    CHECK (! dMinor.contains (71));                  // B natural
    for (int m = 30; m < 100; ++m) CHECK (dMinor.contains (dMinor.snap (m)));
    for (int d = -20; d < 20; ++d) CHECK (dMinor.midiToDegree (dMinor.degreeToMidi (d)) == d);

    auto prog = parseProgression ("1 6 3 7 b2M 5M 1s2 4m7");
    CHECK (prog.size() == 8);
    CHECK (dMinor.chordName (prog[0]) == "Dm");
    CHECK (dMinor.chordName (prog[1]) == "Bb");
    CHECK (dMinor.chordName (prog[2]) == "F");
    CHECK (dMinor.chordName (prog[3]) == "C");
    CHECK (dMinor.chordName (prog[4]) == "Eb");
    CHECK (dMinor.chordName (prog[5]) == "A");
    CHECK (dMinor.chordName (prog[6]) == "Dsus2");
    CHECK (dMinor.roman (prog[0]) == "i");
    CHECK (dMinor.roman (prog[1]) == "VI");
    CHECK (dMinor.roman (prog[4]) == "bII");
    CHECK (parseProgression (progressionToText (prog)) == prog);

    KeyScale cPent { 0, scaleIndex ("Pentatonic Minor") };
    CHECK (cPent.size() == 5);
    CHECK (cPent.chordName (parseProgression ("1")[0]) == "Cm");
}

static void testLibrary()
{
    auto& lib = PresetLibrary::get();
    CHECK (lib.progressions.size() >= 150);
    CHECK (lib.partsFor (Role::Melody).size() >= 200);
    CHECK (lib.partsFor (Role::Counter).size() >= 150);
    CHECK (lib.partsFor (Role::Bass).size() >= 120);
    CHECK (lib.partsFor (Role::Pads).size() >= 100);
    CHECK (lib.partsFor (Role::Chords).size() >= 100);
    CHECK (lib.partsFor (Role::Arp).size() >= 120);
    CHECK (lib.rhythms.size() >= 100);
    CHECK (factoryPatches().size() >= 40);
    CHECK (lib.moods.size() == 13);
    std::set<std::string> names;
    for (auto& p : lib.parts) names.insert (p.name);
    CHECK (names.size() == lib.parts.size()); // unique names
    for (auto& m : lib.moods)
    {
        for (auto& s : m.scales) CHECK (scaleIndex (s) >= 0);
        for (auto& p : m.patches) CHECK (findFactoryPatch (p) != nullptr);
    }
}

static void testGeneration()
{
    for (auto& mood : PresetLibrary::get().moodNames())
        for (uint32_t seed = 1; seed < 12; ++seed)
        {
            Loop l = gen::newLoop (mood, seed, (seed % 3) / 2.0f);
            CHECK (! l.tracks.empty());
            CHECK (l.seconds() > 10 && l.seconds() < 90);   // varied progressions may run past 30 s
            CHECK (allInScale (l, false));
            for (auto& t : l.tracks) { CHECK (! t.notes.empty()); for (auto& n : t.notes) CHECK (n.start >= 0 && n.start < l.lengthBeats()); }
        }

    Loop l = gen::newLoop ("Crypt", 42, 0.5f);
    // key/scale change keeps everything in the new scale
    gen::changeKeyScale (l, 9, scaleIndex ("Dorian"));
    CHECK (l.key == 9);
    CHECK (allInScale (l, false));
    // progression change keeps note counts and timing
    std::vector<size_t> counts; for (auto& t : l.tracks) counts.push_back (t.notes.size());
    const int barsBefore = l.bars;
    auto newProg = parseProgression ("1 4 5 1");
    for (size_t i = 0; i < newProg.size(); ++i) newProg[i].beats = l.progressionBeats() / newProg.size();
    gen::changeProgression (l, newProg, "test");
    if (l.bars == barsBefore)
        for (size_t i = 0; i < l.tracks.size(); ++i) CHECK (l.tracks[i].notes.size() <= counts[i]);

    // reroll is similar: same count & timing (or close), same register
    for (auto& t : l.tracks)
    {
        if (t.role != Role::Melody && t.role != Role::Bass && t.role != Role::Counter) continue;
        auto before = t.notes;
        gen::reroll (l, t, 777);
        const double ratio = (double) t.notes.size() / (double) before.size();
        CHECK (ratio > 0.8 && ratio < 1.3);
        double mb = 0, ma = 0;
        for (auto& n : before) mb += n.pitch;
        for (auto& n : t.notes) ma += n.pitch;
        CHECK (std::abs (mb / before.size() - ma / t.notes.size()) < 4.0);
        const auto ks = l.ks();
        for (auto& n : t.notes) CHECK (ks.contains (n.pitch) || ks.isChordTone (l.chordAt (n.start), n.pitch));
    }

    // determinism
    Loop a = gen::newLoop ("Celestial", 7, 0.5f), b = gen::newLoop ("Celestial", 7, 0.5f);
    CHECK (loopToJson (a) == loopToJson (b));

    // big dice respects locked tracks
    Loop c = gen::newLoop ("Tavern", 3, 0.5f);
    c.tracks[0].locked = true;
    const auto lockedSeed = c.tracks[0].seed; const auto lockedPreset = c.tracks[0].preset;
    const auto otherSeed = c.tracks[1].seed;
    gen::bigDice (c, 99);
    CHECK (c.tracks[0].seed == lockedSeed && c.tracks[0].preset == lockedPreset); // not regenerated
    CHECK (c.tracks[1].seed != otherSeed);

    // time signature change re-flows notes
    Loop d = gen::newLoop ("Crypt", 5, 0.5f);
    gen::changeTimeSig (d, 3, 4);
    CHECK (d.barBeats() == 3.0);
    for (auto& t : d.tracks) for (auto& n : t.notes) CHECK (n.start < d.lengthBeats());
}

static void testTransforms()
{
    Loop l = gen::newLoop ("Wizard's Tower", 11, 0.6f);
    auto& t = l.tracks[0];
    const auto n0 = t.notes.size();
    t.density = 0.0; CHECK (effectiveNotes (l, t).size() < n0);
    t.density = 1.0; CHECK (effectiveNotes (l, t).size() > n0);
    t.density = 0.5; CHECK (effectiveNotes (l, t).size() == n0);
    t.range = 2.0;
    for (auto& n : effectiveNotes (l, t)) CHECK (l.ks().contains (n.pitch));
    t.range = 1.0;
    auto before = t.notes; gen::octave (t, 1);
    for (size_t i = 0; i < t.notes.size(); ++i) CHECK (t.notes[i].pitch == std::min (127, before[i].pitch + 12));
    gen::humanize (t, 5, 0.03, 10); gen::quantize (t, 0.25, 1.0);
    for (auto& n : t.notes) CHECK (std::abs (n.start / 0.25 - std::round (n.start / 0.25)) < 1e-6);
    gen::applyRhythm (l, t, *PresetLibrary::get().findRhythm ("March"));
    CHECK (! t.notes.empty());
    gen::setNoteLengths (l, t, 1.0);
    for (auto& n : t.notes) CHECK (n.length <= 1.0);

    Note n { 62, 0, 4, 100 };
    l.key = 2; l.scale = 1;
    CHECK (gen::chordify (l, n, gen::Triad).size() == 3);
    CHECK (gen::chordify (l, n, gen::Seventh).size() == 4);
    CHECK (gen::assist (l, "Arp: Ascend 8ths Legato", n).size() == 8);
    CHECK (gen::assist (l, gen::assistPresetNames().back(), n).size() >= 1);
}

static void testSerialization()
{
    Loop l = gen::newLoop ("Winter Keep", 21, 0.5f);
    l.tracks[0].mute = true;
    Loop r;
    CHECK (loopFromJson (loopToJson (l), r));
    CHECK (loopToJson (l) == loopToJson (r));

    History h;
    h.push (l);
    Loop m = l; m.bpm = 99;
    CHECK (h.undo (m)); CHECK (m.bpm == l.bpm);
    CHECK (h.redo (m)); CHECK (m.bpm == 99);

    SynthPatch p = *findFactoryPatch ("Crypt Choir"), q;
    CHECK (patchFromJson (patchToJson (p), q));
    CHECK (q.name == p.name && q.cutoff == p.cutoff);

    std::vector<Loop> libLoops = { gen::newLoop ("Crypt", 1, 0.5f), gen::newLoop ("Crypt", 2, 0.5f), gen::newLoop ("Ruins at Dusk", 3, 0.5f) };
    Pattern pat = pattern::build (libLoops, 2, 1, 5, 6);
    CHECK (pat.blocks.size() == 6);
    Pattern pr; CHECK (patternFromJson (patternToJson (pat), pr)); CHECK (pr.blocks.size() == 6);
    for (auto& b : pr.blocks) { Loop x; CHECK (loopFromJson (b.loopJson, x)); CHECK (x.key == 2 && x.scale == 1); }
}

static void testMidi()
{
    Loop l = gen::newLoop ("Throne Room", 8, 0.5f);
    auto data = writeMidi (l);
    ImportedMidi im;
    CHECK (readMidi (data, im));
    CHECK (std::abs (im.bpm - l.bpm) < 0.1);
    CHECK (im.tsNum == l.tsNum);
    size_t total = 0, imported = 0;
    for (auto& t : l.tracks) total += t.notes.size();
    for (auto& t : im.tracks) imported += t.second.size();
    CHECK (total == imported);
    l.speed = 2.0;
    ImportedMidi fast; readMidi (writeMidi (l), fast);
    CHECK (std::abs (fast.bpm - l.bpm * 2) < 0.1);
    int k = -1, s = -1;
    gen::detectKeyScale (l.tracks[0].notes, k, s);
    CHECK (k >= 0 && s >= 0);
}

static void testRender()
{
    Loop l = gen::newLoop ("Crypt", 4, 0.3f);
    l.bars = 2;
    for (auto& t : l.tracks) { std::vector<Note> keep; for (auto& n : t.notes) if (n.start < l.lengthBeats()) keep.push_back (n); t.notes = keep; }
    RenderOptions o; o.tailSeconds = 1.0;
    auto b = renderLoop (l, o);
    CHECK (b.size() > 44100);
    float peak = 0; for (float x : b.L) peak = std::max (peak, std::abs (x));
    CHECK (peak > 0.05f && peak <= 0.892f);   // master limiter ceiling is -1 dBFS
    CHECK (! encodeMp3 (b, 192).empty());
}

static void testV2()
{
    // new moods produce loops in bright scales with mood-appropriate content
    for (auto mood : { "Cheerful Village", "Mysterious Grotto", "Nostalgic Hearth", "Epic Quest", "Dreamy Clouds" })
    {
        auto l = gen::newLoop (mood, 3, 0.5f);
        CHECK (! l.tracks.empty());
        CHECK (allInScale (l, false));
        CHECK (! l.name.empty() && l.name.find ("Loop") == std::string::npos);
    }
    // chord progressions get varied lengths and durations
    std::set<int> counts; std::set<double> firstDur; std::set<int> bars;
    for (uint32_t s = 1; s < 60; ++s)
    {
        auto l = gen::newLoop ("Crypt", s, 0.6f);
        CHECK (l.hasChordDurations());
        counts.insert ((int) l.progression.size());
        firstDur.insert (l.progression[0].beats);
        bars.insert (l.bars);
        double total = 0; for (auto& sp : l.chordSpans()) total += sp.length;
        CHECK (std::abs (total - l.lengthBeats()) < 1e-6);
        CHECK (std::fmod (l.progressionBeats(), l.barBeats()) < 1e-6);
    }
    CHECK (counts.size() >= 3);
    CHECK (firstDur.size() >= 3);
    CHECK (bars.size() >= 2);
    // durations survive serialization
    auto pr = parseProgression ("1:8 4:4 5M:4");
    CHECK (pr[0].beats == 8 && pr[2].beats == 4);
    CHECK (parseProgression (progressionToText (pr)) == pr);

    // loop types
    auto base = gen::newLoop ("Epic Quest", 9, 0.7f);
    auto countNotes = [] (const Loop& l) { size_t n = 0; for (auto& t : l.tracks) n += t.notes.size(); return n; };
    auto intro = base; gen::applyLoopType (intro, LoopType::Intro, 1);
    auto breakdown = base; gen::applyLoopType (breakdown, LoopType::Breakdown, 1);
    auto ending = base; gen::applyLoopType (ending, LoopType::Ending, 1);
    CHECK (countNotes (intro) < countNotes (base));
    CHECK (countNotes (breakdown) < countNotes (base));
    for (auto& t : breakdown.tracks) if (t.role == Role::Melody || t.role == Role::Bass) CHECK (t.notes.empty());
    // the ending finishes on a long tonic chord and fades
    bool longFinal = false;
    for (auto& t : ending.tracks) for (auto& n : t.notes) if (n.start + n.length > ending.lengthBeats() - 0.2 && n.length >= ending.barBeats() - 0.1) longFinal = true;
    CHECK (longFinal);
    auto intro2 = intro; Loop r; CHECK (loopFromJson (loopToJson (intro2), r)); CHECK (r.loopType == LoopType::Intro);

    // chord button options
    CHECK (gen::NumChordTypes >= 18);
    Loop dm = gen::newLoop ("Crypt", 1, 0.5f); dm.key = 2; dm.scale = 1;
    for (int c = 0; c < gen::NumChordTypes; ++c)
    {
        int ps[6]; const int k = gen::chordPitches (dm.ks(), 62, c, ps);
        CHECK (k >= 2 && k <= 6);
    }
    auto tr = dm.tracks[0];
    gen::chordifyTrack (dm, tr, gen::Seventh);
    CHECK (tr.notes.size() >= dm.tracks[0].notes.size());

    // FX dice never exceeds 50 %
    for (uint32_t s = 0; s < 200; ++s)
    {
        Track t; gen::randomFx (t, s);
        for (float v : { t.mix.fx.reverb, t.mix.fx.delay, t.mix.fx.echo, t.mix.fx.unison, t.mix.fx.chorus }) CHECK (v >= 0.0f && v <= 0.5f);
    }
    // instrument dice picks role-appropriate patches
    for (uint32_t s = 0; s < 30; ++s) CHECK (gen::randomPatchForRole (Role::Bass, "Crypt", s).category == "Bass");

    // strum spreads up to a beat; ends options
    Loop sl = gen::newLoop ("Crypt", 2, 0.5f);
    Track ch = gen::makeTrack (Role::Chords, sl.mood);
    ch.notes = { { 60, 0, 4, 100 }, { 64, 0, 4, 100 }, { 67, 0, 4, 100 } };
    ch.strum = 1.0; sl.strumOn = true;
    auto together = effectiveNotes (sl, ch);
    CHECK (together.back().start > 0.6);
    CHECK (std::abs (together[0].start + together[0].length - (together[2].start + together[2].length)) < 1e-6);
    sl.strumEnds = 1;
    auto strummed = effectiveNotes (sl, ch);
    CHECK (strummed[2].start + strummed[2].length > strummed[0].start + strummed[0].length + 0.5);

    // mixer: high-pass removes rumble, limiter holds -1 dBFS
    ChannelStrip strip; strip.prepare (48000, 512);
    ChannelSettings cs; cs.trimDb = 0; cs.eq = eqPresetForRole (Role::Pads); cs.comp.on = false;
    strip.set (cs, 1.0f, 0.0f, 120);
    std::vector<float> L (48000), R (48000);
    for (size_t i = 0; i < L.size(); ++i) L[i] = R[i] = 0.5f * (float) std::sin (2 * 3.14159265 * 30.0 * i / 48000.0);
    for (size_t i = 0; i < L.size(); i += 512) strip.process (L.data() + i, R.data() + i, (int) std::min<size_t> (512, L.size() - i));
    float pk = 0; for (size_t i = 24000; i < L.size(); ++i) pk = std::max (pk, std::abs (L[i]));
    CHECK (pk < 0.02f);   // 30 Hz rumble removed on pads
    MasterBus mb; mb.prepare (48000, 512); MasterSettings ms; ms.trimDb = 12; mb.set (ms);
    for (size_t i = 0; i < L.size(); ++i) L[i] = R[i] = 0.9f * (float) std::sin (2 * 3.14159265 * 220.0 * i / 48000.0);
    for (size_t i = 0; i < L.size(); i += 512) mb.process (L.data() + i, R.data() + i, (int) std::min<size_t> (512, L.size() - i));
    pk = 0; for (float v : L) pk = std::max (pk, std::abs (v));
    CHECK (pk <= dbToGain (-1.0f) + 1e-4f);
    CHECK (mb.limiterReductionDb.load() > 1.0f);
    CHECK (eqResponseDb (eqPresetForRole (Role::Bass), 20.0) < -6.0);
    CHECK (eqResponseDb (eqPresetForRole (Role::Pads), 60.0) < -10.0);
    CHECK (eqResponseDb (eqPresetForRole (Role::Arp), 3500.0) < -2.0);

    // a full render keeps peaks under the -1 dBFS ceiling and well away from clipping
    auto loud = gen::newLoop ("Epic Quest", 4, 0.9f);
    RenderOptions o; o.tailSeconds = 1.0;
    auto buf = renderLoop (loud, o);
    float bp = 0; for (size_t i = 0; i < buf.size(); ++i) bp = std::max ({ bp, std::abs (buf.L[i]), std::abs (buf.R[i]) });
    std::printf ("epic render peak %.2f dBFS\n", gainToDb (bp));
    CHECK (bp <= dbToGain (-1.0f) + 1e-4f);
    CHECK (bp > dbToGain (-30.0f));
}

int main()
{
    testTheory();
    testLibrary();
    testGeneration();
    testTransforms();
    testSerialization();
    testMidi();
    testRender();
    testV2();
    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
