# Build Prompt: Dungeon Rogue

> Copy everything below the line into a coding agent (e.g. Claude Code) to build the project.

---

## Role

You are a senior audio software engineer and music technologist. Build **Dungeon Rogue**, a Windows **VST3 plugin** (plus a standalone `.exe`) that works as a MIDI loop generator and sequencer. It is for **dungeon synth** and **ambient fantasy music**. Its workflow is modelled on preset-driven phrase generators such as Higher Plane Software's Phrase Lab. Do not copy any other product's UI, branding or preset data. Every design, preset and sound must be original.

## Mission

Dungeon Rogue lets someone make a usable 30-second loop in seconds. The user picks, or rolls with dice, preset **chord progressions, motifs, arpeggios and rhythms**, and these fill out the **melody, counter melody, pads/strings, bass, chords and rhythm** tracks. Generating from presets and chaining loops into patterns is the main workflow. Editing notes in the sequencer comes second, but it must still work properly.

Every generated note must respect the current **key, scale and chord progression**. When the key, scale, BPM, time signature or progression changes, the MIDI is rewritten to fit the new values.

## Tech Stack & Build Requirements

- **Language/framework:** C++20 with **JUCE 8** (latest stable), built with **CMake**.
- **Targets:** VST3 (instrument with MIDI output) and Standalone. CLAP is optional.
- **Platform:** Windows 10/11 x64. Keep the code cross-platform where it costs little effort.
- **Plugin hosting:** use `juce::AudioPluginFormatManager` and `KnownPluginList` to scan for VST3 plugins and host them inside Dungeon Rogue. Scan out of process, or keep a blacklist, so a crashing plugin can't take down the host.
- **MP3 export:** use LAME (LGPL, dynamically linked) or another library whose license is compatible. WAV export should also be available.
- **CI:** add a GitHub Actions workflow on `windows-latest` that builds Release, packages `DungeonRogue.vst3` and `DungeonRogue.exe` into a zip, and attaches it to a **GitHub Release** when a tag like `v1.0.0` is pushed.
- **Tests:** add unit tests for the music theory engine (scale snapping, chord building, transposition, reroll staying in key) and for loop/pattern serialization. Run them in CI.

## Architecture (suggested)

```
Source/
  Core/        MusicTheory (keys, scales, modes, chords, voice leading), Transport, Undo
  Generation/  Generator, Rerollers, Density/Range/Strum/Humanize processors, RNG with seeds
  Presets/     JSON preset libraries (chords, motifs, arps, rhythms, synth patches, moods)
  Sequencer/   Track, Clip, Note model, Pattern model, MIDI import/export
  Hosting/     Plugin scanner, per-track plugin slots, Instrument State save/load
  Synth/       Built-in "Dungeon Synth" engine
  Export/      Offline renderer, WAV/MP3 writer, MIDI writer, drag-and-drop
  UI/          Main grid, track lanes, Pattern tab, Synth tab, Settings, Themes
```

- Keep the note model separate from the UI. All edits go through commands so **undo/redo** covers everything, including dice rolls and knob changes.
- Every dice roll uses a seeded RNG. Show the seed and let the user lock it, so results can be reproduced.

## Feature Specification

### 1. Global Header Bar
| Control | Behavior |
|---|---|
| **Key** + 🎲 | Pick a root note, or roll one. Changing it transposes every track. |
| **Scale/Mode** + 🎲 | Major, Natural Minor, Harmonic Minor, Melodic Minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian, Phrygian Dominant, Hungarian Minor, Pentatonic Major/Minor, Double Harmonic, and more. Changing it remaps every note to the nearest scale degree. |
| **BPM** + 🎲 | Numeric value plus a roll. The roll is biased toward slow tempos (50–90) that suit the genre. |
| **Time Signature** + 🎲 | 4/4, 3/4, 6/8, 5/4, 7/8, 12/8. Changing it re-flows the rhythms. |
| **Chord Progression display** + 🎲 | Shows the progression in Roman numerals and chord names, e.g. `i – VI – III – VII`. A roll picks a new progression and rewrites every track to match. Click a chord to edit it. |
| **Time display** | Current play time / total time (`00:12.4 / 00:30.0`). |
| **Giant Play/Stop** | Large button using the standard ▶ / ■ icons. Spacebar toggles it. |
| **Big Dice** | Presses every small dice button at once: key, scale, BPM, time signature, progression and every unlocked track. |
| **Undo / Redo** | Ctrl+Z / Ctrl+Y. |
| **Host Sync** | When on, follow the DAW's tempo, transport and position. When off, run on the internal clock. |
| **MIDI Panic** | Sends All Notes Off and resets all controllers on every track and hosted plugin. |
| **Maximize** | Toggles a maximized or full-screen editor window. The window can also be resized freely. |
| **Theme** | Cycles or picks color themes. **The default is white text and controls with yellow highlights on a teal background.** Also include "Crypt" (dark grey/purple), "Parchment" (sepia), "Frost" (icy blue/white) and "Torchlight" (black/orange). |
| **Save / Load Loop** | Saves the full loop state: tracks, MIDI, presets, global settings and synth patches. |
| **Loop length** | Default is a 30-second loop, rounded to whole bars at the current BPM. Options in bars and seconds. |

### 2. Main Sequencer Screen
- By default there is **one large track**. A **➕ button** below the tracks adds a new one. Each track has a role (Melody, Counter Melody, Chords, Pads/Strings, Bass, Rhythm, Drone) that decides which presets it shows and how it generates.
- **Piano-roll grid** for each track:
  - **Draw** (click to place), **Paint** (drag to place repeated notes), Select, and Erase tools.
  - **Scale lock:** only in-scale rows can be used, and out-of-scale rows are dimmed or hidden. Notes snap to pitch and grid as soon as they are drawn or painted.
  - **Grid settings:** resolution (1/1 down to 1/32, plus triplets and dotted values), loop length, swing, snap on/off, and note-length default.
  - **Mouse wheel** zooms the grid larger or smaller. Ctrl+wheel and Shift+wheel zoom the other axis or scroll.
  - A **velocity lane** sits under each grid.
- **MIDI recording** from a MIDI keyboard, with **input quantize** that snaps notes to the grid as they are played. Include count-in and metronome options.
- **Chord Mode button:** when it is on, a single note that is played, drawn or painted becomes the selected chord type (triad, 7th, sus2, sus4, add9, power, or diatonic to the scale).
- **Arp/Motif Assist (enable toggle + preset list + 🎲):** when it is on, arp or motif preset notes are added to the grid based on the notes being recorded, drawn or painted.

### 3. Per-Track Controls
Each track strip has:
- **Name, role, color**
- **M / S** buttons for mute and solo
- **Lock 🔒** so the Big Dice skips this track
- **Preset browser** for the track's role, with search, tags (mood, complexity, length) and favorites
- **🎲 Random preset**, which loads a random preset of the track's role
- **🎲 Reroll**, which regenerates this track's MIDI in the current key and scale. It should produce something **very close to the MIDI it replaces**: the same rhythmic density, contour, register and phrase shape, with different notes or ornaments.
- **Rhythm preset** + 🎲, which re-times the track's notes using a rhythm pattern (see Content Library)
- **♪ Note-length button**, which sets every note on the track to one length (whole, half, quarter, 8th, 16th, dotted, triplet)
- **Instrument slot:** load a hosted VST3, open its editor, and pick from its presets. If the slot is empty, the track plays the **built-in Dungeon Synth** with a chosen patch.
- **MIDI drag handle**, which drags this track as a `.mid` file into a DAW or file explorer
- **Volume / pan** for the track (this mix is used in audio export)

Under the tracks:
- **Select All** toggle. Track-scoped controls affect all tracks when it is on, and only the selected tracks when it is off.
- **Drag All**, which drags a multitrack `.mid` file.

### 4. Transform Knobs & Buttons (act on selected tracks, or all with Select All)
Double-clicking any knob resets it to its default.
- **Octave ▲ / ▼**
- **Speed knob** changes playback speed. MIDI and audio exports use the chosen speed.
- **Range knob** narrows or widens the octave span of the notes while keeping them in scale.
- **Density knob** removes notes (weakest beats first) or adds passing and neighbor tones in scale.
- **Strum knob + on/off** offsets chord notes in time like a strum. Includes direction: up, down or alternating.
- **Quantize** button, with a strength setting.
- **Humanize** button, which randomizes timing and velocity within set amounts.

### 5. MIDI & Audio I/O
- **MIDI import:** load a `.mid` file onto tracks. Offer an option to detect the key and scale, or conform the notes to the current scale.
- **MIDI export:** each track separately, or all tracks as one multitrack file. Speed and tempo are written into the file.
- **Audio export:** render offline through the hosted VSTs and the built-in synth to **MP3** (128–320 kbps) and **WAV**. Options: number of loop repeats, and a reverb tail so the end isn't cut off.
- **Plugin output:** the VST also sends its generated MIDI to the DAW so it can drive other instruments.

### 6. VST Settings
- A list of **VST3 search folders**, with Add and Remove buttons. The default is `C:\Program Files\Common Files\VST3`.
- **Scan** and **Rescan** with a progress display and a list of failed or blacklisted plugins.
- **Save Instrument State:** saves every track's loaded VST and its current preset or state chunk to a `.drstate` file. **Load Instrument State** restores it.

### 7. Pattern Tab
- Arrange **saved loops** into a song pattern, such as Intro → A → A' → B → Outro, on a block timeline. Each block can be repeated.
- **🎲 Build pattern** creates a pattern from random saved loops that **share or are transposed to the current key and scale**.
- **🎲 Random loops** fills or replaces the blocks with random compatible loops.
- The **chord progression is shown** across the whole pattern.
- Patterns can be saved and loaded, and exported as MIDI or MP3.

### 8. Synth Tab — "Dungeon Synth" Engine
A built-in polyphonic synth tuned for dungeon synth and dark ambient. Every track that has no VST loaded uses it.
- **Oscillators:** 2 or 3 per voice, using wavetables and PWM. Includes a "tape/choir" sample-free formant oscillator and a noise source.
- **Filter:** LP/BP/HP 12/24 dB with drive. Has its own envelope.
- **Envelopes:** 2 ADSR plus slow LFOs with tempo sync.
- **Character:** detune and ensemble chorus, tape wow and flutter, bitcrush and sample-rate reduction (for the lo-fi 90s cassette sound), and a vinyl/tape hiss layer.
- **FX:** a large hall/cathedral reverb with long tails, a ping-pong delay and a stereo widener.
- **Patch browser:** create, save, load, rename and tag patches. Includes a 🎲 random patch that stays within the genre.
- **Factory patches (at least 40):** for example Crypt Choir, Castle Strings, Frozen Pad, Ancient Flute, Dark Harpsichord, Ritual Bells, Mellotron Mist, Catacomb Bass, Wizard Organ, Forest Harp, Ember Drone, Glass Lute, Tomb Brass, Moonlit Celesta, Barrow Wind and Tower Bells.

### 9. Content Library (factory presets, JSON, user-extendable)
Store every preset as scale-degree data, not absolute pitches, so it works in any key.
- **Chord progressions:** 150+, tagged by mood (e.g. `i–VI–III–VII`, `i–iv–i–V`, `i–bII–i`, modal drones, Picardy endings)
- **Melody motifs:** 200+
- **Counter-melody motifs:** 150+, designed to complement the melody (contrary motion, call and response)
- **Bass patterns:** 120+ (root drones, pedal tones, walking-in-scale, octave pulses)
- **Pad/String voicings and movements:** 100+ (sustained, swells, voice-led inversions)
- **Chord comping patterns:** 100+
- **Arpeggio patterns:** 120+ (up, down, up-down, broken, harp-roll, tremolo)
- **Rhythm presets:** 100+ (march, processional, waltz, 6/8 lilt, sparse ambient, heartbeat, ritual drum, triplet gallop)
- **Mood macros** that bias all the dice toward a mood. Each mood maps to preferred scales, tempo ranges, progressions and patches:
  - Crypt
  - Enchanted Forest
  - Wizard's Tower
  - Winter Keep
  - Tavern
  - Throne Room
  - Ruins at Dusk
  - Celestial

### 10. Extra Features (to support the mission)
- **Variation button:** creates an A' version of the current loop for patterns, with small melodic and rhythmic changes.
- **Complexity slider (Simple ↔ Complex):** biases preset choices and generation.
- **Seed display and lock**, so results can be reproduced.
- **Autosave and crash recovery.**
- **Keyboard shortcuts** with an overlay you can open from the UI. Tooltips on every control.
- **Plugin state** saved fully in the DAW project (`getStateInformation` / `setStateInformation`).
- **Scalable UI** (100–200%) and high-DPI support.
- **MIDI learn** for the knobs and the Play and Big Dice buttons.

## Deliverables
1. The full source in this repo, with a `README.md` covering build steps, features, a screenshot and keyboard shortcuts.
2. A **GitHub Actions release** that produces `DungeonRogue-Windows-x64.zip`, containing the VST3, the standalone exe and the factory content. Add a **download link** to the latest release at the top of the README, for example `https://github.com/<owner>/<repo>/releases/latest`.
3. **Audio examples:** at least 6 MP3s rendered with the built-in synth and committed under `examples/audio/`, each with its `.mid` and saved loop file. Link them in the README. Suggested set:
   - `crypt_procession.mp3`: Phrygian, 60 BPM, choir and bells
   - `enchanted_forest.mp3`: Dorian, 72 BPM, harp arps and flute
   - `winter_keep.mp3`: Aeolian, 55 BPM, frozen pads and drone bass
   - `wizards_tower.mp3`: Harmonic minor, 80 BPM, harpsichord and organ
   - `throne_room.mp3`: Natural minor, 66 BPM, brass and strings
   - `celestial_ruins.mp3`: Lydian, 50 BPM, celesta and long reverb
   - One example of a full **pattern** (about 2 minutes) built in the Pattern tab
4. Add a headless CLI or test target that can render a loop file to MP3, so CI can regenerate the examples.

## Acceptance Criteria
- Pressing **Big Dice** and then **Play** gives a musical, in-key, 30-second multitrack loop in under 1 second.
- Changing key, scale, progression, BPM or time signature rewrites every unlocked track so it still fits musically.
- A track reroll keeps the original's density, register and contour.
- Every action can be undone.
- Hosted VST3s load, play, keep their presets through Save/Load Instrument State, and survive a DAW project reload.
- MIDI drag-and-drop works into Ableton Live, FL Studio, Reaper and Windows Explorer.
- MP3 and MIDI exports match playback, including the Speed setting.
- The plugin passes **pluginval** at strictness level 5 or higher.

## Working Method
Build in milestones, and commit and test after each one:
1. Music theory core and tests
2. Note model, single-track grid and transport
3. Generation engine and preset library
4. Multitrack, dice and transforms
5. Built-in synth and Synth tab
6. VST hosting and Instrument States
7. MIDI and audio import/export, and drag
8. Pattern tab
9. Themes and polish
10. CI release and audio examples

Before each milestone, check that the work so far still matches the **Mission**: generating loops quickly from presets comes first, and editing comes second.
