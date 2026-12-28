# Epic Royal Battle (VST3 / AU / app)

Royal fanfare and battle music generator: noble, epic brass, trumpets, horns, strings and thundering timpani,
medieval European in sound. Modelled on the **Silver Trumpet** MIDI (`source-silver-trumpet.mid`): tongued repeated
notes, leaps of a 5th, triplet runs, dotted fanfare rhythms and long held notes.

The same composer as the web app (https://culdsteve.github.io/Arpventcha/epic-royal-battle/), ported to C++:

- Five parts: **Trumpet**, **Brass**, **Strings**, **Low brass & bass**, **Timpani & drums** (kettle drums plus
  a synthesised field snare and cymbals: no taiko or toms).
- Song form: intro, theme, second theme, a bridge (War drums / Herald's call / Charge), full theme, finale; about 1.5 minutes
  (or 1 minute, 30 seconds, 16- and 8-bar loops).
- Styles: Royal fanfare, Battle charge, Noble anthem, Medieval march. Feels: Majestic, Marching, Fanfare, Heroic, Galloping.
  Ten time signatures.
- 43 sounds from the FluidR3 GM SoundFont (embedded as MP3, `Samples/`, made by `Tools/extract_samples.py`).
- Host sync, MIDI out (channels 1-5, drums on 10), Save MIDI / WAV / MP3, drag MIDI into the DAW, Endless mode.

Build: `cmake -S . -B build -DERB_BUILD_RENDER_TOOL=ON && cmake --build build --config Release`.
`ErbRender --selftest` tests the composer and every sound; `ErbRender demos` renders example songs.
CI: `.github/workflows/epic-royal-battle.yml` (Windows x64 zip, macOS universal zip, GitHub release `epic-royal-battle-1.0.N`).
