EPIC ROYAL BATTLE - royal fanfare & battle music generator (macOS, Apple silicon + Intel)
=====================================================================

Noble, royal, epic music for trumpet, brass, strings, low brass and thundering
timpani, modelled on the Silver Trumpet MIDI (tongued repeated notes, leaps of
a 5th, triplet runs, dotted fanfare rhythms, long held notes). Every song has an
intro, a theme, a second theme in another key, a bridge (War drums, Herald's
call or Charge), the full theme and a finale: about 1.5 minutes.
Styles: Royal fanfare, Battle charge, Noble anthem, Medieval march.
Rhythm feels: Majestic, Marching, Fanfare, Heroic, Galloping charge.
Instruments are medieval European: trumpets, horns, trombones, tuba, bowed
strings, harp, choir, organ, war pipes, kettle drums (timpani), field snare
and cymbals. The sounds are recorded instruments (FluidR3 General MIDI).

APP
  Open "Epic Royal Battle.app". The build is ad-hoc signed, so the first time
  right-click (Control-click) it > Open > Open. If macOS still refuses, run:
      xattr -dr com.apple.quarantine "/path/to/Epic Royal Battle.app"
  Settings (Options, top-left): audio output and MIDI output.

PLUGINS
  Copy "Epic Royal Battle.component" (Audio Unit) to ~/Library/Audio/Plug-Ins/Components/
  and "Epic Royal Battle.vst3" to ~/Library/Audio/Plug-Ins/VST3/
  (Finder > Go > Go to Folder...). If needed, remove the quarantine flag
  the same way as for the app. Rescan plugins in your DAW (Logic: restart it).
  With "Sync to host" on, it plays along with your DAW's transport and tempo.
  It also outputs MIDI: parts on channels 1-5, field drums on channel 10.

QUICK START
  New song   - a new key, style, time signature and tempo.
  Prev/Next  - go back and forth through the songs you have made.
  Endless    - when a song ends, the next one is written and played.
  Shuffle instruments - new sounds for every part.
  Change Key, Style, Rhythm feel, Time, Length, Tempo, Trumpet activity,
  Trumpet flourishes or Variety and the song is rewritten.
  Click the piano roll to jump to a bar.
  Save MIDI / Save WAV / Save MP3, or drag "Drag MIDI" into your DAW.
