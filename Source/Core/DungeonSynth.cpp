#include "DungeonSynth.h"
#include <cmath>
#include <algorithm>

namespace dr
{
static constexpr double twoPi = 6.283185307179586;

const char* waveName (Wave w)
{
    static const char* n[] = { "Sine", "Triangle", "Saw", "Pulse", "Choir", "Organ", "Bell", "Noise" };
    return n[std::clamp ((int) w, 0, (int) Wave::Count - 1)];
}

//==============================================================================
void Freeverb::prepare (double sr)
{
    static const int combT[] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    static const int apT[] = { 556, 441, 341, 225 };
    const double s = sr / 44100.0;
    for (int i = 0; i < 8; ++i)
    {
        cl[(size_t) i].buf.assign ((size_t) std::max (1.0, combT[i] * s), 0.0f);
        cr[(size_t) i].buf.assign ((size_t) std::max (1.0, (combT[i] + 23) * s), 0.0f);
    }
    for (int i = 0; i < 4; ++i)
    {
        al[(size_t) i].buf.assign ((size_t) std::max (1.0, apT[i] * s), 0.0f);
        ar[(size_t) i].buf.assign ((size_t) std::max (1.0, (apT[i] + 23) * s), 0.0f);
    }
    clear();
}

void Freeverb::clear()
{
    for (auto* arr : { &cl, &cr }) for (auto& c : *arr) { std::fill (c.buf.begin(), c.buf.end(), 0.0f); c.store = 0; c.idx = 0; }
    for (auto* arr : { &al, &ar }) for (auto& a : *arr) { std::fill (a.buf.begin(), a.buf.end(), 0.0f); a.idx = 0; }
}

void Freeverb::set (float size, float d)
{
    feedback = 0.7f + std::clamp (size, 0.0f, 1.0f) * 0.285f;
    damp = std::clamp (d, 0.0f, 1.0f) * 0.4f;
}

void Freeverb::process (float inL, float inR, float& outL, float& outR)
{
    const float in = (inL + inR) * 0.015f;
    float l = 0, r = 0;
    for (auto& c : cl)
    {
        float o = c.buf[c.idx];
        c.store = o * (1 - damp) + c.store * damp;
        c.buf[c.idx] = in + c.store * feedback;
        if (++c.idx >= c.buf.size()) c.idx = 0;
        l += o;
    }
    for (auto& c : cr)
    {
        float o = c.buf[c.idx];
        c.store = o * (1 - damp) + c.store * damp;
        c.buf[c.idx] = in + c.store * feedback;
        if (++c.idx >= c.buf.size()) c.idx = 0;
        r += o;
    }
    for (auto& a : al)
    {
        float b = a.buf[a.idx];
        float o = -l + b;
        a.buf[a.idx] = l + b * 0.5f;
        if (++a.idx >= a.buf.size()) a.idx = 0;
        l = o;
    }
    for (auto& a : ar)
    {
        float b = a.buf[a.idx];
        float o = -r + b;
        a.buf[a.idx] = r + b * 0.5f;
        if (++a.idx >= a.buf.size()) a.idx = 0;
        r = o;
    }
    outL = l; outR = r;
}

//==============================================================================
float DungeonSynth::Env::tick (float a, float d, float s, float r, float /*sr*/)
{
    switch (st)
    {
        case Attack:
            v += a;
            if (v >= 1.0f) { v = 1.0f; st = Decay; }
            break;
        case Decay:
            v = s + (v - s) * d;
            if (std::abs (v - s) < 1.0e-4f) { v = s; st = Sustain; }
            break;
        case Sustain: v = s; break;
        case Release:
            v *= r;
            if (v < 1.0e-4f) { v = 0; st = Idle; }
            break;
        default: v = 0; break;
    }
    return v;
}

DungeonSynth::DungeonSynth() { prepare (44100.0); }

void DungeonSynth::prepare (double sampleRate)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    chorusL.assign ((size_t) (sr * 0.05), 0.0f);
    chorusR.assign ((size_t) (sr * 0.05), 0.0f);
    dlyL.assign ((size_t) (sr * 4.0), 0.0f);
    dlyR.assign ((size_t) (sr * 4.0), 0.0f);
    chorusIdx = dlyIdx = 0;
    reverb.prepare (sr);
    reverb.set (p.reverbSize, p.reverbDamp);
    for (auto& v : voices) v = Voice();
    updateCoefs();
}

void DungeonSynth::setPatch (const SynthPatch& np)
{
    p = np;
    p.unison = std::clamp (p.unison, 1, 4);
    reverb.set (p.reverbSize, p.reverbDamp);
    updateCoefs();
}

void DungeonSynth::updateCoefs()
{
    const float fs = (float) sr;
    auto ex = [fs] (float t) { return std::exp (std::log (0.001f) / (std::max (0.005f, t) * fs)); };
    c.a = 1.0f / (std::max (0.001f, p.aA) * fs);
    c.ad = ex (p.aD); c.ar = ex (p.aR);
    c.fa = 1.0f / (std::max (0.001f, p.fA) * fs);
    c.fd = ex (p.fD); c.fr = ex (p.fR);
    c.pd = std::exp (-1.0f / (std::max (0.002f, p.pitchDecay) * fs));
    c.gl = p.glide > 0.001f ? 1.0f - std::exp (-1.0f / (p.glide * fs)) : 1.0f;
    const int n = std::clamp (p.unison, 1, 4);
    for (int u = 0; u < 4; ++u)
    {
        const double off = n > 1 ? (u - (n - 1) * 0.5) / ((n - 1) * 0.5) : 0.0;
        c.det[u] = std::pow (2.0, off * p.spread / 1200.0);
    }
    c.ratio2 = std::pow (2.0, (p.semi2 + p.cents2 / 100.0) / 12.0);
    static const float fr3[5][3] = { { 800, 1150, 2900 }, { 450, 800, 2830 }, { 325, 700, 2700 }, { 400, 1600, 2700 }, { 350, 1700, 2700 } };
    const int vw = std::clamp (p.vowel, 0, 4);
    for (int i = 0; i < 3; ++i)
        c.formantG[i] = (float) std::tan (3.14159265 * std::min (fr3[vw][i], fs * 0.45f) / sr);
}

float DungeonSynth::frand()
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (float) ((rng & 0xffffff) / (double) 0x7fffff) - 1.0f;
}

void DungeonSynth::noteOn (int note, int velocity)
{
    if (velocity <= 0) { noteOff (note); return; }
    Voice* target = nullptr;
    for (auto& v : voices) if (! v.active) { target = &v; break; }
    if (target == nullptr)
    {
        // steal the oldest released voice, else the oldest voice
        uint32_t best = UINT32_MAX;
        for (auto& v : voices) if (! v.held && v.age < best) { best = v.age; target = &v; }
        if (target == nullptr)
            for (auto& v : voices) if (v.age < best) { best = v.age; target = &v; }
    }
    auto& v = *target;
    const float prevFreq = v.active ? v.freq : -1.0f;
    const bool wasActive = v.active;
    v.active = true; v.held = true; v.note = note; v.age = ++ageCounter;
    const float vn = std::clamp (velocity / 127.0f, 0.0f, 1.0f);
    v.vel = 0.25f + 0.75f * vn * vn;
    v.targetFreq = 440.0f * std::pow (2.0f, (note - 69) / 12.0f);
    v.freq = (p.glide > 0.001f && prevFreq > 0) ? prevFreq : v.targetFreq;
    if (! wasActive)
    {
        for (auto& ph : v.ph) ph = (frand() + 1.0) * 0.5;
        v.fmPh = 0; v.bellPh = 0;
        v.f1.reset(); v.f2.reset();
        for (auto& f : v.formant) f.reset();
        v.amp.v = 0; v.flt.v = 0;
    }
    v.pitchEnvV = p.pitchEnv;
    v.amp.on(); v.flt.on();
    silentSamples = 0;
}

void DungeonSynth::noteOff (int note)
{
    for (auto& v : voices)
        if (v.active && v.held && v.note == note) { v.held = false; v.amp.off(); v.flt.off(); }
}

void DungeonSynth::allNotesOff (bool hard)
{
    for (auto& v : voices)
    {
        v.held = false; v.amp.off(); v.flt.off();
        if (hard) { v.active = false; v.amp.st = Env::Idle; v.amp.v = 0; }
    }
    if (hard)
    {
        silentSamples = (int) sr * 2;
        std::fill (chorusL.begin(), chorusL.end(), 0.0f);
        std::fill (chorusR.begin(), chorusR.end(), 0.0f);
        std::fill (dlyL.begin(), dlyL.end(), 0.0f);
        std::fill (dlyR.begin(), dlyR.end(), 0.0f);
        reverb.clear();
    }
}

static inline float polyblep (double t, double dt)
{
    if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
    return 0.0f;
}

float DungeonSynth::osc (int wave, double& phase, double inc, float pw, Voice& v, double fmMod)
{
    double ph = phase + fmMod;
    ph -= std::floor (ph);
    float out = 0;
    switch ((Wave) wave)
    {
        case Wave::Sine: out = (float) std::sin (twoPi * ph); break;
        case Wave::Triangle: out = (float) (ph < 0.5 ? 4.0 * ph - 1.0 : 3.0 - 4.0 * ph); break;
        case Wave::Saw:
        case Wave::Choir:
            out = (float) (2.0 * ph - 1.0) - polyblep (ph, inc); break;
        case Wave::Pulse:
        {
            out = ph < pw ? 1.0f : -1.0f;
            out += polyblep (ph, inc);
            double t2 = ph + 1.0 - pw; t2 -= std::floor (t2);
            out -= polyblep (t2, inc);
            break;
        }
        case Wave::Organ:
        {
            static const float w[] = { 1.0f, 0.7f, 0.35f, 0.5f, 0.2f, 0.25f };
            static const int h[] = { 1, 2, 3, 4, 6, 8 };
            for (int i = 0; i < 6; ++i) out += w[i] * (float) std::sin (twoPi * ph * h[i]);
            out *= 0.33f;
            break;
        }
        case Wave::Bell:
            out = (float) std::sin (twoPi * ph + 2.4 * std::sin (twoPi * v.bellPh)); break;
        case Wave::Noise: out = frand(); break;
        default: break;
    }
    phase += inc;
    phase -= std::floor (phase);
    return out;
}

void DungeonSynth::voiceTick (Voice& v, float& outL, float& outR, float lfo)
{
    const float env = v.amp.tick (c.a, c.ad, p.aS, c.ar, (float) sr);
    const float fenv = v.flt.tick (c.fa, c.fd, p.fS, c.fr, (float) sr);
    if (v.amp.st == Env::Idle) { v.active = false; return; }

    if (p.glide > 0.001f)
        v.freq += (v.targetFreq - v.freq) * c.gl;
    else
        v.freq = v.targetFreq;

    v.pitchEnvV *= c.pd;
    const float wowCents = p.wow * (9.0f * (float) std::sin (twoPi * wowPh) + 2.5f * (float) std::sin (twoPi * flutterPh));
    const float cents = lfo * p.lfoPitch + wowCents;
    const double f = v.freq * std::pow (2.0, cents / 1200.0 + v.pitchEnvV / 12.0);

    double fm = 0;
    if (p.fmIndex > 0.0001f)
    {
        v.fmPh += f * p.fmRatio / sr; v.fmPh -= std::floor (v.fmPh);
        fm = p.fmIndex * 0.25 * std::sin (twoPi * v.fmPh);
    }
    v.bellPh += f * 3.5 / sr; v.bellPh -= std::floor (v.bellPh);

    const float pw = std::clamp (p.pulseWidth + p.pwm * 0.4f * lfo, 0.05f, 0.95f);
    const int n = p.unison;
    float s1 = 0, s2 = 0;
    const double f2base = f * c.ratio2;
    for (int u = 0; u < n; ++u)
    {
        const double det = c.det[u];
        const double inc1 = f * det / sr, inc2 = f2base * det / sr;
        s1 += osc (p.wave1, v.ph[(size_t) u], inc1, pw, v, fm);
        if (p.mix2 > 0.0001f)
            s2 += osc (p.wave2, v.ph[(size_t) (4 + u)], inc2, pw, v, 0.0);
    }
    const float norm = 1.0f / std::sqrt ((float) n);
    float x = (s1 * (1.0f - 0.5f * p.mix2) + s2 * p.mix2) * norm;
    if (p.noise > 0) x += frand() * p.noise;

    if (p.wave1 == (int) Wave::Choir || p.wave2 == (int) Wave::Choir)
    {
                static const float gn[3] = { 1.0f, 0.6f, 0.25f };
        float y = 0;
        for (int i = 0; i < 3; ++i)
        {
            float lp, bp, hp;
            v.formant[(size_t) i].process (x, c.formantG[i], 0.18f, lp, bp, hp);
            y += bp * gn[i];
        }
        x = y * 1.6f;
    }

    float fc = p.cutoff * std::pow (2.0f, p.filterEnv * fenv + p.lfoCutoff * lfo + p.keytrack * (v.note - 60) / 12.0f);
    fc = std::clamp (fc, 20.0f, (float) sr * 0.45f);
    const float g = (float) std::tan (3.14159265 * fc / sr);
    const float k = 2.0f - 1.95f * std::clamp (p.resonance, 0.0f, 1.0f);
    float lp, bp, hp;
    v.f1.process (x, g, k, lp, bp, hp);
    float y = p.filterType == 2 ? bp : p.filterType == 3 ? hp : lp;
    if (p.filterType == 1) { v.f2.process (y, g, k, lp, bp, hp); y = lp; }
    if (p.drive > 0) y = std::tanh (y * (1.0f + p.drive * 4.0f)) / (1.0f + p.drive);

    y *= env * v.vel * (1.0f + p.lfoAmp * 0.5f * (lfo - 1.0f));
    const float pan = std::clamp ((v.note - 60) / 48.0f, -0.6f, 0.6f);
    outL += y * (1.0f - pan) * 0.5f;
    outR += y * (1.0f + pan) * 0.5f;
}

void DungeonSynth::render (float* L, float* R, int n)
{
    const double lfoInc = p.lfoRate / sr;
    const double chorusInc = 0.27 / sr;
    const size_t dlySamples = (size_t) std::clamp (p.delayBeats * 60.0 / tempo * sr, 1.0, (double) dlyL.size() - 1);
    const float hissAmt = p.hiss * 0.03f;
    const bool crush = p.crushBits < 15.5f || p.crushRate > 1.01f;
    const float q = std::pow (2.0f, std::clamp (p.crushBits, 2.0f, 16.0f) - 1.0f);

    for (int i = 0; i < n; ++i)
    {
        const float lfo = (float) std::sin (twoPi * lfoPh);
        lfoPh += lfoInc; lfoPh -= std::floor (lfoPh);
        wowPh += 0.55 / sr; wowPh -= std::floor (wowPh);
        flutterPh += 6.3 / sr; flutterPh -= std::floor (flutterPh);

        float l = 0, r = 0;
        bool any = false;
        for (auto& v : voices)
            if (v.active) { voiceTick (v, l, r, lfo); any = true; }

        if (crush)
        {
            crushCount += 1.0f;
            if (crushCount >= p.crushRate) { crushCount -= p.crushRate; crushHoldL = std::round (l * q) / q; crushHoldR = std::round (r * q) / q; }
            l = crushHoldL; r = crushHoldR;
        }

        // chorus
        if (p.chorus > 0.001f)
        {
            chorusL[chorusIdx] = l; chorusR[chorusIdx] = r;
            const double m = std::sin (twoPi * chorusPh);
            chorusPh += chorusInc; chorusPh -= std::floor (chorusPh);
            auto tap = [&] (std::vector<float>& b, double ms)
            {
                const double d = ms * 0.001 * sr;
                double pos = (double) chorusIdx - d;
                while (pos < 0) pos += (double) b.size();
                const size_t i0 = (size_t) pos % b.size();
                const size_t i1 = (i0 + 1) % b.size();
                const float fr = (float) (pos - std::floor (pos));
                return b[i0] * (1 - fr) + b[i1] * fr;
            };
            const float cl = tap (chorusL, 9.0 + 4.0 * m), cr = tap (chorusR, 9.0 - 4.0 * m);
            if (++chorusIdx >= chorusL.size()) chorusIdx = 0;
            l = l * (1.0f - 0.4f * p.chorus) + cr * 0.7f * p.chorus;
            r = r * (1.0f - 0.4f * p.chorus) + cl * 0.7f * p.chorus;
        }

        // ping-pong delay
        if (p.delayMix > 0.001f)
        {
            size_t ri = (dlyIdx + dlyL.size() - dlySamples) % dlyL.size();
            const float dl = dlyL[ri], dR = dlyR[ri];
            dlyL[dlyIdx] = (l + r) * 0.5f + dR * p.delayFeedback;
            dlyR[dlyIdx] = dl * p.delayFeedback;
            if (++dlyIdx >= dlyL.size()) dlyIdx = 0;
            l += dl * p.delayMix; r += dR * p.delayMix;
        }

        if (p.reverbMix > 0.001f)
        {
            float wl, wr;
            reverb.process (l, r, wl, wr);
            l = l * (1.0f - 0.5f * p.reverbMix) + wl * p.reverbMix * 1.4f;
            r = r * (1.0f - 0.5f * p.reverbMix) + wr * p.reverbMix * 1.4f;
        }

        if (hissAmt > 0 && (any || silentSamples < (int) sr))
        {
            hissLp += (frand() - hissLp) * 0.35f;
            l += hissLp * hissAmt; r += (hissLp * 0.7f + frand() * 0.3f) * hissAmt;
        }

        const float mid = (l + r) * 0.5f, side = (l - r) * 0.5f * p.width;
        l = mid + side; r = mid - side;
        L[i] = std::tanh (l * p.gain * 1.6f);
        R[i] = std::tanh (r * p.gain * 1.6f);

        if (! any && std::abs (L[i]) < 1.0e-4f && std::abs (R[i]) < 1.0e-4f) ++silentSamples;
        else if (any) silentSamples = 0;
    }
}

bool DungeonSynth::isSilent() const
{
    for (auto& v : voices) if (v.active) return false;
    return silentSamples > (int) (sr * 0.5);
}
} // namespace dr
