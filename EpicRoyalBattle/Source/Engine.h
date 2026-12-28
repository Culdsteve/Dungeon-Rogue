#pragma once
#include "Song.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <memory>
#include <map>
#include <mutex>

namespace erb
{
struct SoundDef
{
    const char* name; int part; int gm; int oct; char kind;   // kind: 'w' wind (brass expression), 's' sustained, 'p' plucked / struck
    float attack, release, cutoff, vibRate, vibCents, tremRate, tremDepth, reverb, scoop, gain;
};
const std::vector<SoundDef>& sounds();
/** The sounds a part can choose (its own first). */
std::vector<int> soundsForPart (int part);
int defaultSound (int part);
extern const char* const partNames[numParts];

/** The recorded instruments (FluidR3 General MIDI SoundFont, MIT licence): one note every three semitones, decoded
    the first time an instrument is used and then kept. */
class SampleBank
{
public:
    struct Sample { juce::AudioBuffer<float> data; double rate = 44100; int loopA = 0, loopB = 0; };
    struct Instrument { std::map<int, Sample> notes; const Sample* find (int midi, int& anchor) const; };
    static SampleBank& get();
    /** Decodes the instrument if needed (call off the audio thread). Never unloaded, so the pointer stays valid. */
    const Instrument* load (int gm);
    /** Already decoded, or nullptr (safe on the audio thread). */
    const Instrument* loaded (int gm) const;
private:
    SampleBank();
    mutable std::mutex lock;
    std::map<int, std::unique_ptr<Instrument>> insts;
    std::array<std::atomic<const Instrument*>, 128> fast {};
    juce::AudioFormatManager formats;
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set (const char* type, double f, double q, double sr, double gainDb = 0);
    inline float process (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

struct PartMix { int sound = 0; float levelDb = 0; bool on = true; };

/** Plays a song: sampler voices for the instruments, the field snare and cymbals, a mixer, reverb and delay, and a
    master compressor and limiter (the web app's mixer defaults). */
class Engine
{
public:
    Engine();
    void prepare (double sampleRate, int maxBlock);
    void setSong (std::shared_ptr<const Song> song, const Settings& s);
    void setMix (const std::array<PartMix, numParts>& m);
    std::array<PartMix, numParts> getMix() const;
    void setFx (bool delayOn) { fxOn = delayOn; }
    /** Loads the samples the chosen sounds need (message thread). */
    void loadSounds();

    /** Renders `num` samples from song position `beat` at `bpm` (beat may wrap: the caller passes a position inside the
        song). Notes that start in this block are played; MIDI for them goes to midiOut if given. */
    void process (juce::AudioBuffer<float>& out, int start, int num, double beat, double bpm, juce::MidiBuffer* midiOut);
    void reset (bool hard = true);
    void allNotesOff (juce::MidiBuffer* midiOut, int sampleOffset);
    double songBeats() const;

    /** The whole song offline (with a few seconds of tail). */
    static juce::AudioBuffer<float> renderOffline (std::shared_ptr<const Song> song, const Settings& s, const std::array<PartMix, numParts>& mix,
                                                   double sampleRate, bool fx, double tailSeconds = 3.0, double* songSamples = nullptr);

private:
    struct Voice
    {
        bool active = false; int part = 0; const SampleBank::Sample* smp = nullptr; const SoundDef* def = nullptr;
        double pos = 0, baseRate = 1; bool loops = false; char dr = 0; bool roll = false;
        int age = 0; double t = 0, dur = 0;      // seconds since the start, note length in seconds
        float vel = 0, env = 0, gain = 0; bool wind = false, sus = false, plk = false, swell = false;
        float att = 0.01f, relTau = 0.1f, holdEnd = 0, scoopC = 0, scoopT = 0.07f, vibDepth = 0, vibRate = 0, trem = 0, tremRate = 0;
        float panL = 0.7f, panR = 0.7f, send = 0; Biquad lp, f2, f3; float oscPh = 0; double vibPh = 0, tremPh = 0;
        int startDelay = 0;
    };
    void startNote (const NoteEv& n, int offset, double secPerBeat);
    void renderVoices (int num);

    double sr = 44100; int maxBlockSize = 512;
    std::shared_ptr<const Song> song; Settings settings;
    std::array<PartMix, numParts> mix {};
    std::array<float, numParts> partGain {}, partPanL {}, partPanR {}, partSend {};
    std::array<const SampleBank::Instrument*, numParts> inst {};
    std::vector<Voice> voices; int ageCounter = 0;
    size_t nextNote = 0; double lastBeat = -1;
    juce::AudioBuffer<float> dry, wet;
    juce::Reverb reverb; Biquad rvHp[2], rvLp[2];
    std::vector<float> dlBuf[2]; int dlPos = 0; Biquad dlLp[2], dlHp[2]; bool fxOn = true;
    float compEnv = 0, limEnv = 0;
    juce::Random noise;
    struct PendingOff { juce::int64 at; int ch, pitch; };
    std::vector<PendingOff> offs; juce::int64 clock = 0;
    juce::SpinLock songLock;
};
} // namespace erb
