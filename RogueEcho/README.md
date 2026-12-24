# Rogue Echo

**A dungeon echo-motif generator: Windows VST3 + app, Android app, and a Mac VST3/AU in the big-button mobile layout (for StudioPort on iPhone / iPad).**
It is built on the Arpventcha engine and lives next to Dungeon Rogue v2 in this repository.

The generator is modelled on the `NeutralAmbient8` MIDI in this repository. Each chord gets a **2-bar phrase**:
1. **the chord's low note echoes fast**, then holds;
2. **the 5th of the key echoes**, starting fast and slowing down;
3. **soft upper notes** ring above;
4. then a short pause.

A loop is about **30 seconds** (6 phrases at 92 bpm).

Sounds: 24 soft relaxing pads and 20 distant, mysterious piano and keyboard sounds, plus Arpventcha's sounds.
Export: MIDI, MP3 and WAV.

Styles: Evolving (a different phrase every time, the default), Neutral Ambient (the file's phrase shapes in order), Steady and Sparse.
The dice often invents new chord progressions too.

## Downloads

[All Rogue Echo releases](https://github.com/Culdsteve/Dungeon-Rogue/releases). Open the newest
`rogue-echo-1.0.N` release. It has:
- `RogueEcho-Windows-x64.zip`: `Rogue Echo.exe` (standalone) and `Rogue Echo.vst3`. Copy the `.vst3` to
  `C:\Program Files\Common Files\VST3\`.
- `RogueEcho-Mobile-macOS.zip`: Rogue Echo Mobile VST3 + AU + app. It always opens in the big-button layout.
- `RogueEcho-Android.apk`: Android 7.0 or newer.
- Example loops as `.mp3` + `.mid`, rendered by the same build.

## Everything else

Everything else works like Arpventcha 1.9:
- generator knobs and locks;
- piano roll with velocity and gate lanes;
- built-in synth, FX and mixer;
- loading VST3 / AUv3 instruments;
- patterns, batch export, Save As export with the automatic file name;
- desktop and mobile layouts.

[PROMPT.md](PROMPT.md) has the full specification.

- MIDI + MP3 button: one Save writes both files side by side with the same name (web: one .zip with both inside).
