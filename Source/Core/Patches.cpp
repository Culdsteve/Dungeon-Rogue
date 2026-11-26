// Dungeon Rogue - factory patches for the built-in Dungeon Synth.
#include "DungeonSynth.h"
#include <functional>
#include <algorithm>
#include <cmath>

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

static std::vector<SynthPatch> basePatches()
{
    return {
        // ---------------- Choirs & voices
        mk ("Crypt Choir", "Choir", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Choir); p.cents2 = 9; p.unison = 3; p.spread = 14; p.vowel = 0; p.cutoff = 3200; p.aA = 1.2f; p.aR = 2.8f; p.reverbMix = 0.5f; p.reverbSize = 0.92f; p.wow = 0.25f; p.chorus = 0.35f; p.lfoPitch = 4; p.lfoRate = 4.5f; }),
        mk ("Monk Chant", "Choir", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Choir); p.semi2 = -12; p.mix2 = 0.4f; p.vowel = 1; p.cutoff = 1800; p.aA = 0.8f; p.aR = 2.2f; p.reverbMix = 0.45f; p.chorus = 0.15f; }),
        mk ("Ghost Voices", "Choir", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.25f; p.vowel = 2; p.unison = 4; p.spread = 22; p.aA = 2.0f; p.aR = 3.5f; p.reverbMix = 0.65f; p.reverbSize = 0.95f; p.lfoAmp = 0.4f; p.lfoRate = 0.2f; p.delayMix = 0.2f; }),
        mk ("Cathedral Ah", "Choir", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Choir); p.cents2 = -8; p.unison = 2; p.vowel = 0; p.cutoff = 4200; p.aA = 1.0f; p.aR = 3.0f; p.reverbMix = 0.6f; p.reverbSize = 0.96f; p.reverbDamp = 0.3f; }),
        mk ("Barrow Wind", "Choir", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Noise); p.mix2 = 0.15f; p.vowel = 2; p.cutoff = 1400; p.filterType = 2; p.resonance = 0.4f; p.lfoCutoff = 1.0f; p.lfoRate = 0.12f; p.aA = 2.5f; p.aR = 4.0f; p.reverbMix = 0.6f; }),
        // ---------------- Strings & pads
        mk ("Castle Strings", "Strings", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = 11; p.unison = 3; p.spread = 16; p.cutoff = 2600; p.filterEnv = 0.6f; p.aA = 0.7f; p.aR = 1.8f; p.chorus = 0.45f; p.reverbMix = 0.45f; p.lfoPitch = 5; p.lfoRate = 5.0f; }),
        mk ("Frozen Pad", "Pad", [] (SynthPatch& p) { p.wave1 = w (W::Pulse); p.wave2 = w (W::Saw); p.pwm = 0.8f; p.lfoRate = 0.15f; p.cents2 = 6; p.unison = 2; p.cutoff = 1900; p.lfoCutoff = 0.5f; p.aA = 2.2f; p.aR = 3.5f; p.reverbMix = 0.6f; p.reverbSize = 0.95f; p.reverbDamp = 0.2f; p.chorus = 0.5f; }),
        mk ("Mellotron Mist", "Strings", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Triangle); p.mix2 = 0.6f; p.cutoff = 2100; p.aA = 0.35f; p.aR = 1.2f; p.wow = 0.6f; p.crushBits = 11; p.hiss = 0.5f; p.chorus = 0.2f; p.reverbMix = 0.35f; }),
        mk ("Ember Drone", "Drone", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Pulse); p.semi2 = -12; p.mix2 = 0.6f; p.unison = 3; p.spread = 8; p.cutoff = 700; p.resonance = 0.35f; p.lfoCutoff = 0.8f; p.lfoRate = 0.07f; p.drive = 0.3f; p.aA = 3.0f; p.aR = 4.0f; p.reverbMix = 0.5f; }),
        mk ("Abyss Drone", "Drone", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Saw); p.semi2 = 7; p.mix2 = 0.3f; p.cutoff = 500; p.lfoCutoff = 1.2f; p.lfoRate = 0.05f; p.aA = 4.0f; p.aR = 5.0f; p.reverbMix = 0.7f; p.reverbSize = 0.97f; p.hiss = 0.3f; }),
        mk ("Velvet Shroud", "Pad", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.3f; p.unison = 4; p.spread = 18; p.cutoff = 3000; p.aA = 1.8f; p.aR = 3.0f; p.chorus = 0.6f; p.reverbMix = 0.55f; }),
        mk ("Tapestry Pad", "Pad", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Pulse); p.pulseWidth = 0.3f; p.cents2 = -9; p.unison = 2; p.cutoff = 1500; p.filterEnv = 1.2f; p.fA = 1.5f; p.fD = 3.0f; p.fS = 0.3f; p.aA = 1.0f; p.aR = 2.5f; p.reverbMix = 0.5f; p.crushBits = 12; p.wow = 0.35f; }),
        mk ("Starfall Pad", "Pad", [] (SynthPatch& p) { p.wave1 = w (W::Bell); p.wave2 = w (W::Triangle); p.mix2 = 0.6f; p.aA = 1.5f; p.aR = 4.0f; p.cutoff = 5000; p.delayMix = 0.35f; p.delayFeedback = 0.5f; p.reverbMix = 0.65f; p.reverbSize = 0.96f; }),
        mk ("Winter Strings", "Strings", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = -12; p.unison = 4; p.spread = 20; p.cutoff = 1700; p.aA = 1.5f; p.aR = 2.5f; p.chorus = 0.5f; p.reverbMix = 0.55f; p.reverbDamp = 0.2f; p.lfoPitch = 3; p.lfoRate = 4.0f; }),
        mk ("Low Cello", "Strings", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Pulse); p.pulseWidth = 0.4f; p.cents2 = 4; p.cutoff = 900; p.filterEnv = 1.0f; p.fA = 0.4f; p.fS = 0.4f; p.aA = 0.4f; p.aR = 1.0f; p.reverbMix = 0.35f; p.lfoPitch = 6; p.lfoRate = 5.2f; }),
        // ---------------- Keys & plucks
        mk ("Dark Harpsichord", "Keys", [] (SynthPatch& p) { p.wave1 = w (W::Pulse); p.pulseWidth = 0.18f; p.wave2 = w (W::Saw); p.semi2 = 12; p.mix2 = 0.35f; p.cutoff = 3500; p.filterEnv = 1.5f; p.fA = 0.001f; p.fD = 0.35f; p.fS = 0.0f; p.aA = 0.002f; p.aD = 1.2f; p.aS = 0.0f; p.aR = 0.4f; p.reverbMix = 0.3f; p.chorus = 0.0f; }),
        mk ("Forest Harp", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.3f; p.cutoff = 4000; p.aA = 0.002f; p.aD = 2.0f; p.aS = 0.0f; p.aR = 1.5f; p.reverbMix = 0.45f; p.delayMix = 0.15f; }),
        mk ("Glass Lute", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Pulse); p.pulseWidth = 0.35f; p.wave2 = w (W::Triangle); p.cents2 = 5; p.cutoff = 2500; p.filterEnv = 1.8f; p.fA = 0.001f; p.fD = 0.25f; p.fS = 0.1f; p.aA = 0.002f; p.aD = 1.1f; p.aS = 0.0f; p.aR = 0.6f; p.reverbMix = 0.35f; p.chorus = 0.3f; }),
        mk ("Moonlit Celesta", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 1.4f; p.fmRatio = 4.0f; p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.2f; p.aA = 0.002f; p.aD = 1.8f; p.aS = 0.0f; p.aR = 1.5f; p.cutoff = 8000; p.reverbMix = 0.5f; p.delayMix = 0.2f; }),
        mk ("Ritual Bells", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Bell); p.wave2 = w (W::Sine); p.semi2 = -12; p.mix2 = 0.25f; p.aA = 0.002f; p.aD = 3.5f; p.aS = 0.0f; p.aR = 3.0f; p.cutoff = 6000; p.reverbMix = 0.55f; p.reverbSize = 0.95f; }),
        mk ("Tower Bells", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Bell); p.wave2 = w (W::Bell); p.semi2 = 7; p.mix2 = 0.35f; p.aA = 0.002f; p.aD = 5.0f; p.aS = 0.0f; p.aR = 4.5f; p.cutoff = 4500; p.reverbMix = 0.6f; p.reverbSize = 0.97f; p.wow = 0.05f; }),
        mk ("Music Box Tomb", "Bell", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.fmIndex = 2.2f; p.fmRatio = 7.0f; p.aA = 0.001f; p.aD = 0.9f; p.aS = 0.0f; p.aR = 0.8f; p.cutoff = 9000; p.crushBits = 10; p.wow = 0.5f; p.hiss = 0.4f; p.reverbMix = 0.4f; }),
        mk ("Dusty Piano", "Keys", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Saw); p.mix2 = 0.2f; p.fmIndex = 0.4f; p.fmRatio = 1.0f; p.cutoff = 2200; p.filterEnv = 1.0f; p.fA = 0.001f; p.fD = 0.8f; p.fS = 0.2f; p.aA = 0.002f; p.aD = 2.5f; p.aS = 0.0f; p.aR = 0.6f; p.wow = 0.3f; p.crushBits = 12; p.hiss = 0.3f; p.reverbMix = 0.35f; }),
        mk ("Dulcimer Rune", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = 14; p.cutoff = 3000; p.filterEnv = 1.2f; p.fA = 0.001f; p.fD = 0.4f; p.fS = 0.0f; p.aA = 0.001f; p.aD = 1.4f; p.aS = 0.0f; p.aR = 0.7f; p.reverbMix = 0.35f; p.delayMix = 0.18f; }),
        // ---------------- Organs
        mk ("Wizard Organ", "Organ", [] (SynthPatch& p) { p.wave1 = w (W::Organ); p.wave2 = w (W::Organ); p.semi2 = 12; p.mix2 = 0.35f; p.cutoff = 5000; p.aA = 0.05f; p.aR = 0.6f; p.chorus = 0.5f; p.reverbMix = 0.45f; p.lfoAmp = 0.2f; p.lfoRate = 5.5f; }),
        mk ("Chapel Organ", "Organ", [] (SynthPatch& p) { p.wave1 = w (W::Organ); p.wave2 = w (W::Sine); p.semi2 = -12; p.mix2 = 0.4f; p.cutoff = 3500; p.aA = 0.15f; p.aR = 1.5f; p.reverbMix = 0.6f; p.reverbSize = 0.95f; }),
        mk ("Reed Harmonium", "Organ", [] (SynthPatch& p) { p.wave1 = w (W::Pulse); p.pulseWidth = 0.25f; p.wave2 = w (W::Saw); p.cents2 = 3; p.cutoff = 1800; p.resonance = 0.25f; p.aA = 0.2f; p.aR = 0.8f; p.wow = 0.3f; p.lfoAmp = 0.3f; p.lfoRate = 4.0f; p.reverbMix = 0.35f; }),
        // ---------------- Winds & brass
        mk ("Ancient Flute", "Wind", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Triangle); p.semi2 = 12; p.mix2 = 0.15f; p.noise = 0.06f; p.cutoff = 3500; p.aA = 0.12f; p.aR = 0.5f; p.lfoPitch = 8; p.lfoRate = 5.0f; p.reverbMix = 0.45f; p.delayMix = 0.12f; }),
        mk ("Bone Whistle", "Wind", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.noise = 0.12f; p.filterType = 2; p.cutoff = 1500; p.keytrack = 1.0f; p.resonance = 0.5f; p.aA = 0.2f; p.aR = 0.8f; p.lfoPitch = 12; p.lfoRate = 4.0f; p.reverbMix = 0.55f; }),
        mk ("Tomb Brass", "Brass", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = 6; p.unison = 2; p.cutoff = 600; p.filterEnv = 2.2f; p.fA = 0.25f; p.fD = 1.0f; p.fS = 0.5f; p.aA = 0.15f; p.aR = 0.9f; p.reverbMix = 0.45f; p.drive = 0.2f; }),
        mk ("Horn of the Keep", "Brass", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Pulse); p.semi2 = -12; p.mix2 = 0.35f; p.cutoff = 800; p.filterEnv = 1.8f; p.fA = 0.35f; p.fS = 0.6f; p.aA = 0.3f; p.aR = 1.2f; p.reverbMix = 0.55f; p.reverbSize = 0.93f; p.lfoPitch = 4; p.lfoRate = 4.5f; }),
        mk ("Shadow Oboe", "Wind", [] (SynthPatch& p) { p.wave1 = w (W::Pulse); p.pulseWidth = 0.15f; p.filterType = 2; p.cutoff = 1200; p.keytrack = 0.8f; p.resonance = 0.35f; p.aA = 0.08f; p.aR = 0.4f; p.lfoPitch = 7; p.lfoRate = 5.5f; p.reverbMix = 0.4f; }),
        // ---------------- Bass
        mk ("Catacomb Bass", "Bass", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Sine); p.semi2 = -12; p.mix2 = 0.6f; p.cutoff = 380; p.resonance = 0.25f; p.filterEnv = 1.2f; p.fA = 0.01f; p.fD = 0.5f; p.fS = 0.3f; p.aA = 0.02f; p.aR = 0.5f; p.chorus = 0.0f; p.reverbMix = 0.15f; p.keytrack = 0.2f; }),
        mk ("Dungeon Sub", "Bass", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Triangle); p.mix2 = 0.4f; p.cutoff = 600; p.aA = 0.05f; p.aR = 0.8f; p.chorus = 0.0f; p.reverbMix = 0.1f; p.wow = 0.05f; }),
        mk ("Grim Cello Bass", "Bass", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Saw); p.cents2 = 5; p.cutoff = 650; p.filterEnv = 0.8f; p.fA = 0.2f; p.aA = 0.2f; p.aR = 0.9f; p.reverbMix = 0.25f; p.lfoPitch = 4; p.lfoRate = 4.8f; }),
        mk ("Ogre Pulse", "Bass", [] (SynthPatch& p) { p.wave1 = w (W::Pulse); p.pulseWidth = 0.3f; p.wave2 = w (W::Sine); p.semi2 = -12; p.mix2 = 0.5f; p.cutoff = 450; p.resonance = 0.3f; p.filterEnv = 1.5f; p.fA = 0.001f; p.fD = 0.25f; p.fS = 0.1f; p.aA = 0.005f; p.aD = 0.6f; p.aS = 0.4f; p.aR = 0.3f; p.reverbMix = 0.15f; p.chorus = 0.0f; }),
        // ---------------- Percussion
        mk ("War Drum", "Percussion", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Noise); p.mix2 = 0.25f; p.pitchEnv = 14.0f; p.pitchDecay = 0.06f; p.cutoff = 900; p.aA = 0.001f; p.aD = 0.6f; p.aS = 0.0f; p.aR = 0.5f; p.reverbMix = 0.35f; p.chorus = 0.0f; p.wow = 0.0f; p.gain = 0.9f; }),
        mk ("Timpani Doom", "Percussion", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Triangle); p.mix2 = 0.4f; p.pitchEnv = 5.0f; p.pitchDecay = 0.12f; p.noise = 0.05f; p.cutoff = 1200; p.aA = 0.002f; p.aD = 1.6f; p.aS = 0.0f; p.aR = 1.4f; p.reverbMix = 0.5f; p.chorus = 0.0f; p.wow = 0.0f; p.gain = 0.9f; }),
        mk ("Ritual Frame Drum", "Percussion", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Noise); p.mix2 = 0.5f; p.pitchEnv = 9.0f; p.pitchDecay = 0.03f; p.filterType = 2; p.cutoff = 700; p.resonance = 0.3f; p.aA = 0.001f; p.aD = 0.35f; p.aS = 0.0f; p.aR = 0.3f; p.reverbMix = 0.4f; p.chorus = 0.0f; p.wow = 0.0f; }),
        mk ("Chain Rattle", "Percussion", [] (SynthPatch& p) { p.wave1 = w (W::Noise); p.wave2 = w (W::Bell); p.mix2 = 0.3f; p.filterType = 3; p.cutoff = 3500; p.aA = 0.001f; p.aD = 0.25f; p.aS = 0.0f; p.aR = 0.2f; p.reverbMix = 0.4f; p.chorus = 0.0f; p.wow = 0.0f; }),
        // ---------------- Lo-fi & atmosphere
        mk ("Cassette Keep", "Lo-Fi", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Pulse); p.cents2 = 8; p.unison = 2; p.cutoff = 1600; p.aA = 0.6f; p.aR = 1.8f; p.crushBits = 9; p.crushRate = 2.0f; p.wow = 0.7f; p.hiss = 0.7f; p.reverbMix = 0.45f; }),
        mk ("VHS Sorcery", "Lo-Fi", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Pulse); p.mix2 = 0.4f; p.pwm = 0.6f; p.lfoRate = 0.3f; p.cutoff = 2200; p.aA = 0.9f; p.aR = 2.5f; p.crushBits = 10; p.crushRate = 3.0f; p.wow = 0.8f; p.hiss = 0.6f; p.reverbMix = 0.5f; }),
        mk ("Ruined Tape Choir", "Lo-Fi", [] (SynthPatch& p) { p.wave1 = w (W::Choir); p.wave2 = w (W::Choir); p.cents2 = -15; p.vowel = 1; p.cutoff = 1400; p.aA = 1.2f; p.aR = 3.0f; p.crushBits = 8; p.crushRate = 4.0f; p.wow = 1.0f; p.hiss = 0.8f; p.reverbMix = 0.55f; }),
        mk ("Celestial Shimmer", "Atmosphere", [] (SynthPatch& p) { p.wave1 = w (W::Triangle); p.wave2 = w (W::Sine); p.semi2 = 19; p.mix2 = 0.35f; p.unison = 3; p.spread = 10; p.cutoff = 7000; p.aA = 2.5f; p.aR = 5.0f; p.delayMix = 0.4f; p.delayFeedback = 0.55f; p.reverbMix = 0.75f; p.reverbSize = 0.98f; p.width = 1.4f; }),
        mk ("Lich Breath", "Atmosphere", [] (SynthPatch& p) { p.wave1 = w (W::Noise); p.wave2 = w (W::Choir); p.mix2 = 0.4f; p.vowel = 2; p.filterType = 2; p.cutoff = 900; p.resonance = 0.55f; p.lfoCutoff = 1.5f; p.lfoRate = 0.1f; p.aA = 3.0f; p.aR = 4.0f; p.reverbMix = 0.7f; }),
        mk ("Elven Glow", "Atmosphere", [] (SynthPatch& p) { p.wave1 = w (W::Sine); p.wave2 = w (W::Triangle); p.semi2 = 12; p.cents2 = 4; p.mix2 = 0.5f; p.unison = 2; p.spread = 8; p.cutoff = 6000; p.aA = 1.2f; p.aR = 3.0f; p.chorus = 0.6f; p.delayMix = 0.25f; p.reverbMix = 0.6f; p.width = 1.3f; }),
        mk ("Dragon Lair Rumble", "Atmosphere", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Noise); p.semi2 = 0; p.mix2 = 0.2f; p.cutoff = 250; p.resonance = 0.45f; p.lfoCutoff = 1.0f; p.lfoRate = 0.08f; p.drive = 0.5f; p.aA = 3.0f; p.aR = 4.0f; p.reverbMix = 0.5f; }),
        mk ("Fairy Ring Arp", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Pulse); p.pulseWidth = 0.5f; p.wave2 = w (W::Sine); p.semi2 = 12; p.mix2 = 0.4f; p.cutoff = 2800; p.filterEnv = 1.4f; p.fA = 0.001f; p.fD = 0.2f; p.fS = 0.1f; p.aA = 0.002f; p.aD = 0.5f; p.aS = 0.2f; p.aR = 0.5f; p.delayMix = 0.35f; p.delayBeats = 0.75f; p.reverbMix = 0.45f; }),
        mk ("Rune Arp", "Pluck", [] (SynthPatch& p) { p.wave1 = w (W::Saw); p.wave2 = w (W::Pulse); p.pulseWidth = 0.25f; p.cutoff = 1800; p.resonance = 0.35f; p.filterEnv = 1.6f; p.fA = 0.001f; p.fD = 0.18f; p.fS = 0.05f; p.aA = 0.002f; p.aD = 0.35f; p.aS = 0.1f; p.aR = 0.35f; p.delayMix = 0.25f; p.reverbMix = 0.35f; p.crushBits = 12; }),
    };
}

std::vector<SynthPatch> extraPatches(); // PatchesMoods.cpp

const std::vector<SynthPatch>& factoryPatches()
{
    static const std::vector<SynthPatch> list = []
    {
        auto v = basePatches();
        for (auto& p : extraPatches()) v.push_back (p);
        return v;
    }();
    return list;
}

const SynthPatch* findFactoryPatch (const std::string& name)
{
    for (auto& p : factoryPatches())
        if (p.name == name) return &p;
    return nullptr;
}

SynthPatch randomPatch (uint32_t seed)
{
    uint32_t s = seed * 2654435761u + 12345u;
    auto rnd = [&s]() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xffffff) / (float) 0xffffff; };
    auto& list = factoryPatches();
    SynthPatch p = list[(size_t) (rnd() * (list.size() - 1))];
    auto jitter = [&] (float v, float amt, float lo, float hi) { return std::clamp (v * (1.0f + (rnd() * 2 - 1) * amt), lo, hi); };
    if (rnd() < 0.3f) p.wave2 = (int) (rnd() * 7.0f);
    p.cents2 = std::clamp (p.cents2 + (rnd() * 2 - 1) * 6.0f, -25.0f, 25.0f);
    p.cutoff = jitter (p.cutoff, 0.4f, 150.0f, 12000.0f);
    p.resonance = jitter (p.resonance + 0.02f, 0.5f, 0.0f, 0.8f);
    p.aA = jitter (p.aA, 0.4f, 0.001f, 5.0f);
    p.aR = jitter (p.aR, 0.4f, 0.05f, 6.0f);
    p.chorus = jitter (p.chorus + 0.05f, 0.6f, 0.0f, 0.9f);
    p.reverbMix = jitter (p.reverbMix, 0.3f, 0.1f, 0.85f);
    p.wow = jitter (p.wow + 0.05f, 0.8f, 0.0f, 1.0f);
    if (rnd() < 0.3f) { p.crushBits = 8.0f + rnd() * 6.0f; p.hiss = rnd() * 0.6f; }
    if (rnd() < 0.3f) p.delayMix = rnd() * 0.35f;
    p.name = "Rogue " + p.name;
    p.category = "Random";
    return p;
}
} // namespace dr
