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
- Default theme: Ember Forge (torch-lit dungeon). The first loop is A minor at 80 bpm, i VI III VII.

## How Rogue Echo creates MIDI (the Echo mode)

Every bar is cut into 16 equal steps (16th notes in 4/4):

| 16th steps | what plays |
|---|---|
| 0, 2, 4, 6 | **4 consecutive different notes** (8th notes) |
| 7, 10, 13, 16 | **note 3 echoes 4 times** |
| 9, 12, 15, 18 | **note 4 echoes 4 times** |

- **The echoes keep the volume of the notes they repeat.** They come a dotted 8th (3 sixteenths) apart, like a
  tape echo.
- **The 4th echo plays over the start of the next bar's new notes** (steps 16 and 18 are the next bar's steps
  0 and 2). The last bar's 4th echo wraps to the start of the loop, so the loop is seamless.
- An echo that falls on the same pitch at the same moment as a new note merges into it.
- The same style repeats in every remaining bar, following the chord of that bar. The notes come from the
  bar's chord (two octaves of chord tones); the Stepwise style uses scale steps instead.
- Styles (the shape of the 4 notes):

  | Style | Shape |
  |---|---|
  | Rising | up |
  | Falling | down |
  | Arch | low, high, highest, middle |
  | Valley | high, low, lowest, middle |
  | Stepwise | 4 scale steps up |
  | Leaping | wide jumps |
  | Zigzag | up/down zigzag |
  | Wander | a random shape, the same in every bar |

- The dice does not randomise velocities or gates in Echo mode.
- **Loops are about 30 seconds long:** bars = round(30 s × bpm / 60 / beats per bar), 1–16. The dice sets
  Length that way, and keeps Speed 1×, Rest 0 and Note length Free so the pattern stays exact.
- Density sets how legato the notes are. Range sets how many octaves the chord pool spans.
- Song sections do not drop notes from the pattern.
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

- A phone-friendly web page with the same generator.
- About 40 sounds: the pads, the piano and keys, and a few others.
- A dark hall reverb and the tape echo.
- Save MIDI, and Save MP3 (renders one loop offline and encodes it with lamejs).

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
  - every bar's 4 new notes are all different;
  - notes 3 and 4 echo 4 times, at 16ths 7/9, 10/12, 13/15 and 16/18;
  - the first 3 echoes keep the same velocity;
  - the 4th echo plays at the start of the next bar;
  - every note lies inside the loop.
- The generator is deterministic for a seed.
- Loops land within one bar of 30 seconds.
- The dice always picks Echo.
