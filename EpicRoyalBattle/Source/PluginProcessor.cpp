#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Mp3Writer.h"

using namespace erb;

ErbProcessor::ErbProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    for (int k = 0; k < numParts; ++k) mix[(size_t) k].sound = defaultSound (k);
    rnd.setSeedRandomly();
    settings = rolled (settings, rnd);
    settings.len = 0; settings.feel = 0;
    engine.setMix (mix);
    engine.loadSounds();
    rebuild (true);
    pushHistory();
    startTimerHz (20);
}

ErbProcessor::~ErbProcessor()
{
    stopTimer();
    if (exportThread) exportThread->stopThread (20000);
}

bool ErbProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono();
}

void ErbProcessor::prepareToPlay (double sr, int block)
{
    sampleRate = sr;
    engine.prepare (sr, block);
    engine.setMix (mix); engine.setFx (delayOn);
    engine.setSong (std::atomic_load (&song), settings);
}

void ErbProcessor::rebuild (bool resetPosition)
{
    auto s = std::make_shared<const Song> (generate (settings));
    std::atomic_store (&song, s);
    curBpm.store (settings.bpm); curLen.store (settings.len);
    engine.setSong (s, settings);
    if (resetPosition) { beat.store (0); seekTo.store (0); }
    else if (beat.load() >= s->total) seekTo.store (0);
    sendChangeMessage();
}

void ErbProcessor::pushHistory()
{
    if (histPos + 1 < (int) history.size()) history.resize ((size_t) histPos + 1);
    history.push_back (settings);
    if (history.size() > 60) history.erase (history.begin());
    histPos = (int) history.size() - 1;
}

void ErbProcessor::applySettings (const Settings& s, bool keepHistory)
{
    settings = s;
    rebuild (false);
    if (! keepHistory && histPos >= 0) history[(size_t) histPos] = settings;
}

void ErbProcessor::newSong()
{
    Settings s = rolled (settings, rnd);
    s.len = settings.len; s.drums = settings.drums;
    settings = s;
    rebuild (true);
    pushHistory();
    panic.store (true);
}

void ErbProcessor::previous()
{
    if (histPos <= 0) { seekBeat (0); return; }
    settings = history[(size_t) --histPos]; rebuild (true); panic.store (true);
}

void ErbProcessor::next()
{
    if (histPos + 1 < (int) history.size()) { settings = history[(size_t) ++histPos]; rebuild (true); panic.store (true); }
    else newSong();
}

juce::String ErbProcessor::getMeta() const { auto s = getSong(); return s ? metaText (settings, *s) : juce::String(); }

void ErbProcessor::setMix (const std::array<PartMix, numParts>& m)
{
    mix = m;
    for (int k = 0; k < numParts; ++k) SampleBank::get().load (sounds()[(size_t) mix[(size_t) k].sound].gm);
    engine.setMix (mix);
    sendChangeMessage();
}

void ErbProcessor::shuffleSounds()
{
    auto m = mix;
    for (int k = 0; k < numParts; ++k)
    {
        std::vector<int> own; for (int i = 0; i < (int) sounds().size(); ++i) if (sounds()[(size_t) i].part == k) own.push_back (i);
        const float keep = k == 0 ? 0.45f : 0.3f;
        m[(size_t) k].sound = rnd.nextFloat() < keep ? defaultSound (k) : own[(size_t) rnd.nextInt ((int) own.size())];
    }
    setMix (m);
}

void ErbProcessor::play() { if (auto s = getSong(); s && beat.load() >= s->total) seekBeat (0); playing.store (true); }
void ErbProcessor::stop() { playing.store (false); panic.store (true); }
void ErbProcessor::seekBeat (double b) { seekTo.store (juce::jmax (0.0, b)); panic.store (true); }

void ErbProcessor::timerCallback()
{
    if (reachedEnd.exchange (false))
    {
        if (endless.load()) { newSong(); playing.store (true); }
        else { playing.store (false); seekBeat (0); sendChangeMessage(); }
    }
}

void ErbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    midi.clear();
    auto s = std::atomic_load (&song);
    if (s == nullptr) return;
    double bpm = curBpm.load();
    bool run = playing.load(), drive = false;
    double pos = beat.load();
    if (const double sk = seekTo.exchange (-1); sk >= 0) pos = sk;

    if (hostSync.load() && isPlugin())
        if (auto* ph = getPlayHead())
            if (auto hp = ph->getPosition())
            {
                const bool hostPlay = hp->getIsPlaying();
                if (hostPlay)
                {
                    if (auto b = hp->getBpm()) bpm = *b;
                    if (auto ppq = hp->getPpqPosition())
                    {
                        const double loopLen = s->total;
                        const double want = std::fmod (juce::jmax (0.0, *ppq), loopLen);
                        if (! lastHostPlaying || std::abs (want - pos) > 0.25) { if (lastHostPlaying) panic.store (true); pos = want; }
                    }
                    run = drive = true;
                }
                else if (lastHostPlaying && ! playing.load()) panic.store (true);
                lastHostPlaying = hostPlay;
            }
    hostDriving.store (drive);

    if (panic.exchange (false)) engine.allNotesOff (&midi, 0);

    juce::AudioBuffer<float> st (buffer.getArrayOfWritePointers(), juce::jmin (2, buffer.getNumChannels()), n);
    if (run)
    {
        const double bps = bpm / 60.0 / sampleRate, end = s->total, tailBeats = 2.5 * bpm / 60.0;
        const bool loops = curLen.load() >= 3 || drive;
        int done = 0;
        while (done < n)
        {
            if (pos < end - 1e-9)
            {
                const int now = juce::jlimit (1, n - done, (int) std::ceil ((end - pos) / bps));
                engine.process (st, done, now, pos, bpm, &midi); pos += now * bps; done += now;
            }
            else if (loops) pos = 0;                       // the engine notices the jump back and starts from the top
            else
            {   // past the end: let the last notes ring, then stop (or go on to the next song)
                engine.process (st, done, n - done, pos, bpm, &midi); pos += (n - done) * bps; done = n;
                if (pos >= end + tailBeats) reachedEnd.store (true);
            }
        }
    }
    else engine.process (st, 0, n, -1000.0, bpm, nullptr);   // released notes and the reverb die away
    beat.store (pos);
}

// ---------------------------------------------------------------- files
juce::String ErbProcessor::fileBase() const { auto s = getSong(); return s ? fileBaseName (settings, *s) : juce::String ("Epic Royal Battle"); }

juce::MidiFile ErbProcessor::makeMidi() const
{
    int progs[numParts]; juce::StringArray names;
    for (int k = 0; k < numParts; ++k) { const auto& d = sounds()[(size_t) mix[(size_t) k].sound]; progs[k] = d.gm; names.add (juce::String (partNames[k]) + " - " + d.name); }
    return toMidi (settings, *getSong(), progs, names);
}

juce::File ErbProcessor::writeTempMidi() const
{
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("EpicRoyalBattle").getChildFile (fileBase() + ".mid");
    f.getParentDirectory().createDirectory();
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (os.openedOk()) makeMidi().writeTo (os);
    return f;
}

namespace
{
struct ExportJob : juce::Thread
{
    ExportJob (std::shared_ptr<const Song> s, Settings st, std::array<PartMix, numParts> m, bool fx, juce::File f, bool mp3, std::function<void (bool)> d, std::atomic<bool>& flag)
        : juce::Thread ("Epic Royal Battle export"), song (std::move (s)), settings (st), mix (m), delay (fx), file (std::move (f)), asMp3 (mp3), done (std::move (d)), busy (flag) {}
    void run() override
    {
        auto buf = Engine::renderOffline (song, settings, mix, 44100, delay, 3.0);
        // trim the silent end, fade the last moment
        int last = buf.getNumSamples();
        while (last > 44100 && buf.getMagnitude (0, last - 512, 512) < 1e-4f && buf.getMagnitude (1, last - 512, 512) < 1e-4f) last -= 512;
        buf.setSize (2, last, true);
        const int fade = juce::jmin (last, 4410); for (int c = 0; c < 2; ++c) buf.applyGainRamp (c, last - fade, fade, 1.0f, 0.0f);
        bool ok = false;
        file.deleteFile();
        if (asMp3) ok = Mp3Writer::write (buf, 44100, file, 192);
        else
        {
            juce::WavAudioFormat wav;
            if (auto os = std::unique_ptr<juce::OutputStream> (file.createOutputStream()))
                if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), 44100, 2, 24, {}, 0)))
                { os.release(); ok = w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples()); }
        }
        auto cb = done; auto* flag = &busy;
        juce::MessageManager::callAsync ([cb, ok, flag] { flag->store (false); if (cb) cb (ok); });
    }
    std::shared_ptr<const Song> song; Settings settings; std::array<PartMix, numParts> mix; bool delay; juce::File file; bool asMp3;
    std::function<void (bool)> done; std::atomic<bool>& busy;
};
}

void ErbProcessor::exportAudio (juce::File f, bool mp3, std::function<void (bool)> done)
{
    if (exporting.exchange (true)) return;
    if (exportThread) exportThread->stopThread (20000);
    exportThread = std::make_unique<ExportJob> (getSong(), settings, mix, delayOn, f, mp3, std::move (done), exporting);
    exportThread->startThread();
}

// ---------------------------------------------------------------- state
void ErbProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree t ("EpicRoyalBattle");
    const auto& s = settings;
    t.setProperty ("key", s.key, nullptr); t.setProperty ("jour", s.jour, nullptr); t.setProperty ("style", s.style, nullptr);
    t.setProperty ("len", s.len, nullptr); t.setProperty ("sig", s.sig, nullptr); t.setProperty ("bpm", s.bpm, nullptr);
    t.setProperty ("dens", s.dens, nullptr); t.setProperty ("orn", s.orn, nullptr); t.setProperty ("vary", s.vary, nullptr);
    t.setProperty ("feel", s.feel, nullptr); t.setProperty ("drums", s.drums, nullptr);
    t.setProperty ("seed", (juce::int64) s.seed, nullptr); t.setProperty ("cseed", (juce::int64) s.cseed, nullptr);
    t.setProperty ("endless", endless.load(), nullptr); t.setProperty ("hostSync", hostSync.load(), nullptr); t.setProperty ("delay", delayOn, nullptr);
    for (int k = 0; k < numParts; ++k)
    {
        juce::ValueTree p ("Part"); p.setProperty ("sound", juce::String (sounds()[(size_t) mix[(size_t) k].sound].name), nullptr);
        p.setProperty ("level", mix[(size_t) k].levelDb, nullptr); p.setProperty ("on", mix[(size_t) k].on, nullptr); t.addChild (p, -1, nullptr);
    }
    juce::MemoryOutputStream os (dest, false); t.writeToStream (os);
}

void ErbProcessor::setStateInformation (const void* data, int size)
{
    auto t = juce::ValueTree::readFromData (data, (size_t) size);
    if (! t.hasType ("EpicRoyalBattle")) return;
    Settings s;
    s.key = juce::jlimit (0, 11, (int) t.getProperty ("key", 9)); s.jour = juce::jlimit (0, 7, (int) t.getProperty ("jour", 0));
    s.style = juce::jlimit (0, 3, (int) t.getProperty ("style", 0)); s.len = juce::jlimit (0, 4, (int) t.getProperty ("len", 0));
    s.sig = (int) t.getProperty ("sig", 4); if (std::find (meterOrder().begin(), meterOrder().end(), s.sig) == meterOrder().end()) s.sig = 4;
    s.bpm = juce::jlimit (50, 180, (int) t.getProperty ("bpm", 112));
    s.dens = (float) t.getProperty ("dens", 0.6); s.orn = (float) t.getProperty ("orn", 0.3); s.vary = (float) t.getProperty ("vary", 0.5);
    s.feel = juce::jlimit (0, 5, (int) t.getProperty ("feel", 0)); s.drums = (bool) t.getProperty ("drums", true);
    s.seed = (uint32_t) (juce::int64) t.getProperty ("seed", 12345); s.cseed = (uint32_t) (juce::int64) t.getProperty ("cseed", 777);
    endless.store ((bool) t.getProperty ("endless", false)); hostSync.store ((bool) t.getProperty ("hostSync", true));
    setDelay ((bool) t.getProperty ("delay", true));
    auto m = mix;
    for (int k = 0; k < numParts && k < t.getNumChildren(); ++k)
    {
        auto p = t.getChild (k); const juce::String nm = p.getProperty ("sound").toString();
        for (int i = 0; i < (int) sounds().size(); ++i) if (nm == sounds()[(size_t) i].name) m[(size_t) k].sound = i;
        m[(size_t) k].levelDb = juce::jlimit (-30.0f, 12.0f, (float) p.getProperty ("level", 0.0)); m[(size_t) k].on = (bool) p.getProperty ("on", true);
    }
    setMix (m);
    settings = s;
    history.clear(); histPos = -1;
    rebuild (true);
    pushHistory();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ErbProcessor(); }
