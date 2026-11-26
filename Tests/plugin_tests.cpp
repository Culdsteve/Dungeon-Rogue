// Dungeon Rogue headless host tests: drives the real AudioProcessor like a DAW would.
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <chrono>
#include <cstdio>

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

struct Stats { float peak = 0; double rms = 0; bool finite = true; int midiOut = 0; };

static Stats run (DungeonRogueProcessor& p, double seconds, int blockSize, double sr, juce::MidiBuffer* inject = nullptr)
{
    Stats s;
    juce::AudioBuffer<float> buf (2, blockSize);
    const int blocks = (int) (seconds * sr / blockSize);
    double sum = 0; long n = 0;
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        if (inject != nullptr && b == 0) midi = *inject;
        p.processBlock (buf, midi);
        s.midiOut += midi.getNumEvents();
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < blockSize; ++i)
            {
                const float v = buf.getSample (ch, i);
                if (! std::isfinite (v)) s.finite = false;
                s.peak = std::max (s.peak, std::abs (v));
                sum += v * v; ++n;
            }
    }
    s.rms = n ? std::sqrt (sum / n) : 0;
    return s;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    const double sr = 48000.0;

    // 1. playback
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        p.setPlaying (true);
        auto t0 = std::chrono::steady_clock::now();
        auto s = run (p, 30.0, 512, sr);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("playback: peak %.3f rms %.4f midiOut %d  (30 s rendered in %.2f s = %.1fx realtime)\n", s.peak, s.rms, s.midiOut, secs, 30.0 / secs);
        CHECK (s.finite);
        CHECK (s.peak > 0.05f && s.peak < 2.0f);
        CHECK (s.midiOut > 20);
        CHECK (p.getPositionBeats() >= 0 && p.getPositionBeats() < p.getLoop().lengthBeats());

        // stop -> tail decays to silence
        p.setPlaying (false);
        run (p, 8.0, 512, sr);
        auto quiet = run (p, 1.0, 512, sr);
        std::printf ("after stop: peak %.5f\n", quiet.peak);
        CHECK (quiet.peak < 0.01f);

        // panic mid-playback
        p.setPlaying (true);
        run (p, 2.0, 512, sr);
        p.panic();
        p.setPlaying (false);
        run (p, 0.1, 512, sr);
        auto afterPanic = run (p, 0.5, 512, sr);
        CHECK (afterPanic.peak < 0.01f);
    }

    // 2. odd block sizes and sample rates
    for (int bs : { 1, 17, 64, 333, 2048 })
        for (double rate : { 44100.0, 96000.0 })
        {
            DungeonRogueProcessor p;
            p.prepareToPlay (rate, bs);
            p.setPlaying (true);
            auto s = run (p, bs == 1 ? 0.5 : 3.0, bs, rate);
            CHECK (s.finite);
            CHECK (s.peak < 2.0f);
        }

    // 3. state save / restore round trip
    {
        DungeonRogueProcessor a;
        a.prepareToPlay (sr, 512);
        a.getLoop().tracks[0].mute = true;
        a.getLoop().name = "State Test";
        a.endEdit();
        a.hostSync = true;
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        DungeonRogueProcessor b;
        b.prepareToPlay (sr, 512);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (b.getLoop().name == "State Test");
        CHECK (b.getLoop().tracks.size() == a.getLoop().tracks.size());
        CHECK (b.getLoop().tracks[0].mute);
        CHECK (b.hostSync.load());
        CHECK (dr::loopToJson (a.getLoop()) == dr::loopToJson (b.getLoop()));
    }

    // 4. undo / redo / tracks
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 256);
        const auto n = p.getLoop().tracks.size();
        p.addTrack (dr::Role::Arp);
        CHECK (p.getLoop().tracks.size() == n + 1);
        p.undo();
        CHECK (p.getLoop().tracks.size() == n);
        p.redo();
        CHECK (p.getLoop().tracks.size() == n + 1);
        p.removeTrack (0);
        CHECK (p.getLoop().tracks.size() == n);
        p.setPlaying (true);
        CHECK (run (p, 2.0, 256, sr).finite);
    }

    // 5. pattern playback
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        dr::Pattern pat;
        for (uint32_t s : { 1u, 2u, 3u })
        {
            auto l = dr::gen::newLoop ("Winter Keep", s, 0.5f);
            pat.blocks.push_back ({ l.name, dr::loopToJson (l, false), 1 });
        }
        p.playPattern (pat);
        CHECK (p.isPatternMode());
        auto s = run (p, 10.0, 512, sr);
        CHECK (s.finite && s.peak > 0.05f);
        p.stopPattern();
        CHECK (! p.isPatternMode());
    }

    // 6. recording from MIDI input
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        p.recording = true;
        p.setPlaying (true);
        juce::MidiBuffer in;
        in.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 10);
        in.addEvent (juce::MidiMessage::noteOff (1, 64), 400);
        run (p, 0.1, 512, sr, &in);
        auto rec = p.popRecorded();
        CHECK (rec.size() == 2);
        if (rec.size() == 2) { CHECK (rec[0].velocity == 100); CHECK (rec[1].velocity == 0); CHECK (rec[1].beat > rec[0].beat); }
    }

    // 7. MIDI learn
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        p.learnTarget = DungeonRogueProcessor::LearnBigDice;
        juce::MidiBuffer in;
        in.addEvent (juce::MidiMessage::controllerEvent (1, 21, 127), 0);
        run (p, 0.02, 512, sr, &in);
        CHECK (p.learnCC[DungeonRogueProcessor::LearnBigDice] == 21);
        in.clear();
        in.addEvent (juce::MidiMessage::controllerEvent (1, 21, 127), 0);
        run (p, 0.02, 512, sr, &in);
        auto ev = p.popLearnEvents();
        bool found = false;
        for (auto& e : ev) if (e.action == DungeonRogueProcessor::LearnBigDice) found = true;
        CHECK (found);
        p.learnCC[DungeonRogueProcessor::LearnBigDice] = -1;
    }

    // 8. offline render (export path) incl. speed
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        auto loop = p.getLoop();
        loop.speed = 2.0;
        auto buf = p.renderOffline (loop, 1, 1.0, 44100.0);
        const double expected = loop.seconds() + 1.0;
        CHECK (std::abs (buf.size() / 44100.0 - expected) < 0.2);
        CHECK (! dr::encodeMp3 (buf, 192).empty());
    }

    // 10. live chord mode: one key in -> a full chord out (heard and recorded)
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        p.setLiveInput (true, dr::gen::Triad, false, {});
        p.recording = true;
        p.setPlaying (true);
        juce::MidiBuffer in;
        in.addEvent (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100), 10);
        in.addEvent (juce::MidiMessage::noteOff (1, 62), 300);
        run (p, 0.05, 512, sr, &in);
        auto rec = p.popRecorded();
        int ons = 0, offs = 0;
        for (auto& e : rec) (e.velocity > 0 ? ons : offs)++;
        CHECK (ons == 3 && offs == 3);
    }
    // 11. live arpeggiator: holding a key produces a stream of notes
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        p.setLiveInput (false, 0, true, "Arp: Ascend 16ths Legato");
        p.recording = true;
        p.setPlaying (true);
        juce::MidiBuffer in;
        in.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        run (p, 0.02, 512, sr, &in);          // pick up settings + key down
        run (p, 2.0, 512, sr);                // hold for 2 seconds
        auto rec = p.popRecorded();
        int ons = 0; for (auto& e : rec) if (e.velocity > 0) ++ons;
        CHECK (ons >= 6);
    }
    // 12. seek, meters and auto gain staging
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        p.seekTo (8.0);
        CHECK (std::abs (p.getPositionBeats() - 8.0) < 1e-6);
        p.setPlaying (true);
        run (p, 0.02, 512, sr);
        CHECK (p.getPositionBeats() >= 8.0 && p.getPositionBeats() < 9.0);
        p.startGainStaging();
        auto s = run (p, 6.0, 512, sr);
        CHECK (s.peak <= juce::Decibels::decibelsToGain (-1.0f) + 1e-4f);   // master ceiling holds
        CHECK (p.trackMeter (0) != nullptr && p.trackMeter (0)->maxRawPeak.load() > 0.0f);
        auto summary = p.finishGainStaging();
        CHECK (summary.contains ("dB"));
        for (auto& t : p.getLoop().tracks) CHECK (t.mix.trimDb >= -36.0f && t.mix.trimDb <= 12.0f);
        p.undo();   // gain staging is undoable
    }

    // 9. editor opens and closes (needs a display)
    if (juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() != nullptr)
    {
        DungeonRogueProcessor p;
        p.prepareToPlay (sr, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        CHECK (ed != nullptr);
        ed->setSize (1200, 800);
        p.addTrack (dr::Role::Drone);
        p.setPlaying (true);
        run (p, 1.0, 512, sr);
        juce::Image img (juce::Image::ARGB, 1200, 800, true);
        {
            juce::Graphics g (img);
            ed->paintEntireComponent (g, true);
        }
        CHECK (img.getPixelAt (600, 400).getAlpha() > 0);
        img.rescaled (600, 400).getPixelAt (0, 0);
        juce::PNGImageFormat png;
        juce::FileOutputStream os (juce::File::getCurrentWorkingDirectory().getChildFile ("editor_offscreen.png"));
        if (os.openedOk()) { os.setPosition (0); os.truncate(); png.writeImageToStream (img, os); }
        ed.reset();
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
