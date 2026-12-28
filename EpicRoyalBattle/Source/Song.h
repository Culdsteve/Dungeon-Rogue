#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <string>
#include <cstdint>

/** Epic Royal Battle's song generator: the same composer as the web app (core.js), in C++.
    A song is a form of sections (intro, themes, bridge, finale) for five parts: trumpet, brass, strings,
    low brass & bass, and timpani with a field snare and cymbals. */
namespace erb
{
enum Part { Trumpet = 0, Brass, Strings, Low, Drums, numParts };

struct Settings
{
    int key = 9;          // 0 = C .. 11 = B
    int jour = 0;         // index into journeys()
    int style = 0;        // index into styles()
    int len = 0;          // index into lengths()
    int sig = 4;          // a key of meters(): 4, 3, 2, 6, 12, 9, 5, 7, 10, 11
    int bpm = 112;        // quarter notes per minute
    float dens = 0.6f, orn = 0.3f, vary = 0.5f;
    int feel = 0;         // 0 = surprise me, else 1 + index into feels()
    bool drums = true;    // field snare and cymbals
    uint32_t seed = 12345, cseed = 777;
};

struct NoteEv
{
    int k = 0;            // part
    double t = 0, d = 0;  // start and length in quarter-note beats
    int p = 60, v = 80;   // pitch, velocity
    char dr = 0;          // 's' field snare, 'c' cymbal (drum part, synthesised), 0 = a pitched note
    bool rl = false;      // snare roll stroke
    bool o = false;       // ornament / quick note
    bool h2 = false;      // second trumpet
    bool tr = false;      // bowed tremolo
    bool sw = false;      // swell
    int leg = 0;          // slurred from this pitch (0 = tongued)
};

struct SectionInfo { std::string kind; juce::String name; int bar0 = 0, n = 0; };

struct Song
{
    std::vector<NoteEv> notes;
    int bars = 0;
    double bpb = 4, total = 0;          // beats per bar, length in beats
    std::vector<SectionInfo> secs;
    juce::String meter, feel, mode;
    int home = 0, far = 0;
    std::vector<juce::String> barChords;
    juce::String name;
    double seconds (int bpm) const { return total * 60.0 / juce::jmax (1, bpm); }
};

struct Meter { const char* n; std::vector<int> g; int half, num, den; };

const juce::StringArray& keyNames();
const juce::StringArray& styles();
const juce::StringArray& styleShort();
const juce::StringArray& journeys();
const juce::StringArray& lengths();
const juce::StringArray& feels();
const std::vector<int>& meterOrder();
const Meter& meter (int sig);

Song generate (const Settings&);
juce::String songName (const Settings&);
/** A new song: a random key, style, time signature and tempo (and new notes and chords). */
Settings rolled (const Settings& base, juce::Random&);
juce::String metaText (const Settings&, const Song&);

/** A Type-1 MIDI file: one track per part (channels 1-5, General MIDI programs of the chosen sounds) and the
    field drums on channel 10. */
juce::MidiFile toMidi (const Settings&, const Song&, const int programs[numParts], const juce::StringArray& partTrackNames);
juce::String fileBaseName (const Settings&, const Song&);
}
