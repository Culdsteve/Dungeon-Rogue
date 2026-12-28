// Epic Royal Battle render tool: "--selftest" checks the composer and the engine, "demos [folder]" renders example
// songs as MP3 + MIDI, "--levels" prints each part's loudness in a full song.
#include "../Source/Song.h"
#include "../Source/Engine.h"
#include "../Source/Mp3Writer.h"

using namespace erb;

static std::array<PartMix, numParts> defaultMix()
{
    std::array<PartMix, numParts> m {}; for (int k = 0; k < numParts; ++k) m[(size_t) k].sound = defaultSound (k); return m;
}
static double rmsDb (const juce::AudioBuffer<float>& b, int n)
{
    double s = 0; for (int c = 0; c < 2; ++c) { auto* d = b.getReadPointer (c); for (int i = 0; i < n; ++i) s += d[i] * d[i]; }
    return 10 * std::log10 (s / (2.0 * juce::jmax (1, n)) + 1e-12);
}
static double peakDb (const juce::AudioBuffer<float>& b) { return juce::Decibels::gainToDecibels (juce::jmax (b.getMagnitude (0, 0, b.getNumSamples()), b.getMagnitude (1, 0, b.getNumSamples()))); }

static int selftest()
{
    int fails = 0, songs = 0; double minS = 1e9, maxS = 0;
    for (int style = 0; style < 4; ++style)
        for (int sig : meterOrder())
            for (int feel = 1; feel <= 5; ++feel)
            {
                Settings s; s.style = style; s.sig = sig; s.feel = feel; s.seed = (uint32_t) (style * 1000 + sig * 10 + feel); s.cseed = (uint32_t) (sig + feel + style * 7);
                s.bpm = (sig == 6 || sig == 9 || sig == 12) ? 140 : (style == 1 ? 138 : style == 2 ? 84 : 112); s.jour = (sig + feel) % 8;
                const Song song = generate (s); ++songs;
                const double secs = song.seconds (s.bpm); minS = juce::jmin (minS, secs); maxS = juce::jmax (maxS, secs);
                for (auto& n : song.notes)
                    if (! (n.t >= 0 && n.d > 0 && n.p > 0 && n.p < 128 && n.v > 0 && n.k >= 0 && n.k < numParts && n.t < song.total + 1e-6)) { ++fails; break; }
                if (song.notes.size() < 200) ++fails;
            }
    std::cout << "composer: " << songs << " songs, " << juce::String (minS, 0) << "-" << juce::String (maxS, 0) << " s, failures " << fails << std::endl;
    // the engine: a short song through every sound
    Settings s; s.len = 4; s.bpm = 120;
    auto song = std::make_shared<Song> (generate (s));
    for (int i = 0; i < (int) sounds().size(); ++i)
    {
        auto m = defaultMix(); m[(size_t) sounds()[(size_t) i].part].sound = i;
        auto buf = Engine::renderOffline (song, s, m, 44100, true, 1.0);
        bool bad = false; for (int c = 0; c < 2; ++c) { auto* d = buf.getReadPointer (c); for (int k = 0; k < buf.getNumSamples(); ++k) if (! std::isfinite (d[k])) { bad = true; break; } }
        const double pk = peakDb (buf);
        if (bad || pk > 0.1 || pk < -40) { std::cout << "  sound " << sounds()[(size_t) i].name << " FAILED (peak " << pk << (bad ? ", NaN" : "") << ")" << std::endl; ++fails; }
    }
    std::cout << "engine: " << sounds().size() << " sounds rendered, failures " << fails << std::endl;
    std::cout << (fails ? "SELFTEST FAILED" : "SELFTEST OK") << std::endl;
    return fails ? 1 : 0;
}

static void levels()
{
    Settings s; s.style = 0; s.sig = 4; s.feel = 0; s.seed = 4242; s.cseed = 99; s.bpm = 112;
    auto song = std::make_shared<Song> (generate (s));
    for (int solo = -1; solo < numParts; ++solo)
    {
        auto m = defaultMix(); for (int k = 0; k < numParts; ++k) m[(size_t) k].on = solo < 0 || solo == k;
        double ns = 0; const auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto buf = Engine::renderOffline (song, s, m, 44100, true, 3.0, &ns);
        std::cout << (solo < 0 ? juce::String ("ALL") : juce::String (partNames[solo])) << " rms " << juce::String (rmsDb (buf, (int) ns), 1) << " peak " << juce::String (peakDb (buf), 1)
                  << " (" << juce::String (ns / 44100, 0) << " s song, rendered in " << juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 1000, 1) << " s)" << std::endl;
    }
}

static void demos (juce::File dir)
{
    dir.createDirectory();
    struct D { int style, sig, feel, key, bpm; uint32_t seed; };
    const D list[] = { { 0, 4, 3, 9, 112, 11 }, { 1, 4, 5, 2, 140, 12 }, { 2, 3, 1, 3, 84, 13 }, { 3, 2, 2, 7, 108, 14 }, { 0, 6, 3, 10, 138, 15 }, { 1, 12, 5, 4, 150, 16 } };
    int i = 0;
    for (auto& d : list)
    {
        Settings s; s.style = d.style; s.sig = d.sig; s.feel = d.feel; s.key = d.key; s.bpm = d.bpm; s.seed = d.seed; s.cseed = d.seed * 7;
        auto song = std::make_shared<Song> (generate (s));
        auto m = defaultMix(); double ns = 0;
        auto buf = Engine::renderOffline (song, s, m, 44100, true, 3.0, &ns);
        buf.applyGain (0.7f / juce::jmax (0.01f, juce::jmax (buf.getMagnitude (0, 0, buf.getNumSamples()), buf.getMagnitude (1, 0, buf.getNumSamples()))));
        const juce::String base = juce::String (++i).paddedLeft ('0', 2) + "-" + song->name.replace (" ", "-").replace ("'", "");
        Mp3Writer::write (buf, 44100, dir.getChildFile (base + ".mp3"), 192);
        int progs[numParts]; juce::StringArray names; for (int k = 0; k < numParts; ++k) { progs[k] = sounds()[(size_t) m[(size_t) k].sound].gm; names.add (juce::String (partNames[k]) + " - " + sounds()[(size_t) m[(size_t) k].sound].name); }
        auto mf = toMidi (s, *song, progs, names);
        juce::FileOutputStream os (dir.getChildFile (base + ".mid")); os.setPosition (0); os.truncate(); mf.writeTo (os);
        std::cout << base << ": " << metaText (s, *song) << std::endl;
    }
}

int main (int argc, char** argv)
{
    const juce::String a = argc > 1 ? juce::String (argv[1]) : juce::String ("--selftest");
    if (a == "--selftest") return selftest();
    if (a == "--levels") { levels(); return 0; }
    if (a == "demos") { demos (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "demos")); return 0; }
    std::cout << "usage: ErbRender --selftest | --levels | demos [folder]" << std::endl;
    return 2;
}
