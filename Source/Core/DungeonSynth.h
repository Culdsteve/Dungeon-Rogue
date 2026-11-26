// Dungeon Rogue - built-in "Dungeon Synth" engine.
// Polyphonic subtractive/formant/FM synth with lo-fi tape character and big hall reverb.
#pragma once
#include <string>
#include <vector>
#include <array>
#include <cstdint>

namespace dr
{
enum class Wave { Sine, Triangle, Saw, Pulse, Choir, Organ, Bell, Noise, Count };
const char* waveName (Wave w);

struct SynthPatch
{
    std::string name = "Init";
    std::string category = "Pad";

    int wave1 = (int) Wave::Saw, wave2 = (int) Wave::Saw;
    float mix2 = 0.5f;            // 0..1 level of osc2
    float semi2 = 0.0f, cents2 = 7.0f;
    float pulseWidth = 0.5f, pwm = 0.0f;
    int unison = 1;               // 1..4 voices per oscillator
    float spread = 12.0f;         // unison spread (cents)
    float noise = 0.0f;
    float fmIndex = 0.0f, fmRatio = 2.0f;
    int vowel = 0;                // choir vowel: 0=A 1=O 2=U 3=E 4=I

    int filterType = 1;           // 0=LP12 1=LP24 2=BP 3=HP
    float cutoff = 2400.0f, resonance = 0.15f, drive = 0.0f;
    float filterEnv = 0.0f;       // octaves
    float keytrack = 0.5f;

    float fA = 0.3f, fD = 1.0f, fS = 0.5f, fR = 1.5f;
    float aA = 0.6f, aD = 1.0f, aS = 0.8f, aR = 2.0f;

    float lfoRate = 0.25f, lfoPitch = 0.0f, lfoCutoff = 0.0f, lfoAmp = 0.0f;
    float pitchEnv = 0.0f, pitchDecay = 0.08f; // semitones, seconds
    float glide = 0.0f;

    float wow = 0.15f;            // tape wow & flutter 0..1
    float crushBits = 16.0f;      // 4..16
    float crushRate = 1.0f;       // 1..16 (sample-rate reduction factor)
    float hiss = 0.0f;
    float chorus = 0.2f;
    float delayMix = 0.0f, delayBeats = 0.75f, delayFeedback = 0.35f;
    float reverbMix = 0.35f, reverbSize = 0.88f, reverbDamp = 0.45f;
    float width = 1.0f;
    float gain = 0.7f;
};

struct Svf
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    // returns {lp, bp, hp}
    inline void process (float x, float g, float k, float& lp, float& bp, float& hp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

class Freeverb
{
public:
    void prepare (double sr);
    void set (float size, float damp);
    void process (float inL, float inR, float& outL, float& outR);
    void clear();
private:
    struct Comb { std::vector<float> buf; size_t idx = 0; float store = 0; };
    struct AP { std::vector<float> buf; size_t idx = 0; };
    std::array<Comb, 8> cl, cr;
    std::array<AP, 4> al, ar;
    float feedback = 0.84f, damp = 0.2f;
};

class DungeonSynth
{
public:
    DungeonSynth();
    void prepare (double sampleRate);
    void setPatch (const SynthPatch& p);
    const SynthPatch& patch() const { return p; }
    void setTempo (double bpm) { tempo = bpm > 1 ? bpm : 120.0; }
    void noteOn (int note, int velocity);
    void noteOff (int note);
    void allNotesOff (bool hard);
    /** Renders (overwrites) n samples. */
    void render (float* L, float* R, int n);
    bool isSilent() const;

private:
    struct Env
    {
        enum Stage { Idle, Attack, Decay, Sustain, Release } st = Idle;
        float v = 0;
        void on() { st = Attack; }
        void off() { if (st != Idle) st = Release; }
        float tick (float a, float d, float s, float r, float sr);
    };
    struct Voice
    {
        bool active = false, held = false;
        int note = 0; float vel = 1; uint32_t age = 0;
        float freq = 440, targetFreq = 440;
        std::array<double, 8> ph {};
        double fmPh = 0, bellPh = 0;
        Env amp, flt;
        Svf f1, f2;
        std::array<Svf, 3> formant;
        float pitchEnvV = 0;
    };

    float osc (int wave, double& phase, double inc, float pw, Voice& v, double fmMod);
    void voiceTick (Voice& v, float& outL, float& outR, float lfo);

    struct Coefs { float a, ad, ar, fa, fd, fr, pd, gl; double det[4]; double ratio2; float formantG[3]; } c {};
    void updateCoefs();

    SynthPatch p;
    double sr = 44100.0, tempo = 120.0;
    std::array<Voice, 16> voices;
    uint32_t ageCounter = 0;
    double lfoPh = 0, wowPh = 0, flutterPh = 0;
    uint32_t rng = 0x1234567u;
    float frand();

    // FX state
    std::vector<float> chorusL, chorusR; size_t chorusIdx = 0; double chorusPh = 0;
    std::vector<float> wowBuf; size_t wowIdx = 0;
    std::vector<float> dlyL, dlyR; size_t dlyIdx = 0;
    Freeverb reverb;
    float crushHoldL = 0, crushHoldR = 0, crushCount = 0;
    float hissLp = 0;
    int silentSamples = 0;
};

const std::vector<SynthPatch>& factoryPatches();
const SynthPatch* findFactoryPatch (const std::string& name);
SynthPatch randomPatch (uint32_t seed);
} // namespace dr
