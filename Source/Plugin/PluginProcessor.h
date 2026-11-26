// Dungeon Rogue - audio processor: sequencer engine, built-in synth, hosted VST3 instruments.
#pragma once
#include <JuceHeader.h>
#include "Generator.h"
#include "Renderer.h"
#include "Serialization.h"
#include "Mixer.h"
#include <atomic>
#include <bitset>

class DungeonRogueProcessor : public juce::AudioProcessor,
                              public juce::ChangeBroadcaster
{
public:
    DungeonRogueProcessor();
    ~DungeonRogueProcessor() override;

    //==== AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Dungeon Rogue"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==== Loop model (message thread)
    dr::Loop& getLoop() { return loop; }
    const dr::Loop& getLoop() const { return loop; }
    void beginEdit();                   // snapshot for undo
    void endEdit();                     // publish to audio + notify UI
    void refreshPlayback();             // publish to audio + notify UI without syncing instruments
    void setLoop (const dr::Loop& l, bool undoable = true);
    void undo();
    void redo();
    bool canUndo() const { return history.canUndo(); }
    bool canRedo() const { return history.canRedo(); }
    std::vector<int> targetTracks() const;    // selected tracks (or all if Select All)
    std::atomic<bool> selectAll { false };
    std::atomic<int> activeTrack { 0 };

    void addTrack (dr::Role r);
    void removeTrack (int index);
    void setTrackPatch (int index, const dr::SynthPatch& p);

    //==== Hosted plugins
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;
    bool loadPluginForTrack (int index, const juce::PluginDescription& desc, juce::String& error);
    void clearPluginForTrack (int index);
    juce::AudioPluginInstance* getTrackPlugin (int index);
    juce::String describeInstrument (int index);
    void captureTrackPluginStates();          // copy hosted plugin states into the loop's tracks
    void restorePluginsFromLoop();            // instantiate plugins described in the loop's tracks
    juce::String saveInstrumentState();       // JSON
    bool loadInstrumentState (const juce::String& json, juce::String& error);
    void saveKnownPlugins();
    void loadKnownPlugins();

    //==== Transport
    void setPlaying (bool shouldPlay);
    bool isPlaying() const { return playing.load(); }
    double getPositionBeats() const { return uiPosition.load(); }
    double getPositionSeconds() const;
    void panic() { panicRequested = true; }
    std::atomic<bool> hostSync { false };
    std::atomic<bool> recording { false };
    std::atomic<bool> metronome { false };
    std::atomic<bool> hostIsPlaying { false };
    std::atomic<double> hostBpm { 0.0 };

    //==== Mixer / meters
    const dr::Meter* trackMeter (int index) const;
    const dr::MasterBus& getMasterBus() const { return masterBus; }
    void startGainStaging();
    juce::String finishGainStaging();     // applies trims, returns a summary
    void randomizeTrackInstrument (int index);
    void setLiveInput (bool chord, int chordType, bool assist, const std::string& assistPreset);
    void seekTo (double beat);
    std::atomic<double> seekRequest { -1.0 };
    std::atomic<double> startBeat { 0.0 };

    //==== Pattern playback
    void setPattern (const dr::Pattern& p);
    dr::Pattern getPattern() const;
    void playPattern (const dr::Pattern& p);
    void stopPattern();
    bool isPatternMode() const { return patternMode.load(); }
    double patternLengthBeats() const { return patternLength; }

    //==== Recording / live input
    struct RecEvent { double beat; int pitch; int velocity; };
    std::vector<RecEvent> popRecorded();
    juce::MidiKeyboardState keyboardState;    // on-screen keyboard (Synth tab audition)
    std::atomic<int> auditionTrack { -1 };    // -1 = active track

    //==== MIDI learn
    enum LearnAction { LearnPlay, LearnBigDice, LearnSpeed, LearnRange, LearnDensity, LearnStrum, LearnPanic, NumLearnActions };
    static const char* learnActionName (int a);
    std::atomic<int> learnTarget { -1 };
    std::array<std::atomic<int>, NumLearnActions> learnCC;
    struct CCEvent { int action; int value; };
    std::vector<CCEvent> popLearnEvents();

    //==== Offline render through current instruments (hosted plugins + built-in synth)
    dr::StereoBuffer renderOffline (const dr::Loop& l, int repeats, double tailSeconds, double sampleRate,
                                    std::function<bool (float)> progress = nullptr);
    double currentSampleRate() const { return sampleRateHz; }

    void housekeeping();
    double patternRefBpm = 66.0;
    juce::String lastStatus;
    std::function<void()> onStateRestored;

private:
    struct Slot
    {
        std::unique_ptr<juce::AudioPluginInstance> plugin;
        dr::DungeonSynth synth;
        std::bitset<128> sounding;
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buffer;
        juce::String desc;   // XML of the hosted plugin description (empty = built-in synth)
        juce::String patchKey;
        dr::ChannelStrip strip;
    };
    struct TrackPlay
    {
        std::vector<dr::PlayEvent> events;
        bool audible = true;
        float volume = 1.0f, pan = 0.0f;
        dr::ChannelSettings mix;
    };
    struct Snapshot
    {
        std::vector<TrackPlay> tracks;
        double lengthBeats = 16.0;
        double bpm = 66.0;
        double speed = 1.0;
        double barBeats = 4.0;
        dr::MasterSettings master;
        int key = 2, scale = 1;
    };
    struct LiveSettings
    {
        bool chord = false;
        int chordType = 0;
        int assistKind = 0;               // 0 none, 1 arp, 2 motif
        std::vector<int> seq;
        double step = 0.5, gate = 0.9;
        std::vector<dr::MotifNote> motif;
        double motifLen = 4.0;
    };
    struct LiveEngine
    {
        std::array<std::array<int, 6>, 128> chordOf {};
        std::array<int, 128> chordCount {};
        std::array<int, 128> outCount {};
        std::array<int, 24> held {};
        int numHeld = 0, stepIdx = 0, arpNote = -1;
        double nextStep = 0.0, clock = 0.0;
        struct Pending { double beat; int pitch; int vel; int srcKey; };
        std::array<Pending, 512> pend {};
        int numPend = 0;
    };
    void processLiveInput (const juce::MidiMessage& m, int smp, int n, double bps, double start, double L, bool play, int thru, juce::MidiBuffer& out);
    void advanceLive (int n, double bps, double start, double L, bool play, int thru, juce::MidiBuffer& out);
    void emitLive (int pitch, int vel, int smp, double bpsStart, double bps, double L, bool play, int thru, juce::MidiBuffer& out);
    LiveEngine live;
    std::shared_ptr<LiveSettings> liveSettings, pendingLive;
    dr::MasterBus masterBus;

    void publishSnapshot();
    void syncSlots();
    std::shared_ptr<Snapshot> buildSnapshot (const dr::Loop& l) const;
    void allNotesOff (juce::MidiBuffer* out);
    void renderSlot (Slot& s, int numSamples, double bpm);

    dr::Loop loop;
    dr::History history;
    juce::CriticalSection cacheLock;
    std::string stateCache, patternCache;
    bool wasPlaying = false;

    juce::CriticalSection slotLock;
    std::vector<std::unique_ptr<Slot>> slots, patternSlots;

    juce::SpinLock snapLock;
    std::shared_ptr<Snapshot> pendingSnap, currentSnap, pendingPatternSnap, patternSnap;
    std::vector<std::shared_ptr<Snapshot>> trash;

    std::atomic<bool> playing { false }, panicRequested { false }, patternMode { false }, stopRequested { false };
    double positionBeats = 0.0;
    std::atomic<double> uiPosition { 0.0 };
    double sampleRateHz = 44100.0;
    int blockSize = 512;
    double patternLength = 0.0;
    float masterGain = 0.5f;
    juce::MidiBuffer outMidi;
    double clickPhase = 0.0; int clickRemaining = 0; float clickFreq = 1000.0f;

    juce::AbstractFifo recFifo { 1024 };
    std::array<RecEvent, 1024> recBuffer;
    juce::AbstractFifo ccFifo { 256 };
    std::array<CCEvent, 256> ccBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DungeonRogueProcessor)
};
