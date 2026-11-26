# Build Prompt: Dungeon Rogue v2 (feature update)

> Copy everything below the line into a coding agent working in the existing Dungeon Rogue codebase.

---

## Role

You are the audio software engineer maintaining **Dungeon Rogue**, a JUCE 8 VST3 and standalone loop generator for dungeon synth and ambient fantasy music. Implement the changes below in the existing codebase.

The code has two layers:
- `Source/Core`: the music engine, which does not use JUCE.
- `Source/Plugin`: the JUCE processor and editor.

Keep that split. Keep all generation scale-aware. Make every new action undoable. Extend the unit tests and the headless host tests to cover the new behaviour. Re-render the audio examples, and publish a Windows build through CI.

## 1. Moods and content
- The current moods all lean sad. Add five new moods: **Cheerful**, **Mysterious**, **Nostalgic**, **Epic** and **Dreamy**. Give each one a fantasy flavour, for example Cheerful Village, Mysterious Grotto, Nostalgic Hearth, Epic Quest and Dreamy Clouds.
- Each new mood needs its own scales, tempo range, time signatures, track layout and default patches.
- Write **new presets in these moods**:
  - Chord progressions: bright major and Lydian ones, mysterious chromatic ones, nostalgic vi–IV–I–V-style ones, epic i–VI–III–VII climbs, and dreamy Imaj7/IV ones.
  - Melody contours and rhythm cells: cheerful skips and leaps, epic fanfare figures, dreamy floating long notes.
  - Bass, chord comping, pad, arpeggio and rhythm patterns to match.
- **Add at least 30 new synth presets**: bright flutes, pan flute, lute, music box, glockenspiel, kalimba, warm electric piano, choir "Oh", brass section, epic strings, dream pads, nostalgic tape keys, and others.

## 2. Chord progressions with varied lengths
- Every progression currently gives each chord an equal share of the loop. Change this:
  - Each chord gets its own duration.
  - Rolled progressions randomly vary in **number of chords** (2–8) and **harmonic rhythm**: half-bar, 1-bar, 2-bar and mixed durations such as 2+1+1.
  - A short progression repeats to fill the loop.
- Loops may run past 30 seconds so that whole progressions fit.
- **Clicking the chord band above the notes** moves the playhead to that chord.

## 3. Loop types
- Add a **Loop Type** selector: Loop (full), Intro, Verse, Chorus, Bridge, Breakdown, Build-Up and Ending. Generated notes should behave like the section type:
  - **Intro**: simpler; instruments enter one by one and fade in.
  - **Verse**: moderate density.
  - **Chorus**: fuller, louder and higher.
  - **Bridge**: starts away from the tonic and contrasts with the rest.
  - **Breakdown**: only pads and drones.
  - **Build-Up**: density and velocity rise.
  - **Ending**: instruments drop out, velocity fades and the piece lands on a long tonic chord.
- Have the Pattern dice build songs in sections: Intro → Verse → Chorus → Bridge → Chorus → Ending.

## 4. Tracks
- Add an **instrument 🎲** on each track that picks a random patch suited to the track's role and the current mood.
- Add a **Clear** button on each track that deletes all of its MIDI.
- Add a **small chord button** next to the ♪ note-length button. It turns every note on the track into chords, using the same options as the main Chord button.
- Add **per-track FX knobs**: Reverb, Delay, Echo, Unison and Chorus, plus a 🎲 that randomizes them. Randomized values never go above **50%**.
- Clicking **VEL** in the lane under the notes switches it to **GATE**, where you drag to set each note's length as a percentage of the time until the next note. Click again to go back to velocity.
- Make the **Select All** toggle prominent in the toolbar, and give each track its own select checkbox.
- Add a **large Drag All** button that drags every MIDI track into the DAW as one multitrack file.

## 5. Notes and expression
- Generated melodic lines should often **stop short of the chord change**, leaving rests so echoes and delays can be heard. Pads should still sustain.
- Make **strum** spread notes further (up to a whole beat), and add a **Strum Ends** option:
  - Together: ends stay aligned.
  - Strummed: ends shift with the starts.
  - Reverse: ends release in the opposite order.
- Add more **Chord button options**: 6th, 9th, maj7, min7, add11, 6/9, quartal, 1st inversion, 2nd inversion, open spread, cluster and drop-2.
- **Arp/Motif assist and Chord mode now work on live MIDI input.** While you play a MIDI keyboard you hear the chords or arpeggios, and recording captures exactly what you heard.
- **Variation (A′)** should also re-voice pads, strings and chords. Previously it only changed melodic tracks, which was by design.
- **Naming:** new and saved loops get a random name that fits the mood, for example "Moss-Lit Glade" or "Gilded Banner".

## 6. Branding
- Draw a **dungeon gate (portcullis) emblem** next to the DUNGEON ROGUE logo.

## 7. Mixer tab with good gain staging
Add a **Mixer** tab with one channel strip per track and a master strip. Each channel has:
- **Input trim**: by default, instrument peaks land around −12 to −6 dBFS on the channel meter.
- **Fader**: defaults to 0 dB (unity), with pan, mute and solo.
- **Live peak and RMS meters** on every channel and on the master.
- **Parametric EQ, first in the chain**, with **presets for each instrument type** that carve out a space for each role:
  - High-pass at 80–120 Hz (12 or 24 dB/oct) on all non-bass instruments, and 30–40 Hz on bass and kick-like percussion.
  - A −2 to −4 dB narrow cut between 2.5 and 5 kHz on bright instruments.
  - A low-pass at 12–16 kHz on instruments that don't need air (bass, low synths). This also takes out tape hiss.
  - Gentle low-mid mud cuts, and complementary dips so the pads leave room for the melody.
- **Compressor, second in the chain**: ratio 3:1–4:1, attack 10–30 ms, release 50–100 ms, with the threshold set to give 2–4 dB of gain reduction on the loudest notes. Show a gain-reduction meter.
- **FX**: Reverb, Delay, Echo, Unison and Chorus, the same controls as on the track.

The **master strip** has:
- Trim, set so that the mix peaks around **−6 dBFS** before the master effects.
- **Dynamic EQ / multiband control**: tame low-end build-up (20–150 Hz) by 1–2 dB when kick and bass hit together, and duck harsh highs (2.5–6 kHz) by 1.5–3 dB only when they spike.
- A **limiter, last in the chain**, with the ceiling fixed at **−1.0 dBFS**. Its gain stays at 0 dB, so it only catches accidental peaks.
- A gain-reduction meter.

Also add:
- An **Auto Gain Stage** button that measures playback and sets each trim so its peaks hit about −9 dBFS.
- A **Reset EQ to role presets** button.

Offline renders and exports must use the same mixer chain, so exported audio matches what you hear.

## 8. Deliverables
- Move the project to the **Culdsteve/Dungeon-Rogue** repository.
- Update the README, re-render the audio examples, include new mood examples, and update the CI workflow so a pluginval-checked Windows build is published.
- Provide a download link to the Windows build.
