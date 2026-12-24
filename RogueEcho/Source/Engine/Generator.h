#pragma once
#include "Clip.h"

namespace arp
{
/** Song sections: the generated MIDI is shaped to fit the part of the song. */
enum class Section { Free = 0, Intro, Verse, PreChorus, Chorus, Bridge, Breakdown, BuildUp, Interlude, Outro, Ending };

struct GenParams
{
    GenMode mode = GenMode::Arp;
    int style = 0;
    float density = 0.6f;   // 0..1
    float range = 0.4f;     // 0..1  -> 1..4 octaves
    int lengthBars = 4;     // 1..16
    juce::int64 seed = 1;
    int section = 0;        // Section (0 = Free: no shaping)
};

namespace Generator
{
    juce::StringArray arpStyles();
    /** Echo styles: the shape of the 4 notes in each bar ("Rising", "Falling", "Arch", ...). */
    juce::StringArray echoStyles();
    /** Bars that make a loop of about 30 seconds at this tempo / time signature (1..16). */
    int barsForSeconds (double seconds, double bpm, double beatsPerBar);
    /** Rogue Echo progressions, one chord per 2-bar phrase. */
    juce::StringArray echoProgressions();
    int numMajorEchoProgressions();   // the first ones suit major-type scales, the rest minor-type
    /** True when none of the progression's chords is diminished in the scale. */
    bool progressionFits (const juce::String& oneChordPerPhrase, const ScaleDef& scale);
    /** A new progression: a walk over the chords that sound well in the scale, one chord per phrase. */
    juce::String walkProgression (juce::Random&, bool minor, const ScaleDef& scale);
    /** "iii IV I" -> "iii iii IV IV I I" (one chord per bar, each held for a 2-bar phrase). */
    juce::String phraseProgression (const juce::String& oneChordPerPhrase);
    juce::StringArray motifStyles();
    /** Arp: arpeggio patterns; Motif: motif shapes; Theme: moods; Groove: riffs; Phrase: phrase forms. */
    juce::StringArray stylesFor (GenMode m);
    /** "Arpeggio", "Motif", "Theme", "Groove", "Phrase" (index = GenMode). */
    juce::StringArray modeNames();
    /** The dice's pick: always Echo, Rogue Echo's style. */
    GenMode randomMode (juce::Random&);
    /** "Arp", "Motif", "Theme", "Groove", "Phrase". */
    juce::String modeShortName (GenMode m);

    /** Deterministic for a given seed: raising density adds notes rather than reshuffling. */
    Clip generate (const Clip& context, const GenParams& p);

    /** Random variation that keeps the identity of the clip (in-scale mutations). */
    Clip variation (const Clip& source, juce::Random& rng);

    int rangeOctaves (float range);

    /** "Free", "Intro", "Verse", ... (index = Section). */
    juce::StringArray sectionNames();

    /** A bass line that matches the clip: the chord root on every bar's downbeat, plus root / fifth / octave
        on the beats where the melody has an onset. Kept under the melody. Deterministic. */
    std::vector<Note> makeBass (const Clip&);

    /** Remove notes at random (0..1). Seeded: a higher amount removes a superset of the notes. */
    void applyRests (Clip&, float amount, juce::int64 seed);
    /** Delete notes that start in the last `beats` of the clip so FX tails can ring out. */
    void applyLoopEnd (Clip&, double beats);
}
} // namespace arp
