#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Song.h"
#include "Engine.h"

/** Epic Royal Battle: writes royal fanfares, anthems, marches and battle music for trumpet, brass, strings, low brass and
    timpani, plays them with recorded orchestral instruments, and sends the notes as MIDI (parts on channels 1-5, the
    field drums on 10). */
class ErbProcessor : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::Timer
{
public:
    ErbProcessor();
    ~ErbProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Epic Royal Battle"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- the song
    erb::Settings getSettings() const { return settings; }
    /** New settings: the song is rewritten (keeps playing from the same bar if it is playing). */
    void applySettings (const erb::Settings&, bool keepHistory = false);
    void newSong();            // a random key, style, time and tempo
    void previous();
    void next();               // forward in the history, or a new song
    bool hasPrevious() const { return histPos > 0; }
    std::shared_ptr<const erb::Song> getSong() const { return std::atomic_load (&song); }
    juce::String getMeta() const;

    // ---- sounds and mixer
    std::array<erb::PartMix, erb::numParts> getMix() const { return mix; }
    void setMix (const std::array<erb::PartMix, erb::numParts>&);
    void shuffleSounds();
    bool delayOn = true;
    void setDelay (bool on) { delayOn = on; engine.setFx (on); }

    // ---- transport
    void play();
    void stop();
    bool isPlaying() const { return playing.load(); }
    bool isHostDriving() const { return hostDriving.load(); }
    double getBeat() const { return beat.load(); }
    void seekBeat (double b);
    std::atomic<bool> endless { false }, hostSync { true };
    bool isPlugin() const { return wrapperType != wrapperType_Standalone; }

    // ---- files
    juce::MidiFile makeMidi() const;
    juce::File writeTempMidi() const;
    juce::String fileBase() const;
    /** Renders the song on a background thread and writes a WAV or MP3; done() is called on the message thread. */
    void exportAudio (juce::File, bool mp3, std::function<void (bool ok)> done);
    std::atomic<bool> exporting { false };

private:
    void timerCallback() override;
    void rebuild (bool resetPosition);
    void pushHistory();

    erb::Settings settings;
    std::array<erb::PartMix, erb::numParts> mix {};
    std::shared_ptr<const erb::Song> song;
    erb::Engine engine;
    std::vector<erb::Settings> history; int histPos = -1;
    juce::Random rnd;

    std::atomic<bool> playing { false }, hostDriving { false }, reachedEnd { false }, panic { false };
    std::atomic<double> beat { 0 };
    std::atomic<double> seekTo { -1 };
    std::atomic<int> curBpm { 112 }, curLen { 0 };
    bool lastHostPlaying = false;
    double sampleRate = 44100;
    std::unique_ptr<juce::Thread> exportThread;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ErbProcessor)
};
