// Dungeon Rogue - additional factory patches for the cheerful, mysterious, nostalgic, epic and dreamy moods.
#include "DungeonSynth.h"
#include <functional>

namespace dr
{
namespace
{
using W = Wave;
SynthPatch mk (const char* name, const char* cat, const std::function<void (SynthPatch&)>& f)
{
    SynthPatch p;
    p.name = name; p.category = cat;
    f (p);
    return p;
}
int w (W x) { return (int) x; }
} // namespace

std::vector<SynthPatch> extraPatches()
{
    return {
        // ---- Cheerful
        mk ("Village Lute", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Pulse); p.pulseWidth = 0.3f; p.cents2 = 6; p.cutoff = 3200; p.filterEnv = 1.4f; p.fA = 0.001f; p.fD = 0.3f; p.fS = 0.1f; p.aA = 0.001f; p.aD = 1.2f; p.aS = 0.0f; p.aR = 0.5f; p.reverbMix = 0.25f; p.chorus = 0.15f; p.wow = 0.05f; }),
        mk ("Pan Flute", "Wind", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Triangle); p.semi2 = 12; p.mix2 = 0.2f; p.noise = 0.09f; p.cutoff = 4200; p.aA = 0.06f; p.aR = 0.35f; p.lfoPitch = 6; p.lfoRate = 5.5f; p.reverbMix = 0.3f; p.wow = 0.05f; }),
        mk ("Round Bass", "Bass", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Sine); p.semi2 = -12; p.mix2 = 0.5f; p.cutoff = 900; p.filterEnv = 0.8f; p.fA = 0.001f; p.fD = 0.3f; p.fS = 0.3f; p.aA = 0.005f; p.aD = 0.8f; p.aS = 0.5f; p.aR = 0.25f; p.reverbMix = 0.08f; p.chorus = 0.0f; p.wow = 0.0f; }),
        mk ("Glockenspiel", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 1.8f; p.fmRatio = 5.0f; p.wave2 = w (W::Sine); p.semi2 = 24; p.mix2 = 0.15f; p.aA = 0.001f; p.aD = 1.3f; p.aS = 0.0f; p.aR = 1.0f; p.cutoff = 9000; p.reverbMix = 0.3f; p.wow = 0.0f; p.chorus = 0.0f; }),
        mk ("Hand Drum", "Percussion", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Noise); p.mix2 = 0.35f; p.pitchEnv = 7.0f; p.pitchDecay = 0.025f; p.filterType = 2; p.cutoff = 900; p.resonance = 0.25f; p.aA = 0.001f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.2f; p.reverbMix = 0.2f; p.chorus = 0.0f; p.wow = 0.0f; }),
        mk ("Harvest Fiddle", "Strings", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = 5; p.cutoff = 2800; p.resonance = 0.2f; p.filterEnv = 0.5f; p.aA = 0.08f; p.aR = 0.4f; p.lfoPitch = 9; p.lfoRate = 5.8f; p.reverbMix = 0.25f; }),
        mk ("Piccolo Sprite", "Wind", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Pulse); p.pulseWidth = 0.15f; p.semi2 = 12; p.mix2 = 0.1f; p.noise = 0.05f; p.cutoff = 6000; p.aA = 0.04f; p.aR = 0.25f; p.lfoPitch = 10; p.lfoRate = 6.0f; p.reverbMix = 0.25f; p.delayMix = 0.12f; }),
        mk ("Toy Piano", "Keys", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 2.6f; p.fmRatio = 3.0f; p.wave2 = w (W::Triangle); p.mix2 = 0.25f; p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.5f; p.cutoff = 7000; p.reverbMix = 0.2f; p.crushBits = 13; }),
        mk ("Marimba Wood", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 0.9f; p.fmRatio = 4.0f; p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.2f; p.aA = 0.001f; p.aD = 0.6f; p.aS = 0.0f; p.aR = 0.4f; p.cutoff = 5000; p.reverbMix = 0.2f; p.chorus = 0.0f; }),
        mk ("Sunrise Pad", "Pad", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Triangle); p.semi2 = 12; p.mix2 = 0.35f; p.unison = 3; p.spread = 12; p.cutoff = 4200; p.aA = 1.2f; p.aR = 2.2f; p.chorus = 0.45f; p.reverbMix = 0.4f; p.wow = 0.05f; }),
        // ---- Mysterious
        mk ("Grotto Mist", "Atmosphere", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Pulse); p.pwm = 0.9f; p.lfoRate = 0.09f; p.vowel = 1; p.mix2 = 0.35f; p.cutoff = 1500; p.lfoCutoff = 0.9f; p.aA = 2.0f; p.aR = 3.5f; p.reverbMix = 0.6f; p.delayMix = 0.2f; }),
        mk ("Crystal Drip", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Bell); p.wave2 = w (W::Sine); p.semi2 = 19; p.mix2 = 0.2f; p.aA = 0.001f; p.aD = 1.6f; p.aS = 0.0f; p.aR = 1.6f; p.cutoff = 8000; p.delayMix = 0.4f; p.delayFeedback = 0.5f; p.reverbMix = 0.5f; }),
        mk ("Riddle Harp", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Pulse); p.pulseWidth = 0.2f; p.semi2 = 7; p.mix2 = 0.15f; p.cutoff = 3000; p.filterEnv = 1.0f; p.fA = 0.001f; p.fD = 0.4f; p.fS = 0.0f; p.aA = 0.002f; p.aD = 2.2f; p.aS = 0.0f; p.aR = 1.6f; p.reverbMix = 0.45f; p.delayMix = 0.2f; }),
        mk ("Oracle Glass", "Atmosphere", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 1.2f; p.fmRatio = 2.5f; p.wave2 = w (W::Noise); p.mix2 = 0.05f; p.aA = 1.6f; p.aR = 3.0f; p.cutoff = 5000; p.lfoAmp = 0.35f; p.lfoRate = 0.3f; p.reverbMix = 0.65f; }),
        mk ("Hidden Organ", "Organ", [] (SynthPatch& p) { p.wave1 = w (W::Organ); p.wave2 = w (W::Pulse); p.pulseWidth = 0.1f; p.semi2 = -5; p.mix2 = 0.2f; p.cutoff = 2200; p.aA = 0.3f; p.aR = 1.2f; p.lfoAmp = 0.25f; p.lfoRate = 3.5f; p.reverbMix = 0.5f; }),
        // ---- Nostalgic
        mk ("Tape Keys", "Lo-Fi", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Sine); p.fmIndex = 0.6f; p.fmRatio = 1.0f; p.mix2 = 0.4f; p.cutoff = 2600; p.aA = 0.003f; p.aD = 2.0f; p.aS = 0.2f; p.aR = 0.8f; p.wow = 0.7f; p.crushBits = 11; p.hiss = 0.35f; p.reverbMix = 0.3f; }),
        mk ("Warm EP", "Keys", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 1.1f; p.fmRatio = 1.0f; p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.15f; p.aA = 0.002f; p.aD = 2.5f; p.aS = 0.25f; p.aR = 0.7f; p.cutoff = 4000; p.lfoAmp = 0.2f; p.lfoRate = 4.5f; p.chorus = 0.35f; p.reverbMix = 0.3f; }),
        mk ("Memory Pad", "Pad", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = -10; p.unison = 2; p.cutoff = 1800; p.aA = 1.4f; p.aR = 2.6f; p.wow = 0.5f; p.crushBits = 12; p.hiss = 0.25f; p.chorus = 0.4f; p.reverbMix = 0.45f; }),
        mk ("Faded Flute", "Wind", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Triangle); p.semi2 = 12; p.mix2 = 0.15f; p.noise = 0.07f; p.cutoff = 2800; p.aA = 0.15f; p.aR = 0.6f; p.lfoPitch = 7; p.lfoRate = 5.0f; p.wow = 0.45f; p.crushBits = 12; p.reverbMix = 0.4f; }),
        mk ("Old Radio Organ", "Lo-Fi", [] (SynthPatch& p) { p.wave1 = w (W::Organ); p.filterType = 2; p.cutoff = 1300; p.resonance = 0.2f; p.aA = 0.1f; p.aR = 0.8f; p.wow = 0.4f; p.crushBits = 9; p.crushRate = 2.0f; p.hiss = 0.5f; p.reverbMix = 0.3f; }),
        mk ("Lullaby Box", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 2.0f; p.fmRatio = 6.0f; p.aA = 0.001f; p.aD = 1.1f; p.aS = 0.0f; p.aR = 1.0f; p.cutoff = 8000; p.wow = 0.35f; p.reverbMix = 0.45f; }),
        // ---- Epic
        mk ("Epic Strings", "Strings", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = 9; p.unison = 4; p.spread = 16; p.cutoff = 3400; p.filterEnv = 0.6f; p.fA = 0.3f; p.aA = 0.25f; p.aR = 1.5f; p.chorus = 0.4f; p.reverbMix = 0.45f; p.lfoPitch = 4; p.lfoRate = 5.0f; }),
        mk ("Brass Section", "Brass", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = 8; p.unison = 3; p.spread = 10; p.cutoff = 700; p.filterEnv = 2.4f; p.fA = 0.12f; p.fD = 0.8f; p.fS = 0.55f; p.aA = 0.08f; p.aR = 0.7f; p.drive = 0.15f; p.reverbMix = 0.4f; }),
        mk ("Heroic Choir", "Choir", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Saw); p.mix2 = 0.25f; p.vowel = 0; p.unison = 3; p.spread = 12; p.cutoff = 4200; p.aA = 0.4f; p.aR = 2.0f; p.reverbMix = 0.55f; }),
        mk ("Heroic Horn", "Brass", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Triangle); p.semi2 = -12; p.mix2 = 0.4f; p.cutoff = 900; p.filterEnv = 2.0f; p.fA = 0.2f; p.fS = 0.65f; p.aA = 0.15f; p.aR = 1.0f; p.lfoPitch = 3; p.lfoRate = 4.5f; p.reverbMix = 0.5f; }),
        mk ("Thunder Timpani", "Percussion", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Noise); p.mix2 = 0.15f; p.pitchEnv = 6.0f; p.pitchDecay = 0.15f; p.cutoff = 1400; p.aA = 0.002f; p.aD = 2.0f; p.aS = 0.0f; p.aR = 1.8f; p.reverbMix = 0.5f; p.chorus = 0.0f; p.wow = 0.0f; p.gain = 0.9f; }),
        mk ("Gate Slam", "Percussion", [] (SynthPatch& p) { p.wave1 = w (W::Noise); p.wave2 = w (W::Sine); p.mix2 = 0.6f; p.pitchEnv = 20.0f; p.pitchDecay = 0.05f; p.cutoff = 2500; p.aA = 0.001f; p.aD = 0.8f; p.aS = 0.0f; p.aR = 0.8f; p.reverbMix = 0.6f; p.chorus = 0.0f; p.wow = 0.0f; }),
        mk ("Velvet Cello", "Strings", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = -5; p.cutoff = 1200; p.filterEnv = 0.7f; p.fA = 0.2f; p.aA = 0.18f; p.aR = 1.0f; p.lfoPitch = 6; p.lfoRate = 5.0f; p.reverbMix = 0.4f; }),
        // ---- Dreamy
        mk ("Dream Pad", "Pad", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Saw); p.semi2 = 12; p.cents2 = 7; p.mix2 = 0.3f; p.unison = 4; p.spread = 20; p.cutoff = 3000; p.lfoCutoff = 0.4f; p.lfoRate = 0.12f; p.aA = 2.5f; p.aR = 4.0f; p.chorus = 0.6f; p.reverbMix = 0.65f; p.reverbSize = 0.95f; p.width = 1.4f; }),
        mk ("Kalimba", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 1.3f; p.fmRatio = 7.0f; p.aA = 0.001f; p.aD = 1.0f; p.aS = 0.0f; p.aR = 0.9f; p.cutoff = 6000; p.reverbMix = 0.35f; p.delayMix = 0.2f; }),
        mk ("Cloud Bells", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Bell); p.wave2 = w (W::Triangle); p.semi2 = 12; p.mix2 = 0.3f; p.aA = 0.01f; p.aD = 3.0f; p.aS = 0.1f; p.aR = 3.0f; p.cutoff = 6500; p.chorus = 0.35f; p.delayMix = 0.3f; p.reverbMix = 0.6f; }),
        mk ("Choir Oh", "Choir", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Choir); p.cents2 = 7; p.vowel = 1; p.unison = 2; p.cutoff = 3000; p.aA = 1.0f; p.aR = 2.5f; p.chorus = 0.3f; p.reverbMix = 0.55f; }),
        mk ("Silk Pad", "Pad", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Triangle); p.semi2 = 7; p.mix2 = 0.3f; p.unison = 3; p.spread = 14; p.cutoff = 5000; p.aA = 2.0f; p.aR = 3.5f; p.chorus = 0.5f; p.reverbMix = 0.6f; }),
        mk ("Starlight Arp", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Pulse); p.pulseWidth = 0.4f; p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.5f; p.cutoff = 3600; p.filterEnv = 1.0f; p.fA = 0.001f; p.fD = 0.25f; p.fS = 0.15f; p.aA = 0.002f; p.aD = 0.6f; p.aS = 0.1f; p.aR = 0.6f; p.delayMix = 0.35f; p.reverbMix = 0.5f; }),
        mk ("Moon Harp", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.35f; p.cutoff = 4500; p.aA = 0.002f; p.aD = 2.6f; p.aS = 0.0f; p.aR = 2.2f; p.chorus = 0.25f; p.reverbMix = 0.55f; p.delayMix = 0.2f; }),
        mk ("Wind Chimes", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Bell); p.wave2 = w (W::Bell); p.semi2 = 14; p.mix2 = 0.4f; p.aA = 0.001f; p.aD = 2.5f; p.aS = 0.0f; p.aR = 2.5f; p.cutoff = 10000; p.reverbMix = 0.6f; p.width = 1.5f; }),
    };
}
} // namespace dr
