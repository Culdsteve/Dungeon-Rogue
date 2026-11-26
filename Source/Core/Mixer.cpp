#include "Mixer.h"
#include <algorithm>
#include <cmath>
#include <complex>

namespace dr
{
static constexpr double kPi = 3.14159265358979323846;

float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
float gainToDb (float g) { return g > 1.0e-6f ? 20.0f * std::log10 (g) : -120.0f; }

//==============================================================================
void Biquad::setHighPass (double sr, double f, double q)
{
    const double w = 2 * kPi * std::clamp (f, 5.0, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
    b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
}

void Biquad::setLowPass (double sr, double f, double q)
{
    const double w = 2 * kPi * std::clamp (f, 20.0, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
    b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
}

void Biquad::setPeak (double sr, double f, double q, double gainDb)
{
    const double A = std::pow (10.0, gainDb / 40.0), w = 2 * kPi * std::clamp (f, 20.0, sr * 0.45) / sr;
    const double c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al / A;
    b0 = (1 + al * A) / a0; b1 = -2 * c / a0; b2 = (1 - al * A) / a0; a1 = -2 * c / a0; a2 = (1 - al / A) / a0;
}

void Biquad::setLowShelf (double sr, double f, double gainDb)
{
    const double A = std::pow (10.0, gainDb / 40.0), w = 2 * kPi * std::clamp (f, 20.0, sr * 0.45) / sr;
    const double c = std::cos (w), s = std::sin (w), al = s / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * al;
    const double a0 = (A + 1) + (A - 1) * c + sq;
    b0 = A * ((A + 1) - (A - 1) * c + sq) / a0;
    b1 = 2 * A * ((A - 1) - (A + 1) * c) / a0;
    b2 = A * ((A + 1) - (A - 1) * c - sq) / a0;
    a1 = -2 * ((A - 1) + (A + 1) * c) / a0;
    a2 = ((A + 1) + (A - 1) * c - sq) / a0;
}

void Biquad::setBandPass (double sr, double f, double q)
{
    const double w = 2 * kPi * std::clamp (f, 20.0, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
    b0 = al / a0; b1 = 0; b2 = -al / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
}

double Biquad::magnitudeDb (double sr, double f) const
{
    const std::complex<double> z = std::polar (1.0, -2 * kPi * f / sr);
    const auto num = b0 + b1 * z + b2 * z * z;
    const auto den = 1.0 + a1 * z + a2 * z * z;
    return 20.0 * std::log10 (std::max (1e-9, std::abs (num / den)));
}

//==============================================================================
EqSettings eqPresetForRole (Role r)
{
    EqSettings e;
    e.preset = "Role Default";
    switch (r)
    {
        case Role::Bass:    e.hpf = 35;  e.hpfSlope = 24; e.mudFreq = 250; e.mudGain = -1.5f; e.harshFreq = 3000; e.harshGain = 0; e.carveFreq = 900; e.carveGain = -1.5f; e.lpf = 8000; break;
        case Role::Drone:   e.hpf = 40;  e.hpfSlope = 24; e.mudFreq = 300; e.mudGain = -2.0f; e.harshFreq = 3500; e.harshGain = -2; e.carveFreq = 1500; e.carveGain = -1.5f; e.lpf = 10000; break;
        case Role::Rhythm:  e.hpf = 35;  e.hpfSlope = 24; e.mudFreq = 400; e.mudGain = -2.0f; e.harshFreq = 4000; e.harshGain = -2; e.carveFreq = 1200; e.carveGain = 0; e.lpf = 12000; break;
        case Role::Pads:    e.hpf = 120; e.hpfSlope = 24; e.mudFreq = 300; e.mudGain = -2.0f; e.harshFreq = 3500; e.harshGain = -2.5f; e.carveFreq = 1500; e.carveGain = -2.0f; e.lpf = 14000; break;
        case Role::Chords:  e.hpf = 110; e.hpfSlope = 24; e.mudFreq = 300; e.mudGain = -1.5f; e.harshFreq = 3200; e.harshGain = -2.5f; e.carveFreq = 1800; e.carveGain = -1.5f; e.lpf = 15000; break;
        case Role::Melody:  e.hpf = 100; e.hpfSlope = 12; e.mudFreq = 350; e.mudGain = -1.0f; e.harshFreq = 4200; e.harshGain = -2.0f; e.carveFreq = 1500; e.carveGain = 0.0f; e.lpf = 16000; break;
        case Role::Counter: e.hpf = 110; e.hpfSlope = 12; e.mudFreq = 300; e.mudGain = -1.5f; e.harshFreq = 2800; e.harshGain = -2.5f; e.carveFreq = 1500; e.carveGain = -1.5f; e.lpf = 13000; break;
        case Role::Arp:     e.hpf = 120; e.hpfSlope = 24; e.mudFreq = 350; e.mudGain = -1.5f; e.harshFreq = 3500; e.harshGain = -3.0f; e.carveFreq = 1500; e.carveGain = -1.0f; e.lpf = 14000; break;
        default: break;
    }
    return e;
}

std::vector<std::string> eqPresetNames()
{
    return { "Role Default", "Flat (rumble cut only)", "Warm", "Bright Tamed", "Lo-Fi Tape", "Distant", "Up Front" };
}

EqSettings eqPresetByName (const std::string& name, Role r)
{
    EqSettings e = eqPresetForRole (r);
    if (name == "Flat (rumble cut only)") { e.mudGain = 0; e.harshGain = 0; e.carveGain = 0; e.lpf = 20000; e.hpf = (r == Role::Bass || r == Role::Rhythm || r == Role::Drone) ? 30.0f : 80.0f; }
    else if (name == "Warm") { e.harshGain -= 1.5f; e.lpf = std::min (e.lpf, 11000.0f); e.mudGain = std::min (e.mudGain, -0.5f); }
    else if (name == "Bright Tamed") { e.harshGain = -3.5f; e.harshQ = 3.0f; e.lpf = 16000; e.mudGain -= 1.0f; }
    else if (name == "Lo-Fi Tape") { e.hpf = std::max (e.hpf, 150.0f); e.lpf = 7000; e.harshGain = -3.0f; }
    else if (name == "Distant") { e.hpf = std::max (e.hpf, 180.0f); e.lpf = 9000; e.carveGain = -3.0f; e.harshGain = -3.0f; }
    else if (name == "Up Front") { e.carveGain = 0; e.harshGain = -1.5f; e.mudGain = -2.5f; }
    e.preset = name;
    return e;
}

CompSettings compPresetForRole (Role r)
{
    CompSettings c;
    switch (r)
    {
        case Role::Bass:   c.threshold = -20; c.ratio = 4; c.attackMs = 20; c.releaseMs = 80; break;
        case Role::Rhythm: c.threshold = -18; c.ratio = 4; c.attackMs = 25; c.releaseMs = 60; break;
        case Role::Pads:   c.threshold = -22; c.ratio = 3; c.attackMs = 30; c.releaseMs = 100; break;
        case Role::Drone:  c.threshold = -22; c.ratio = 3; c.attackMs = 30; c.releaseMs = 100; break;
        case Role::Arp:    c.threshold = -20; c.ratio = 3; c.attackMs = 10; c.releaseMs = 60; break;
        default:           c.threshold = -20; c.ratio = 3; c.attackMs = 15; c.releaseMs = 80; break;
    }
    return c;
}

double eqResponseDb (const EqSettings& eq, double f, double sr)
{
    if (! eq.on) return 0.0;
    Biquad b;
    double db = 0;
    b.setHighPass (sr, eq.hpf, 0.707); db += b.magnitudeDb (sr, f) * (eq.hpfSlope >= 24 ? 2 : 1);
    b.setPeak (sr, eq.mudFreq, eq.mudQ, eq.mudGain); db += b.magnitudeDb (sr, f);
    b.setPeak (sr, eq.harshFreq, eq.harshQ, eq.harshGain); db += b.magnitudeDb (sr, f);
    b.setPeak (sr, eq.carveFreq, eq.carveQ, eq.carveGain); db += b.magnitudeDb (sr, f);
    b.setLowPass (sr, eq.lpf, 0.707); db += b.magnitudeDb (sr, f);
    return db;
}

//==============================================================================
ChannelStrip::ChannelStrip() { prepare (44100.0, 512); }

void ChannelStrip::prepare (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    reverb.prepare (sr);
    reverb.set (0.86f, 0.4f);
    dlyL.assign ((size_t) (sr * 3.0), 0.0f); dlyR.assign ((size_t) (sr * 3.0), 0.0f);
    echoL.assign ((size_t) (sr * 3.0), 0.0f); echoR.assign ((size_t) (sr * 3.0), 0.0f);
    modL.assign ((size_t) (sr * 0.06), 0.0f); modR.assign ((size_t) (sr * 0.06), 0.0f);
    dirty = true;
    reset();
}

void ChannelStrip::reset()
{
    for (auto* b : { &hpf1, &hpf2, &mud, &harsh, &carve, &lpf }) b->reset();
    reverb.clear();
    std::fill (dlyL.begin(), dlyL.end(), 0.0f); std::fill (dlyR.begin(), dlyR.end(), 0.0f);
    std::fill (echoL.begin(), echoL.end(), 0.0f); std::fill (echoR.begin(), echoR.end(), 0.0f);
    std::fill (modL.begin(), modL.end(), 0.0f); std::fill (modR.begin(), modR.end(), 0.0f);
    compEnv = 0; compGainDb = 0; echoLp = echoLpR = 0;
}

static bool sameEq (const EqSettings& a, const EqSettings& b)
{
    return a.on == b.on && a.hpf == b.hpf && a.hpfSlope == b.hpfSlope && a.mudFreq == b.mudFreq && a.mudGain == b.mudGain && a.mudQ == b.mudQ
        && a.harshFreq == b.harshFreq && a.harshGain == b.harshGain && a.harshQ == b.harshQ && a.carveFreq == b.carveFreq
        && a.carveGain == b.carveGain && a.carveQ == b.carveQ && a.lpf == b.lpf;
}

void ChannelStrip::set (const ChannelSettings& s, float f, float p, double tempo)
{
    if (! sameEq (s.eq, cs.eq)) dirty = true;
    cs = s;
    fader = f; pan = p;
    bpm = tempo > 1 ? tempo : 120.0;
    if (dirty) updateFilters();
}

void ChannelStrip::updateFilters()
{
    const auto& e = cs.eq;
    hpf1.setHighPass (sr, e.hpf, 0.707);
    hpf2.setHighPass (sr, e.hpf, 0.707);
    mud.setPeak (sr, e.mudFreq, e.mudQ, e.mudGain);
    harsh.setPeak (sr, e.harshFreq, e.harshQ, e.harshGain);
    carve.setPeak (sr, e.carveFreq, e.carveQ, e.carveGain);
    lpf.setLowPass (sr, e.lpf, 0.707);
    dirty = false;
}

void ChannelStrip::process (float* L, float* R, int n)
{
    const float trim = dbToGain (cs.trimDb);
    const auto& e = cs.eq;
    const auto& c = cs.comp;
    const auto& fx = cs.fx;
    const float atk = std::exp (-1.0f / (std::max (0.1f, c.attackMs) * 0.001f * (float) sr));
    const float rel = std::exp (-1.0f / (std::max (1.0f, c.releaseMs) * 0.001f * (float) sr));
    const float slope = 1.0f - 1.0f / std::max (1.0f, c.ratio);
    const float knee = 6.0f;
    const size_t dlyLen = (size_t) std::clamp (0.75 * 60.0 / bpm * sr, 1.0, (double) dlyL.size() - 1);
    const size_t echoLen = (size_t) std::clamp (1.5 * 60.0 / bpm * sr, 1.0, (double) echoL.size() - 1);
    const float panL = std::cos ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421356f;
    const float panR = std::sin ((pan + 1.0f) * 0.25f * (float) kPi) * 1.41421356f;
    float peak = 0, rawPeak = 0, grMax = 0;
    double sumSq = 0;

    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];
        rawPeak = std::max (rawPeak, std::max (std::abs (l), std::abs (r)));
        l *= trim; r *= trim;

        if (e.on)
        {
            l = hpf1.process (l, 0); r = hpf1.process (r, 1);
            if (e.hpfSlope >= 24) { l = hpf2.process (l, 0); r = hpf2.process (r, 1); }
            if (e.mudGain != 0) { l = mud.process (l, 0); r = mud.process (r, 1); }
            if (e.harshGain != 0) { l = harsh.process (l, 0); r = harsh.process (r, 1); }
            if (e.carveGain != 0) { l = carve.process (l, 0); r = carve.process (r, 1); }
            if (e.lpf < 19500) { l = lpf.process (l, 0); r = lpf.process (r, 1); }
        }

        if (c.on)
        {
            const float in = std::max (std::abs (l), std::abs (r));
            compEnv = in > compEnv ? atk * compEnv + (1 - atk) * in : rel * compEnv + (1 - rel) * in;
            const float lvl = gainToDb (compEnv);
            const float over = lvl - c.threshold;
            float gr = 0;
            if (over > knee * 0.5f) gr = slope * over;
            else if (over > -knee * 0.5f) gr = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2 * knee);
            grMax = std::max (grMax, gr);
            const float g = dbToGain (-gr + c.makeup);
            l *= g; r *= g;
        }

        // Unison: two slowly drifting detuned copies spread left/right
        if (fx.unison > 0.001f || fx.chorus > 0.001f)
        {
            modL[modIdx] = l; modR[modIdx] = r;
            auto tap = [&] (const std::vector<float>& b, double ms)
            {
                double pos = (double) modIdx - ms * 0.001 * sr;
                while (pos < 0) pos += (double) b.size();
                const size_t i0 = (size_t) pos % b.size(), i1 = (i0 + 1) % b.size();
                const float fr = (float) (pos - std::floor (pos));
                return b[i0] * (1 - fr) + b[i1] * fr;
            };
            const double s1 = std::sin (2 * kPi * lfo1), s2 = std::sin (2 * kPi * lfo2), s3 = std::sin (2 * kPi * lfo3);
            lfo1 += 0.11 / sr; lfo2 += 0.17 / sr; lfo3 += 0.83 / sr;
            lfo1 -= std::floor (lfo1); lfo2 -= std::floor (lfo2); lfo3 -= std::floor (lfo3);
            float ul = 0, ur = 0;
            if (fx.unison > 0.001f)
            {
                const float a = tap (modL, 14.0 + 3.0 * s1), b = tap (modR, 19.0 + 3.0 * s2);
                ul = (a * 0.9f + b * 0.1f) * fx.unison; ur = (b * 0.9f + a * 0.1f) * fx.unison;
            }
            float cl = 0, cr = 0;
            if (fx.chorus > 0.001f)
            {
                cl = tap (modR, 8.0 + 3.5 * s3) * fx.chorus;
                cr = tap (modL, 8.0 - 3.5 * s3) * fx.chorus;
            }
            if (++modIdx >= modL.size()) modIdx = 0;
            const float dry = 1.0f - 0.35f * std::max (fx.unison, fx.chorus);
            l = l * dry + ul * 0.8f + cl * 0.7f;
            r = r * dry + ur * 0.8f + cr * 0.7f;
        }

        // Delay: tempo-synced dotted-8th ping-pong
        if (fx.delay > 0.001f)
        {
            const size_t ri = (dlyIdx + dlyL.size() - dlyLen) % dlyL.size();
            const float dl = dlyL[ri], dR = dlyR[ri];
            dlyL[dlyIdx] = (l + r) * 0.5f + dR * 0.38f;
            dlyR[dlyIdx] = dl * 0.38f;
            if (++dlyIdx >= dlyL.size()) dlyIdx = 0;
            l += dl * fx.delay; r += dR * fx.delay;
        }

        // Echo: darker tape echo, longer (dotted quarter) with filtered repeats
        if (fx.echo > 0.001f)
        {
            const size_t ri = (echoIdx + echoL.size() - echoLen) % echoL.size();
            const float el = echoL[ri], er = echoR[ri];
            echoLp += (el - echoLp) * 0.35f;
            echoLpR += (er - echoLpR) * 0.35f;
            echoL[echoIdx] = l + echoLp * 0.55f;
            echoR[echoIdx] = r + echoLpR * 0.55f;
            if (++echoIdx >= echoL.size()) echoIdx = 0;
            l += echoLp * fx.echo * 0.9f; r += echoLpR * fx.echo * 0.9f;
        }

        if (fx.reverb > 0.001f)
        {
            float wl, wr;
            reverb.process (l, r, wl, wr);
            l = l * (1.0f - 0.35f * fx.reverb) + wl * fx.reverb * 1.6f;
            r = r * (1.0f - 0.35f * fx.reverb) + wr * fx.reverb * 1.6f;
        }

        l *= fader * panL; r *= fader * panR;
        L[i] = l; R[i] = r;
        peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
        sumSq += 0.5 * (l * l + r * r);
    }
    const float rms = n > 0 ? (float) std::sqrt (sumSq / n) : 0.0f;
    meter.peak = peak;
    meter.rms = rms;
    meter.gainReductionDb = grMax;
    if (peak > meter.maxPeak) meter.maxPeak = peak;
    if (rawPeak > meter.maxRawPeak) meter.maxRawPeak = rawPeak;
}

//==============================================================================
void MasterBus::prepare (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    laLen = std::max (8, (int) (sr * 0.0015));
    laL.assign ((size_t) laLen, 0.0f); laR.assign ((size_t) laLen, 0.0f); peakWin.assign ((size_t) laLen, 0.0f);
    lowSense.setLowPass (sr, 150.0, 0.707);
    harshSense.setBandPass (sr, 3900.0, 0.9);
    reset();
}

void MasterBus::reset()
{
    for (auto* b : { &lowSense, &harshSense, &lowShelf, &harshBell }) b->reset();
    std::fill (laL.begin(), laL.end(), 0.0f); std::fill (laR.begin(), laR.end(), 0.0f); std::fill (peakWin.begin(), peakWin.end(), 0.0f);
    lowEnv = harshEnv = 0; limGain = 1.0f; laIdx = 0; lastLowDb = lastHarshDb = 0;
    lowShelf.setLowShelf (sr, 150.0, 0.0);
    harshBell.setPeak (sr, 4000.0, 1.2, 0.0);
}

void MasterBus::process (float* L, float* R, int n)
{
    const float trim = dbToGain (ms.trimDb);
    const float inGain = dbToGain (ms.limiterGainDb);
    const float ceiling = dbToGain (std::min (-0.1f, ms.ceilingDb));
    const float envA = std::exp (-1.0f / (0.010f * (float) sr)), envR = std::exp (-1.0f / (0.120f * (float) sr));
    const float limRel = std::exp (-1.0f / (0.080f * (float) sr));
    float peak = 0, prePeak = 0, minLim = 1.0f, lowMax = 0, harshMax = 0;
    double sumSq = 0;
    for (int i = 0; i < n; ++i)
    {
        float l = L[i] * trim, r = R[i] * trim;
        prePeak = std::max (prePeak, std::max (std::abs (l), std::abs (r)));

        if (ms.dynEq)
        {
            const float m = 0.5f * (l + r);
            const float lo = std::abs (lowSense.process (m, 0));
            const float hi = std::abs (harshSense.process (m, 0));
            lowEnv = lo > lowEnv ? envA * lowEnv + (1 - envA) * lo : envR * lowEnv + (1 - envR) * lo;
            harshEnv = hi > harshEnv ? envA * harshEnv + (1 - envA) * hi : envR * harshEnv + (1 - envR) * hi;
            if (++coefCounter >= 32)
            {
                coefCounter = 0;
                const float lowDb = -std::clamp ((gainToDb (lowEnv) + 18.0f) * 0.5f, 0.0f, ms.lowMaxDb);
                const float harshDb = -std::clamp ((gainToDb (harshEnv) + 26.0f) * 0.6f, 0.0f, ms.harshMaxDb);
                if (std::abs (lowDb - lastLowDb) > 0.05f) { lowShelf.setLowShelf (sr, 150.0, lowDb); lastLowDb = lowDb; }
                if (std::abs (harshDb - lastHarshDb) > 0.05f) { harshBell.setPeak (sr, 4000.0, 1.2, harshDb); lastHarshDb = harshDb; }
            }
            l = lowShelf.process (l, 0); r = lowShelf.process (r, 1);
            l = harshBell.process (l, 0); r = harshBell.process (r, 1);
            lowMax = std::min (lowMax, lastLowDb);
            harshMax = std::min (harshMax, lastHarshDb);
        }

        l *= inGain; r *= inGain;
        // look-ahead brickwall limiter
        laL[laIdx] = l; laR[laIdx] = r;
        peakWin[laIdx] = std::max (std::abs (l), std::abs (r));
        float winPeak = 0;
        for (float p : peakWin) winPeak = std::max (winPeak, p);
        const float target = winPeak > ceiling ? ceiling / winPeak : 1.0f;
        limGain = target < limGain ? target : limRel * limGain + (1 - limRel) * target;
        const size_t outIdx = (laIdx + 1) % (size_t) laLen;
        float ol = laL[outIdx] * limGain, orr = laR[outIdx] * limGain;
        ol = std::clamp (ol, -ceiling, ceiling);
        orr = std::clamp (orr, -ceiling, ceiling);
        laIdx = outIdx;
        minLim = std::min (minLim, limGain);
        L[i] = ol; R[i] = orr;
        peak = std::max (peak, std::max (std::abs (ol), std::abs (orr)));
        sumSq += 0.5 * (ol * ol + orr * orr);
    }
    meter.peak = peak;
    meter.rms = n > 0 ? (float) std::sqrt (sumSq / n) : 0.0f;
    if (peak > meter.maxPeak) meter.maxPeak = peak;
    if (prePeak > maxPreLimiterPeak) maxPreLimiterPeak = prePeak;
    limiterReductionDb = -gainToDb (minLim);
    lowReductionDb = -lowMax;
    harshReductionDb = -harshMax;
}
} // namespace dr
