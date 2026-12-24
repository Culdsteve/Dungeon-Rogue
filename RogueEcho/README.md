# Rogue Echo

**A dungeon echo-motif generator: Windows VST3 + app, Android app, and a Mac VST3/AU in the big-button mobile layout (for StudioPort on iPhone / iPad).**
It is built on the Arpventcha engine and lives next to Dungeon Rogue v2 in this repository.

Each bar plays **4 different notes**, then **the last two notes echo at the same volume** towards the end of the
bar, then there is **a short pause**. The same shape repeats in every bar and follows the chords. Every roll of
the dice makes a loop of about **30 seconds**.

```
step:   1    2    3    4    5    6    7    8
        A    C    E    G    E    G    .    .      <- bar 1 (Am)
        F    A    C    E    C    E    .    .      <- bar 2 (F) ...
```

The style sets the shape of the 4 notes: Rising, Falling, Arch, Valley, Stepwise, Leaping, Zigzag or Wander.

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
