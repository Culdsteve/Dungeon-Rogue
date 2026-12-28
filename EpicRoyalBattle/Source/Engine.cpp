#include "Engine.h"
#include "BinaryData.h"
#include <cmath>

namespace erb
{
#include "SoundDefs.inc"

const char* const partNames[numParts] = { "Trumpet", "Brass", "Strings", "Low brass & bass", "Timpani & drums" };

const std::vector<SoundDef>& sounds()
{
    static std::vector<SoundDef> v (std::begin (SOUND_DEFS), std::end (SOUND_DEFS));
    return v;
}
std::vector<int> soundsForPart (int part)
{
    std::vector<int> own, rest;
    for (int i = 0; i < (int) sounds().size(); ++i) (sounds()[(size_t) i].part == part ? own : rest).push_back (i);
    own.insert (own.end(), rest.begin(), rest.end());
    return own;
}
int defaultSound (int part)
{
    static const char* defs[] = { "Royal Trumpet", "French Horns", "Battle Strings", "Tuba", "Concert Timpani" };
    for (int i = 0; i < (int) sounds().size(); ++i) if (juce::String (sounds()[(size_t) i].name) == defs[part]) return i;
    return 0;
}

// ---------------------------------------------------------------- samples
SampleBank& SampleBank::get() { static SampleBank b; return b; }
SampleBank::SampleBank() { formats.registerBasicFormats(); for (auto& f : fast) f.store (nullptr); }

const SampleBank::Sample* SampleBank::Instrument::find (int midi, int& anchor) const
{
    static const int ds[] = { 0, 1, -1, 2, -2, 3, -3, 4, -4, 5, -5, 6, -6, 7, -7, 8, -8, 9, -9, 10, -10, 11, -11, 12, -12 };
    const int base = (int) std::round (midi / 3.0) * 3;
    for (int d : ds) { auto it = notes.find (base + d); if (it != notes.end()) { anchor = it->first; return &it->second; } }
    if (notes.empty()) return nullptr;
    auto it = notes.lower_bound (midi); if (it == notes.end()) --it;
    anchor = it->first; return &it->second;
}

const SampleBank::Instrument* SampleBank::loaded (int gm) const { return gm >= 0 && gm < 128 ? fast[(size_t) gm].load() : nullptr; }

const SampleBank::Instrument* SampleBank::load (int gm)
{
    if (gm < 0 || gm >= 128) return nullptr;
    if (auto* p = fast[(size_t) gm].load()) return p;
    std::lock_guard<std::mutex> g (lock);
    if (auto* p = fast[(size_t) gm].load()) return p;
    auto ins = std::make_unique<Instrument>();
    const juce::String prefix = "s" + juce::String (gm) + "_";
    bool sustained = true;
    for (auto& s : sounds()) if (s.gm == gm && s.kind == 'p') sustained = false;
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String nm (BinaryData::namedResourceList[i]);
        if (! nm.startsWith (prefix)) continue;
        const int midi = nm.fromFirstOccurrenceOf ("_", false, false).upToFirstOccurrenceOf ("_", false, false).getIntValue();
        int size = 0; const char* data = BinaryData::getNamedResource (nm.toRawUTF8(), size);
        if (data == nullptr || size <= 0) continue;
        std::unique_ptr<juce::AudioFormatReader> rd (formats.createReaderFor (std::make_unique<juce::MemoryInputStream> (data, (size_t) size, false)));
        if (rd == nullptr) continue;
        const int maxLen = (int) (rd->sampleRate * 4.0);             // a note is held by looping, so 4 s is plenty
        const int n = (int) juce::jmin<juce::int64> (rd->lengthInSamples, maxLen);
        juce::AudioBuffer<float> tmp ((int) juce::jmax (1u, rd->numChannels), n);
        rd->read (&tmp, 0, n, 0, true, true);
        Sample s; s.rate = rd->sampleRate; s.data.setSize (1, n);
        auto* o = s.data.getWritePointer (0);
        for (int k = 0; k < n; ++k) { float x = 0; for (int c = 0; c < tmp.getNumChannels(); ++c) x += tmp.getSample (c, k); o[k] = x / (float) tmp.getNumChannels(); }
        if (n > 2048)
        {
            const int F = juce::jmin (n / 20, (int) (s.rate * 0.03));                   // fade the end: no click if a note runs out
            for (int k = 0; k < F; ++k) o[n - 1 - k] *= (float) k / (float) F;
        }
        if (sustained)
        {   // a long note holds by looping the middle of the recording; the loop's end is crossfaded into its start
            const int A = (int) (n * 0.4), B = (int) (n * 0.85), X = juce::jmin ((int) (s.rate * 0.25), A, (B - A) / 2);
            for (int k = 0; k < X; ++k) { const float w = (float) k / (float) X, a = std::sqrt (1 - w), b = std::sqrt (w);
                o[B - X + k] = o[B - X + k] * a + o[A - X + k] * b; }
            s.loopA = A; s.loopB = B;
        }
        ins->notes[midi] = std::move (s);
    }
    auto* raw = ins.get(); insts[gm] = std::move (ins); fast[(size_t) gm].store (raw);
    return raw;
}

// ---------------------------------------------------------------- filters
void Biquad::set (const char* type, double f, double q, double rate, double gainDb)
{
    f = juce::jlimit (10.0, rate * 0.45, f);
    const double w = 2 * juce::MathConstants<double>::pi * f / rate, cw = std::cos (w), sw = std::sin (w), al = sw / (2 * q), A = std::pow (10.0, gainDb / 40);
    double B0, B1, B2, A0, A1, A2;
    const juce::String t (type);
    if (t == "lp") { B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = (1 - cw) / 2; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; }
    else if (t == "hp") { B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = (1 + cw) / 2; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; }
    else if (t == "bp") { B0 = al; B1 = 0; B2 = -al; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; }
    else { B0 = 1 + al * A; B1 = -2 * cw; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * cw; A2 = 1 - al / A; }   // peaking
    b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
}

// ---------------------------------------------------------------- engine
Engine::Engine()
{
    for (int k = 0; k < numParts; ++k) mix[(size_t) k].sound = defaultSound (k);
    voices.resize (160);
}

void Engine::prepare (double rate, int maxBlock)
{
    sr = rate; maxBlockSize = juce::jmax (64, maxBlock);
    dry.setSize (2, maxBlockSize); wet.setSize (2, maxBlockSize);
    reverb.setSampleRate (sr);
    juce::Reverb::Parameters p; p.roomSize = 0.84f; p.damping = 0.45f; p.wetLevel = 1.0f; p.dryLevel = 0.0f; p.width = 1.0f; reverb.setParameters (p);
    for (int c = 0; c < 2; ++c) { rvHp[c].set ("hp", 140, 0.7, sr); rvLp[c].set ("lp", 3600, 0.7, sr); dlLp[c].set ("lp", 2400, 0.7, sr); dlHp[c].set ("hp", 200, 0.7, sr);
        dlBuf[c].assign ((size_t) (sr * 4) + 8, 0.0f); }
    reset();
    setMix (mix);
}

void Engine::setSong (std::shared_ptr<const Song> s, const Settings& st)
{
    const juce::SpinLock::ScopedLockType sl (songLock);
    song = std::move (s); settings = st; nextNote = 0; lastBeat = -1;
}

void Engine::setMix (const std::array<PartMix, numParts>& m)
{
    const juce::SpinLock::ScopedLockType sl (songLock);
    mix = m;
    static const float pans[] = { 0.06f, -0.3f, 0.32f, 0.0f, -0.08f }, sends[] = { 1, 1, 1, 0.6f, 1 };
    static const float trims[] = { 0.0f, 0.2f, -3.8f, 4.4f, 0.0f };   // dB: the same balance as the web app (measured)
    for (int k = 0; k < numParts; ++k)
    {
        const float g = mix[(size_t) k].on ? juce::Decibels::decibelsToGain (mix[(size_t) k].levelDb + trims[k]) : 0.0f;
        const float a = (pans[k] + 1) * juce::MathConstants<float>::pi / 4;
        partGain[(size_t) k] = g; partPanL[(size_t) k] = std::cos (a); partPanR[(size_t) k] = std::sin (a); partSend[(size_t) k] = sends[k] * g;
        const int idx = juce::jlimit (0, (int) sounds().size() - 1, mix[(size_t) k].sound);
        inst[(size_t) k] = SampleBank::get().loaded (sounds()[(size_t) idx].gm);
    }
}
std::array<PartMix, numParts> Engine::getMix() const { return mix; }

void Engine::loadSounds()
{
    for (int k = 0; k < numParts; ++k) SampleBank::get().load (sounds()[(size_t) juce::jlimit (0, (int) sounds().size() - 1, mix[(size_t) k].sound)].gm);
    setMix (mix);
}

double Engine::songBeats() const { return song ? song->total : 0.0; }

void Engine::reset (bool hard)
{
    for (auto& v : voices) v.active = false;
    nextNote = 0; lastBeat = -1;
    if (hard) { reverb.reset(); for (auto& b : dlBuf) std::fill (b.begin(), b.end(), 0.0f); compEnv = limEnv = 0; }
}

void Engine::allNotesOff (juce::MidiBuffer* midiOut, int off)
{
    if (midiOut) { for (auto& o : offs) midiOut->addEvent (juce::MidiMessage::noteOff (o.ch, o.pitch), off); }
    offs.clear();
    for (auto& v : voices) if (v.active && v.holdEnd > v.t) v.holdEnd = (float) v.t;   // release everything
}

void Engine::startNote (const NoteEv& n, int offset, double spb)
{
    // a free voice (or the oldest)
    Voice* v = nullptr; int oldest = 1 << 30;
    for (auto& x : voices) if (! x.active) { v = &x; break; }
    if (v == nullptr) for (auto& x : voices) if (x.age < oldest) { oldest = x.age; v = &x; }
    *v = Voice(); v->active = true; v->part = n.k; v->age = ++ageCounter; v->startDelay = offset; v->dur = n.d * spb; v->t = 0;
    v->panL = partPanL[(size_t) n.k]; v->panR = partPanR[(size_t) n.k];
    if (n.dr)
    {
        v->dr = n.dr; v->roll = n.rl; v->vel = n.v / 127.0f * 0.22f * 1.6f; v->send = n.dr == 'c' ? 0.35f : 0.5f;
        if (n.dr == 'c') { v->lp.set ("hp", 4200, 0.7, sr); v->f2.set ("pk", 7500, 1.2, sr, 5); }
        else { v->lp.set ("bp", 2600, 0.7, sr); v->f2.set ("hp", 700, 0.7, sr); }
        return;
    }
    const int idx = juce::jlimit (0, (int) sounds().size() - 1, mix[(size_t) n.k].sound);
    const SoundDef& P = sounds()[(size_t) idx]; v->def = &P;
    const auto* I = inst[(size_t) n.k];
    if (I == nullptr) { v->active = false; return; }
    int midi = n.p + 12 * P.oct; if (midi > 100) midi -= 12; if (midi < 26) midi += 12;
    int anchor = midi; v->smp = I->find (midi, anchor);
    if (v->smp == nullptr) { v->active = false; return; }
    v->baseRate = std::pow (2.0, (midi - anchor) / 12.0) * v->smp->rate / sr;
    const double f = 440 * std::pow (2.0, (midi - 69) / 12.0);
    v->wind = P.kind == 'w'; v->plk = P.kind == 'p'; v->sus = ! v->plk; v->swell = n.sw && v->sus && ! v->wind;
    const float vel = n.v / 127.0f;
    v->vel = vel * 0.22f * P.gain;
    const double kt = std::min (1.35, std::pow (f / 262, 0.2)) * (f > 600 ? std::pow (600 / f, 0.35) : 1.0);
    const double velB = v->wind ? 0.75 + 0.5 * vel : 1.0;
    v->lp.set ("lp", std::min (9000.0, std::max (3200.0, P.cutoff * 2.4) * kt * velB), 0.7, sr);
    v->loops = v->sus && v->smp->loopB > v->smp->loopA + 64 && (v->smp->data.getNumSamples() / sr / v->baseRate) < v->dur + 0.4;
    v->holdEnd = (float) std::max (v->dur, 0.02);
    if (v->wind) v->relTau = std::min (P.release, 0.5f) / 4;
    else if (v->sus) v->relTau = std::min (P.release, 0.8f) / 4;
    else { v->relTau = std::min (P.release, 2.5f) / 3; v->holdEnd += std::min (P.release, 2.5f) * 0.3f; }
    v->relTau = std::max (v->relTau, 0.01f);
    v->att = v->wind ? 0.012f : v->sus ? (float) std::min (0.12, std::max (0.01, P.attack * 0.5)) : 0.003f;
    if (v->wind && ! n.o) { if (n.leg) { v->scoopC = (float) juce::jlimit (-80, 80, (n.leg - n.p) * 40); v->scoopT = 0.03f; }
                            else { v->scoopC = -P.scoop * (0.6f + 0.4f * vel); v->scoopT = 0.07f; } }
    v->vibDepth = P.vibCents; v->vibRate = P.vibRate;
    if (P.tremDepth > 0) { v->trem = P.tremDepth; v->tremRate = P.tremRate; } else if (n.tr) { v->trem = 0.45f; v->tremRate = 10.5f; }
    v->send = P.reverb;
}

void Engine::renderVoices (int num)
{
    const float isr = (float) (1.0 / sr);
    for (auto& v : voices)
    {
        if (! v.active) continue;
        float* dL = dry.getWritePointer (0); float* dR = dry.getWritePointer (1);
        float* wL = wet.getWritePointer (0); float* wR = wet.getWritePointer (1);
        int i = 0;
        if (v.startDelay >= num) { v.startDelay -= num; continue; }
        i = v.startDelay; v.startDelay = 0;
        const float pg = partGain[(size_t) v.part], ps = partSend[(size_t) v.part] * v.send;
        if (v.dr)
        {
            for (; i < num; ++i)
            {
                const float t = (float) v.t; float y;
                const float nz = noise.nextFloat() * 2 - 1;
                if (v.dr == 'c')
                {
                    const float e = t < 0.004f ? t / 0.004f * 0.55f : t < 0.2f ? 0.2f + 0.35f * std::exp (-(t - 0.004f) / 0.12f) : 0.2f * std::exp (-(t - 0.2f) / 0.65f) + 0.35f * std::exp (-(t - 0.004f) / 0.12f);
                    y = v.f2.process (v.lp.process (nz)) * e * v.vel;
                    if (t > 1.9f) { v.active = false; break; }
                }
                else
                {
                    const float dec = v.roll ? 0.045f : 0.09f;
                    const float e = t < 0.002f ? t / 0.002f * 0.6f : 0.6f * std::exp (-(t - 0.004f) / dec);
                    const float fr = 160 + 70 * std::exp (-t / 0.02f);
                    v.oscPh += fr * isr; if (v.oscPh > 1) v.oscPh -= 1;
                    const float tri = 4 * std::abs (v.oscPh - 0.5f) - 1;
                    const float og = (t < 0.002f ? t / 0.002f : std::exp (-(t - 0.004f) / 0.03f)) * (v.roll ? 0.25f : 0.5f);
                    y = (v.f2.process (v.lp.process (nz)) * e + tri * og) * v.vel;
                    if (t > dec * 8 + 0.05f) { v.active = false; break; }
                }
                dL[i] += y * v.panL * pg; dR[i] += y * v.panR * pg; wL[i] += y * ps; wR[i] += y * ps;
                v.t += isr;
            }
            continue;
        }
        const auto& data = v.smp->data; const float* src = data.getReadPointer (0); const int len = data.getNumSamples();
        for (; i < num; ++i)
        {
            const float t = (float) v.t;
            // envelope (as the web app's SoundFont path)
            float e;
            if (t < v.holdEnd)
            {
                if (v.wind) { e = t < v.att ? 0.85f * t / v.att : (v.dur > 0.6 ? 0.85f + 0.15f * juce::jmin (1.0f, (t - v.att) / (float) (v.dur * 0.5)) : 0.85f); }
                else if (v.swell) { e = t < 0.08f ? 0.35f * t / 0.08f : 0.35f + 0.8f * juce::jmin (1.0f, (t - 0.08f) / juce::jmax (0.05f, v.holdEnd - 0.08f)); }
                else e = t < v.att ? t / v.att : 1.0f;
                v.env = e;
            }
            else { v.env *= std::exp (-isr / v.relTau); e = v.env; if (e < 1e-4f) { v.active = false; break; } }
            // pitch: scoop into the note, vibrato a moment after it starts
            float cents = 0;
            if (v.scoopC != 0 && t < v.scoopT) cents += v.scoopC * (1 - t / v.scoopT);
            if (v.vibDepth > 0)
            {
                float d = v.vibDepth;
                if (v.wind) d = t < 0.18f || v.dur <= 0.3 ? 0 : v.vibDepth * juce::jmin (1.0f, (t - 0.18f) / juce::jmax (0.05f, (float) std::min (v.dur, 0.7) - 0.18f));
                v.vibPh += v.vibRate * isr; cents += d * (float) std::sin (2 * juce::MathConstants<double>::pi * v.vibPh);
                if (v.wind && d > 0) e *= 1 + 0.05f * (float) std::sin (2 * juce::MathConstants<double>::pi * v.vibPh) * d / juce::jmax (1.0f, v.vibDepth);
            }
            if (v.trem > 0) { v.tremPh += v.tremRate * isr; e *= 1 - v.trem * 0.5f + v.trem * 0.5f * (float) std::sin (2 * juce::MathConstants<double>::pi * v.tremPh); }
            const double rate = v.baseRate * (cents != 0 ? std::exp2 (cents / 1200.0) : 1.0);
            // sample, looped while the note holds
            if (v.loops && v.pos >= v.smp->loopB) v.pos -= (v.smp->loopB - v.smp->loopA);
            const int j = (int) v.pos; if (j + 1 >= len) { v.active = false; break; }
            const float fr = (float) (v.pos - j), x = src[j] + (src[j + 1] - src[j]) * fr;
            v.pos += rate;
            const float y = v.lp.process (x) * e * v.vel;
            dL[i] += y * v.panL * pg; dR[i] += y * v.panR * pg; wL[i] += y * ps; wR[i] += y * ps;
            v.t += isr;
        }
    }
}

void Engine::process (juce::AudioBuffer<float>& out, int start, int num, double beat, double bpm, juce::MidiBuffer* midiOut)
{
    const juce::SpinLock::ScopedTryLockType sl (songLock);
    if (! sl.isLocked()) return;
    for (int off = 0; off < num; )
    {
        const int n = juce::jmin (maxBlockSize, num - off);
        dry.clear(); wet.clear();
        const double spb = 60.0 / juce::jmax (20.0, bpm), bps = 1.0 / (spb * sr);
        const double b0 = beat + off * bps, b1 = b0 + n * bps;
        // MIDI note-offs due in this block
        if (midiOut) for (size_t k = 0; k < offs.size();) { if (offs[k].at < clock + n) { midiOut->addEvent (juce::MidiMessage::noteOff (offs[k].ch, offs[k].pitch), start + off + (int) juce::jmax<juce::int64> (0, offs[k].at - clock)); offs[k] = offs.back(); offs.pop_back(); } else ++k; }
        if (song && ! song->notes.empty())
        {
            if (lastBeat < 0 || b0 < lastBeat - 1e-6 || b0 > lastBeat + 0.5)     // a jump: find the next note again
            {
                nextNote = 0; while (nextNote < song->notes.size() && song->notes[nextNote].t < b0 - 1e-9) ++nextNote;
            }
            while (nextNote < song->notes.size() && song->notes[nextNote].t < b1)
            {
                const auto& nt = song->notes[nextNote++];
                const int o = juce::jlimit (0, n - 1, (int) ((nt.t - b0) / bps));
                startNote (nt, o, spb);
                if (midiOut && mix[(size_t) nt.k].on)
                {
                    const int ch = nt.dr ? 10 : nt.k + 1;
                    midiOut->addEvent (juce::MidiMessage::noteOn (ch, nt.p, (juce::uint8) nt.v), start + off + o);
                    offs.push_back ({ clock + o + juce::jmax<juce::int64> (1, (juce::int64) ((nt.dr ? 0.1 : nt.d * spb) * sr)), ch, nt.p });
                }
            }
            lastBeat = b1;
        }
        renderVoices (n);
        // reverb send (filtered like the web app's), delay, master compressor and limiter
        float* wL = wet.getWritePointer (0); float* wR = wet.getWritePointer (1);
        for (int i = 0; i < n; ++i) { wL[i] = rvLp[0].process (rvHp[0].process (wL[i])) * 0.5f; wR[i] = rvLp[1].process (rvHp[1].process (wR[i])) * 0.5f; }
        reverb.processStereo (wL, wR, n);
        float* dL = dry.getWritePointer (0); float* dR = dry.getWritePointer (1);
        const int dlen = (int) dlBuf[0].size(), dt = juce::jlimit (1, dlen - 2, (int) (spb * 0.75 * sr));
        for (int i = 0; i < n; ++i)
        {
            float l = dL[i], r = dR[i];
            if (fxOn)
            {
                const int rp = (dlPos - dt + dlen) % dlen;
                const float el = dlBuf[0][(size_t) rp], er = dlBuf[1][(size_t) rp];
                const float tl = dlHp[0].process (dlLp[0].process (el)), tr = dlHp[1].process (dlLp[1].process (er));
                dlBuf[0][(size_t) dlPos] = l * 0.18f + tl * 0.35f; dlBuf[1][(size_t) dlPos] = r * 0.18f + tr * 0.35f;
                dlPos = (dlPos + 1) % dlen;
                l += tl; r += tr;
            }
            l = (l + wL[i] * 0.9f) * 0.5f; r = (r + wR[i] * 0.9f) * 0.5f;
            // compressor: -16 dB, 3:1
            const float pk = juce::jmax (std::abs (l), std::abs (r));
            const float coef = pk > compEnv ? 1 - std::exp (-1.0f / (0.012f * (float) sr)) : 1 - std::exp (-1.0f / (0.25f * (float) sr));
            compEnv += (pk - compEnv) * coef;
            const float th = 0.1585f;
            float g = compEnv > th ? std::pow (compEnv / th, 1.0f / 3.0f - 1.0f) : 1.0f;
            l *= g * 2.8f; r *= g * 2.8f;                // with the make-up gain a Web Audio compressor adds
            // limiter at -1 dB with a soft clip
            const float ceil = 0.891f, pk2 = juce::jmax (std::abs (l), std::abs (r));
            limEnv = pk2 > limEnv ? pk2 : limEnv + (pk2 - limEnv) * (1 - std::exp (-1.0f / (0.08f * (float) sr)));
            const float lg = (limEnv > ceil * 0.7f ? ceil * 0.7f / limEnv : 1.0f) * 1.3f;
            l = ceil * std::tanh (l * lg / ceil); r = ceil * std::tanh (r * lg / ceil);
            out.addSample (0, start + off + i, l);
            if (out.getNumChannels() > 1) out.addSample (1, start + off + i, r);
        }
        clock += n; off += n;
    }
}

juce::AudioBuffer<float> Engine::renderOffline (std::shared_ptr<const Song> s, const Settings& st, const std::array<PartMix, numParts>& m, double rate, bool fx, double tail, double* songSamples)
{
    Engine e; e.mix = m; e.prepare (rate, 1024); e.setMix (m); e.loadSounds(); e.setSong (s, st); e.setFx (fx);
    const double secs = s->seconds (st.bpm); const int N = (int) std::ceil ((secs + tail) * rate);
    if (songSamples) *songSamples = secs * rate;
    juce::AudioBuffer<float> out (2, N); out.clear();
    const double bps = st.bpm / 60.0 / rate;
    for (int pos = 0; pos < N; pos += 1024)
    {
        const int n = juce::jmin (1024, N - pos);
        e.process (out, pos, n, pos * bps, st.bpm, nullptr);
    }
    return out;
}
} // namespace erb
