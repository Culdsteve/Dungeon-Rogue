# Dungeon Rogue

**A Windows VST3 instrument and standalone app that makes dungeon synth and ambient fantasy loops in seconds.**

Pick a mood and roll the dice. Dungeon Rogue builds a 30-second, in-key loop for you: melody, counter melody, pads/strings, chords, bass, arpeggios, rhythm and drones. It draws from a library of over 1,000 original presets. Then you can reroll any part, chain loops into songs, play it all through the built-in Dungeon Synth or your own VST3 instruments, and export MIDI or MP3.

## ✨ New in v2
- **5 new moods:** Cheerful Village, Mysterious Grotto, Nostalgic Hearth, Epic Quest and Dreamy Clouds. They come with about 230 new presets, 60 new hand-written chord progressions (180 with variations) and 36 new synth patches.
- **Chord progressions vary in length:** 2–8 chords with mixed timing (half-bar, 1-bar, 2-bar, 2+1+1 and so on). Short progressions repeat, and loops may run past 30 s. **Click a chord above the notes to move the playhead there.**
- **Loop types:** Intro, Verse, Chorus, Bridge, Breakdown, Build-Up and Ending each shape the notes. For example, an intro fades in and adds instruments one by one, and an ending drops instruments out and closes on a long tonic chord. The Pattern dice builds whole songs from these sections.
- **A new Mixer tab** for every channel:
  - Trim, then a role-based EQ (high-pass, mud cut, 2.5–5 kHz harshness cut, low-pass), then a compressor with a gain-reduction meter, then FX (Reverb, Delay, Echo, Unison, Chorus), then the fader.
  - Live peak and RMS meters.
  - A **master** strip with a dynamic EQ (tames low end and harsh highs) and a **−1 dBFS brickwall limiter**.
  - **Auto Gain Stage** measures playback and sets every trim for you.
- **Per track:** an instrument 🎲, a **Clear** button, a chord button that turns every note into chords, FX knobs with a 🎲 (never above 50%), a select checkbox and a level meter.
- **Live MIDI keyboard:** Chord mode and Arp/Motif assist now play live, and recording captures exactly what you heard.
- **More chord options:** 19 in total, including 6th, 9th, maj7, min7, add11, 6/9, quartal, 1st and 2nd inversion, open spread, cluster and drop-2.
- **Strum** now spreads notes up to a whole beat, with a **Strum Ends** option: together, strummed or reverse.
- **GATE lane:** click VEL under the notes to switch to GATE and drag note lengths. Click again to go back to velocity.
- **Echo space:** generated melodies leave rests before chord changes so delays and echoes can ring.
- **Variation A′** now re-voices pads, strings and chords as well.
- **Naming:** loops get random names that fit the mood, such as "Moss-Lit Glade" or "Valiant Siege".
- A large **DRAG ALL** button, and a dungeon gate emblem next to the logo.

## ⬇ Download

**[Download the latest Windows build (DungeonRogue-Windows-x64.zip)](https://github.com/Culdsteve/Dungeon-Rogue/releases/download/latest-build/DungeonRogue-Windows-x64.zip)**  ·  [All releases](https://github.com/Culdsteve/Dungeon-Rogue/releases)

The zip contains:
- `Dungeon Rogue.vst3`: copy this folder to `C:\Program Files\Common Files\VST3\`, then rescan plugins in your DAW.
- `Dungeon Rogue.exe`: the standalone app (no DAW needed).
- `dr_cli.exe`: a command-line loop renderer.
- `examples/`: example loops, MIDI files and MP3s.

Each build is compiled, unit-tested and validated with [pluginval](https://github.com/Tracktion/pluginval) (strictness 5) on GitHub Actions before it's published.

## 🎧 Audio examples

All of these examples were rendered through the new mixer chain, and they peak between −3 and −8 dBFS. Every example below was rendered entirely with Dungeon Rogue's built-in synth from rolled presets, without any external plugins. Each one comes with its `.mid` file in `examples/midi/` and its `.drloop` file in `examples/loops/`. You can open the `.drloop` files in the app.

| Example | Key / mode | Tempo | Sounds |
|---|---|---|---|
| [crypt_procession.mp3](examples/audio/crypt_procession.mp3) | E Phrygian | 60 | Crypt Choir, Ritual Bells, Catacomb Bass, Abyss Drone, Monk Chant |
| [enchanted_forest.mp3](examples/audio/enchanted_forest.mp3) | A Dorian | 72 | Forest Harp arps, Ancient Flute, Velvet Shroud |
| [winter_keep.mp3](examples/audio/winter_keep.mp3) | D natural minor | 55 | Frozen Pad, Moonlit Celesta, Ember Drone, Winter Strings |
| [wizards_tower.mp3](examples/audio/wizards_tower.mp3) | C harmonic minor | 80 | Dark Harpsichord, Wizard Organ, Rune Arp |
| [throne_room.mp3](examples/audio/throne_room.mp3) | G natural minor | 66 | Castle Strings, Horn of the Keep, Timpani Doom |
| [celestial_ruins.mp3](examples/audio/celestial_ruins.mp3) | F Lydian | 50 | Celestial Shimmer, Moonlit Celesta, Fairy Ring Arp |
| [cheerful_village.mp3](examples/audio/cheerful_village.mp3) | G major | 112 | Village Lute, Pan Flute, Round Bass, Glockenspiel, Hand Drum |
| [mysterious_grotto.mp3](examples/audio/mysterious_grotto.mp3) | E Phrygian dominant | 70 | Grotto Mist, Crystal Drip, Riddle Harp, Oracle Glass |
| [nostalgic_hearth.mp3](examples/audio/nostalgic_hearth.mp3) | D major | 78 | Tape Keys, Faded Flute, Memory Pad, Round Bass |
| [epic_quest.mp3](examples/audio/epic_quest.mp3) | D natural minor | 96 | Epic Strings, Heroic Horn, Thunder Timpani, Brass Section |
| [dreamy_clouds.mp3](examples/audio/dreamy_clouds.mp3) | C Lydian | 62 | Dream Pad, Kalimba, Cloud Bells, Silk Pad |
| [epic_song_sections.mp3](examples/audio/epic_song_sections.mp3) | D natural minor | 92 | A full **song** in sections: Intro, Verse, Chorus, Bridge, Chorus, Ending |
| [crypt_pattern_full.mp3](examples/audio/crypt_pattern_full.mp3) | D natural minor | 64 | A **pattern** built from 3 crypt loops by the pattern dice |

The MP3s are also attached to every [release](https://github.com/Culdsteve/Dungeon-Rogue/releases).

## Screenshots

![Loop editor](docs/screenshot-loop.png)

| Mixer tab | Pattern tab (song sections) |
|---|---|
| ![Mixer](docs/screenshot-mixer.png) | ![Pattern](docs/screenshot-pattern.png) |

![Synth](docs/screenshot-synth.png)

## Features

### Generate fast
- **Big ROLL dice (D):** rolls the key, scale, tempo, time signature and chord progression, plus a new preset for every unlocked track, all in one click.
- **A small 🎲 next to everything:** key, scale/mode, BPM, time signature, chord progression, mood, each track's preset, each track's rhythm, and the arp/motif assist preset.
- **Reroll (🎲≈) on each track:** makes new MIDI that stays very close to what it replaces. It keeps the same rhythm, register and contour, and stays in the key and scale.
- **Moods** steer every dice roll toward a set of scales, tempos, chord progressions and sounds: Crypt, Enchanted Forest, Wizard's Tower, Winter Keep, Tavern, Throne Room, Ruins at Dusk, Celestial, Cheerful Village, Mysterious Grotto, Nostalgic Hearth, Epic Quest and Dreamy Clouds.
- **Simple ↔ Complex slider**, a **seed display with lock** (so you can get the same roll again), **Variation A′**, and **New loop**.
- **Changing key, scale, chord progression, BPM or time signature rewrites the MIDI to match.** Notes are mapped by scale degree and voice-led to the new chords.

### Content library (all original, stored as scale degrees so it works in any key)
| Presets | Count |
|---|---|
| Melody motifs | 335 |
| Counter-melody motifs | 204 |
| Bass patterns | 150 |
| Chord comping patterns | 124 |
| Pad / string voicings (voice-led) | 132 |
| Arpeggios | 138 |
| Rhythm presets (also playable as percussion tracks) | 132 |
| Drones | 16 |
| Chord progressions (tagged by mood, Roman numerals shown) | 336 |
| Dungeon Synth patches | 85 |

### Sequencer
- One large track to start with. Use **+ Add Track** to add Melody, Counter Melody, Chords, Pads/Strings, Bass, Arpeggio, Rhythm or Drone tracks.
- **Scale-locked piano roll** with Draw, Paint, Select and Erase tools. Notes snap to the grid and to the scale as soon as you place them.
- Grid sizes from 1/1 to 1/32, plus triplets and dotted values. Snap on/off, adjustable loop length (30 s auto, 15/45/60 s, or a set number of bars), and a velocity lane.
- **Mouse wheel on a grid makes that track bigger or smaller.** Ctrl+wheel zooms time, Shift+wheel scrolls pitch and Alt+wheel scrolls time.
- **Record from a MIDI keyboard** with input quantize and a metronome.
- **Chord mode:** each note you play, draw or paint becomes a triad, 7th, sus2, sus4, power chord, add9 or octave.
- **Arp/Motif assist:** 120 arps and 224 motifs that add notes around whatever you play, draw or paint.
- **M / S / 🔒** (mute, solo, lock) on every track, and **Select All**.
- **Octave ▲▼**, **Quantize** and **Humanize**. These act on the selected tracks, or on every track when Select All is on.
- **Knobs:** **Speed** (exports use the selected speed), **Range** (narrows or widens the octave span), **Density** (removes or adds notes) and **Strum** (on/off, with down/up/alternate direction). These are non-destructive and reset with a double-click.
- **♪ note button** on each track sets every note to one length: whole, half, quarter, 8th, 16th, dotted or triplet.
- **Undo / Redo** covers every action, including dice rolls.
- **Chord progression display** shows Roman numerals and chord names. Click a chord to change it (diatonic or colour chords, Neapolitan, borrowed bVI), or browse the 156 progression presets.
- **Play time / total time display**, and a giant **Play/Stop** button.

### Instruments
- **Built-in Dungeon Synth:** a polyphonic synth with saw/pulse/PWM, a formant **choir** oscillator, an organ, FM **bells** and noise. It has up to 4-voice unison, 12/24 dB filters with drive and an envelope, LFOs, a pitch envelope and glide. Its **lo-fi character** section adds tape wow and flutter, a bitcrusher, sample-rate reduction and tape hiss. It also has chorus, a tempo-synced ping-pong delay, and a large **hall/cathedral reverb**.
- **Synth tab:** edit every parameter, audition on the on-screen keyboard, roll a random patch with 🎲, and save or load `.drpatch` files. It includes 49 factory patches such as Crypt Choir, Castle Strings, Frozen Pad, Ancient Flute, Dark Harpsichord, Ritual Bells, Mellotron Mist, Catacomb Bass, Wizard Organ, Forest Harp, Ember Drone, Glass Lute, Tomb Brass, Moonlit Celesta, Barrow Wind, Tower Bells, War Drum and VHS Sorcery.
- **Host your own VST3 instruments on any track.** Add search folders in **Settings**, then click **Scan**. Plugins that crash during the scan are blacklisted automatically. The generated MIDI plays the plugin you load.
- **Save / Load Instrument State** (`.drstate`) saves every track's loaded VST3 with its current preset/state and every synth patch, and loads them back.
- The built-in synth plays any track that has no VST3 loaded.

### Patterns
- Save loops to the **library**, then build songs on the **Pattern tab**. Drag blocks to reorder them, set repeats, duplicate blocks or insert an A′ variation.
- **🎲 Build** makes a song structure from random library loops. **🎲 Loops** swaps the loops but keeps the structure. Everything is conformed to the current key and scale.
- The **chord progression is shown across the whole pattern**.
- Save and load patterns (`.drpat`), and export them as MIDI or MP3/WAV.

### I/O
- **MIDI import:** drag a `.mid` file onto the window, or use Export → Import. You can detect the key and scale or conform the notes to the current key and scale.
- **MIDI export:** one track or all tracks, with tempo (including Speed), time signature and key signature written into the file.
- **MIDI drag-out:** a drag handle on each track plus **Drag All** let you drop MIDI straight into your DAW or Explorer.
- **MP3 export (128–320 kbps) and WAV export (16/24-bit)**, with loop repeats and a reverb tail option. Hosted VST3s are rendered offline.
- The VST3 also **outputs its MIDI to the DAW** (one channel per track).
- **Host Sync:** follows the DAW's tempo and transport. **MIDI Panic** turns all notes off. **MIDI Learn** covers Play, Big Dice, Panic and the knobs.

### Interface
- 5 colour themes. The default is **white with yellow highlights on teal**; the others are Crypt, Parchment, Frost and Torchlight.
- **Maximize** button, a freely resizable window, UI scaling from 75% to 200%, tooltips everywhere, and autosave with crash recovery.
- The full session (loop, hosted plugin states and pattern) is saved inside your DAW project.

## Keyboard shortcuts
| Key | Action |
|---|---|
| Space | Play / Stop |
| D | Big Dice |
| Ctrl+Z / Ctrl+Y | Undo / Redo |
| Ctrl+S / Ctrl+O / Ctrl+E | Save loop / Open loop / Export audio |
| R | Record |
| 1 2 3 4 | Draw / Paint / Select / Erase |
| C | Chord mode |
| Ctrl+A | Select all tracks |
| Ctrl+↑ / Ctrl+↓ | Octave up / down |
| Delete | Delete selected notes |
| ↑ / ↓ | Move selected notes by a scale step (hold Shift for an octave) |
| F1 | Help |

## Files
Everything is stored in `Documents\Dungeon Rogue\`, in these folders: `Loops`, `Patterns`, `Patches`, `States`, `Exports` and `Autosave`.

## Building from source

Requirements: CMake 3.22+ and Visual Studio 2022 or newer (Windows) or GCC/Clang. JUCE, nlohmann/json and shine are fetched automatically.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
# Windows outputs:
#   build/DungeonRogue_artefacts/Release/VST3/Dungeon Rogue.vst3
#   build/DungeonRogue_artefacts/Release/Standalone/Dungeon Rogue.exe
```

Tests:
```bash
build/dr_tests          # music engine: theory, generation, transforms, files, MIDI, rendering
build/dr_plugin_tests   # drives the real AudioProcessor: playback, state, patterns, recording, MIDI learn, export
```

Command-line renderer (used to make the audio examples):
```bash
build/dr_cli info
build/dr_cli new --mood "Winter Keep" --seed 7 --scale Dorian --bpm 60 --out my_loop   # writes .drloop .mid .wav .mp3
build/dr_cli pattern a.drloop b.drloop c.drloop --blocks 4 --out my_song
examples/render_examples.sh build/dr_cli
```

### Project layout
```
Source/Core/     music engine (no JUCE): theory, presets, generator, Dungeon Synth, MIDI/WAV/MP3 I/O
Source/Plugin/   JUCE processor (sequencer, VST3 hosting) and editor (Loop / Pattern / Synth / Settings tabs)
Tests/           unit tests and headless host tests
Tools/dr_cli.cpp offline renderer
examples/        audio, MIDI and loop examples, plus the script that renders them
```

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for licences (JUCE is AGPLv3 / commercial, shine is LGPL, nlohmann/json is MIT).
