# Rogue Echo — build prompt

Build **Rogue Echo**: a mobile app and a Windows VST3, very similar to Arpventcha, with a different way of
creating MIDI.

## Base

- Start from the Arpventcha 1.9 code (JUCE 8, C++17), with everything it has:
  - big dice, generator knobs and locks;
  - piano roll with velocity / gate lanes;
  - built-in hybrid synth, FX chain and mixer;
  - VST3 / AUv3 instrument hosting;
  - patterns, batch export, Save As export with the automatic file name;
  - desktop and mobile layouts.
- Rename everything to Rogue Echo:
  - app, plugin and bundle names;
  - plugin codes `Rgue` / `Rgec` (Mobile `RgeM`), so it installs next to Arpventcha;
  - the user folder `Documents/Rogue Echo`;
  - the logo and subtitle "dungeon echo motifs".
- Default theme: Ember Forge (torch-lit dungeon). The first loop is C major at 92 bpm, iii IV I ii iii I (the
  NeutralAmbient8 file's own key, tempo and chords), with the Moonlight Keys sound.

## How Rogue Echo creates MIDI (the Echo mode)

Modelled on `NeutralAmbient8_NNTranscription.mid` (in the repository root).

**What the file does:**
- It is in C major and uses C, D, E, F, G and B, between C4 and G5. It lasts about 29 s.
- It has 6 phrases of about 5 s each. Their low notes are E, F, C, D, E, C, which gives the chords iii IV I ii iii I.

**Each phrase is 2 bars long**, one chord per phrase, on a grid of triplet 8ths (24 slots per phrase):

| slots | what plays |
|---|---|
| 0–5 | **the chord's low note echoes fast** (about 5 times, loud), then holds long and soft |
| 6–17 | **the 5th of the key echoes**: fast at first, then slowing, ending on a long note |
| all through | **soft upper notes** (the octave, the 9th, sometimes the 7th): held or sprinkled, quieter |
| 18–23 | the phrase rings out: a short pause before the next chord |

- The six phrase shapes are taken from the file. They are quantized and cleaned of transcription glitches, and
  keep the file's velocities.
- **Variation**, so the loops don't all sound like the example:
  - **Notes:**
    - the low note is sometimes the chord's 3rd or 5th (an inversion), sometimes an octave lower;
    - the echoing note is sometimes a chord tone instead of the key's 5th;
    - the soft upper notes often form a small stepwise melody over the chord's tones, the octave and the 9th.
  - **Rhythm:**
    - the low note and the pivot can swap order;
    - echoes can be spaced faster (16ths) or slower (8ths, dotted);
    - an echo can be added or dropped;
    - velocities vary a little more.
  - **Chords:**
    - 28 phrase progressions;
    - the dice invents a new one more than half the time: a walk over the chords that sound well in the scale,
      never a diminished chord, 4–8 chords long.
- Styles:

  | Style | What it does | Variation |
  |---|---|---|
  | Evolving (default) | a different phrase shape every phrase, never the same twice in a row | most |
  | Neutral Ambient | the file's 6 phrase shapes in the file's order | some |
  | Steady | repeats its clearest phrase | a little |
  | Sparse | no soft sprinkles, fewer echoes of the pivot | a lot |

  In the web version a **Variation** slider sets the amount, and a **New chords** button invents a new progression.
- **Density** sets how long the held notes ring. **Range** sets how many soft upper notes play.
- Progressions are written one chord per phrase; each chord is held for 2 bars, so the piano roll shows it
  twice.
- **Loops are about 30 seconds long**, in whole 2-bar phrases: bars = 2 × round(30 s ÷ phrase length), 2–16.
- **The dice in Echo mode:**
  - key: any;
  - scale: mostly major (Major, Mixolydian, Lydian, Major Pentatonic), sometimes minor (Natural Minor, Dorian,
    Minor Pentatonic);
  - tempo: 84–100 bpm, in 4/4;
  - progression: a new chord walk (55%), or a preset that fits the scale.
- The dice always picks Echo. Arpeggio, Motif, Theme, Groove and Phrase stay in the mode drop-down.

## Sounds

- **24 soft relaxing pads** ("Soft Relaxing Pad"), such as Candlelit Calm, Sleeping Dragon, Still Lake, Soft Fog
  and Weightless.
- **20 distant, mysterious piano and keyboard sounds** ("Distant Piano & Keys"), such as Moonlight Keys (the
  default), Distant Grand, Piano in the Next Room, Haunted Upright, Sunken Cathedral Piano and Ghost Wurly.
- All of Arpventcha's sounds are still there.

## Export

- MIDI, MP3 and WAV: Save As with the automatic file name, in both the desktop and the mobile layout.

## Web version

- A phone-friendly web page with the same generator (`RogueEcho/web/index.html`).
- About 40 sounds: the pads, the piano and keys, and a few others.
- A dark hall reverb and the tape echo.
- Save MIDI and Save MP3.
  - MIDI is saved inside a .zip, because claude.ai pages cannot offer .mid downloads.
  - MP3 renders one loop offline and encodes it with lamejs.

## Downloads

- **Windows:** `RogueEcho-Windows-x64.zip` with `Rogue Echo.exe` (standalone) and `Rogue Echo.vst3`.
- **Mac Mobile:** `RogueEcho-Mobile-macOS.zip` with Rogue Echo Mobile VST3 + AU + app.
  - Always opens in the big-button mobile layout, for StudioPort on iPhone / iPad.
  - No macOS-only symbols; CI checks this with `nm -u`.
- **Android:** `RogueEcho-Android.apk` (Projucer + Gradle, arm64-v8a + armeabi-v7a).
- CI (`.github/workflows/rogue-echo.yml`):
  - self-tests;
  - renders 8 example loops in the echo style (about 30 s each);
  - auval on the Mac;
  - publishes release `rogue-echo-1.0.N`.

## Self-tests

- Every style, in 4/4, 3/4 and 6/8 and in several scales:
  - every 2-bar phrase has an echoing note (a pitch repeated at least 3 times);
  - every note is in the key and inside the loop.
- Evolving phrases vary: at least 30 of 36 phrases differ.
- The chord walks are varied and never use diminished chords.
- The generator is deterministic for a seed.
- Loops are whole phrases, within one bar of 30 seconds.
- The dice always picks Echo.

- MIDI + MP3 button: one Save writes both files side by side with the same name (web: one .zip with both inside).
