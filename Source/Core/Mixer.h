// Dungeon Rogue - mixer DSP: channel strips (trim, EQ, compressor, FX, fader/pan, meters)
// and the master bus (trim, dynamic EQ, -1 dBFS brickwall limiter).
#pragma once
#include "Model.h"
#include "DungeonSynth.h"
#include <array>
#include <atomic>
#include <vector>

namespace dr
{
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] {}, z2[2] {};
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    inline float process (float x, int ch)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }
    void setHighPass (double sr, double f, double q);
    void setLowPass (double sr, double f, double q);
    void setPeak (double sr, double f, double q, double gainDb);
    void setLowShelf (double sr, double f, double gainDb);
    void setBandPass (double sr, double f, double q);
    double magnitudeDb (double sr, double f) const;
};

/** EQ presets that carve a place for each instrument role. */
EqSettings eqPresetForRole (Role r);
std::vector<std::string> eqPresetNames();
EqSettings eqPresetByName (const std::string& name, Role r);
CompSettings compPresetForRole (Role r);
/** Magnitude response of an EQ setting (for drawing). */
double eqResponseDb (const EqSettings& eq, double freq, double sr = 48000.0);

struct Meter
{
    std::atomic<float> peak { 0.0f }, rms { 0.0f }, gainReductionDb { 0.0f };
    std::atomic<float> maxPeak { 0.0f };    // since last reset (auto gain staging)
    std::atomic<float> maxRawPeak { 0.0f }; // pre-trim instrument peak since last reset
    void resetMax() { maxPeak = 0.0f; maxRawPeak = 0.0f; }
};

class ChannelStrip
{
public:
    ChannelStrip();
    void prepare (double sampleRate, int maxBlock);
    void reset();
    /** Updates parameters (cheap when unchanged). */
    void set (const ChannelSettings& s, float fader, float pan, double bpm);
    /** Processes a stereo block in place: trim, EQ, compressor, FX, fader and pan. */
    void process (float* L, float* R, int n);
    Meter meter;

private:
    void updateFilters();
    ChannelSettings cs;
    float fader = 1.0f, pan = 0.0f;
    double sr = 44100.0, bpm = 120.0;
    bool dirty = true;
    Biquad hpf1, hpf2, mud, harsh, carve, lpf;
    float compEnv = 0.0f, compGainDb = 0.0f;
    // FX
    Freeverb reverb;
    std::vector<float> dlyL, dlyR, echoL, echoR, modL, modR;
    size_t dlyIdx = 0, echoIdx = 0, modIdx = 0;
    float echoLp = 0, echoLpR = 0;
    double lfo1 = 0, lfo2 = 0, lfo3 = 0;
    float rmsAcc = 0;
};

class MasterBus
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void set (const MasterSettings& m) { ms = m; }
    void process (float* L, float* R, int n);
    Meter meter;
    std::atomic<float> lowReductionDb { 0.0f }, harshReductionDb { 0.0f }, limiterReductionDb { 0.0f };
    std::atomic<float> maxPreLimiterPeak { 0.0f };

private:
    MasterSettings ms;
    double sr = 44100.0;
    Biquad lowSense, harshSense, lowShelf, harshBell;
    float lowEnv = 0, harshEnv = 0, lastLowDb = 0, lastHarshDb = 0;
    int coefCounter = 0;
    std::vector<float> laL, laR;  // limiter look-ahead
    std::vector<float> peakWin;
    size_t laIdx = 0;
    int laLen = 64;
    float limGain = 1.0f;
};

float dbToGain (float db);
float gainToDb (float g);
} // namespace dr
