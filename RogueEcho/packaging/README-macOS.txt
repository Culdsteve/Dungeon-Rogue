ROGUE ECHO - dungeon echo motif generator (macOS, Universal)
=========================================================================

THE ROGUE ECHO STYLE
  Modelled on the Neutral Ambient 8 MIDI: each chord gets a 2-bar phrase. The chord's
  low note echoes fast, then the 5th of the key echoes (fast, then slowing), soft
  upper notes ring above, then a short pause. Roll the big dice for a new loop of
  about 30 seconds. Styles: Evolving (most variety), Neutral Ambient, Steady, Sparse.
  The dice often invents new chords, too.
  Sounds: 24 soft relaxing pads and 20 distant, mysterious piano & keys sounds
  (Synth tab > preset categories), plus all the Arpventcha sounds.
  Export: MIDI, MP3 and WAV buttons (Save As with the automatic file name).
  The other generator modes (Arpeggio, Motif, Theme, Groove, Phrase)
  are still in the mode drop-down.

One download for Apple silicon (M1/M2/M3/M4) and Intel Macs, macOS 10.13 or newer.

WHAT'S IN THE ZIP
  Rogue Echo.app        the standalone app
  Rogue Echo.vst3       VST3 instrument (Ableton Live, Reaper, Bitwig, Cubase, Studio One ...)
  Rogue Echo.component  Audio Unit instrument (Logic Pro, GarageBand, MainStage)

INSTALL
  1. Unzip (double-click the zip).
  2. App:        drag Rogue Echo.app into /Applications.
     VST3:       copy Rogue Echo.vst3 to  ~/Library/Audio/Plug-Ins/VST3/
     Audio Unit: copy Rogue Echo.component to  ~/Library/Audio/Plug-Ins/Components/
     (In Finder: Go > Go to Folder..., paste the path. Create the folder if it is missing.)
  3. Rescan plugins in your DAW. In Logic: Settings > Plug-in Manager.

FIRST START: "CANNOT BE OPENED" / "IS DAMAGED"
  This build is not signed with an Apple Developer ID, so macOS blocks it the first time.
  Easiest fix - open Terminal and run (for the copies you installed):
      xattr -dr com.apple.quarantine /Applications/Rogue Echo.app
      xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Rogue Echo.vst3
      xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Rogue Echo.component
  Or for the app only: try to open it once, then System Settings > Privacy & Security >
  scroll down > "Open Anyway".

MOBILE LAYOUT (new in 1.8)
  Click "Mobile" next to the logo for big-button pages across the top:
  Generator, SEQ, VST3, Synth, FX, Mixer, Batch. Click "Desktop Layout" on the
  Generator page to switch back. The choice is remembered.

QUICK START
  1. Press the big dice (or "New Arp / Motif").
  2. Press Play (or Space). LOOP / SINGLE chooses looping or one pass.
  3. MODE (above the style box): Arpeggio, Motif, Theme, Groove or Phrase.
     THEME writes a melody in a mood (Relaxing, Mysterious, Spooky, Suspense,
     Whimsical, Nostalgic, Scary, Happy, Sad).
  4. Standalone app: Options (top-left) > Audio/MIDI Settings to pick the audio
     output and tick your MIDI keyboard.
  5. Export: MIDI / MP3 / WAV buttons, or drag "DRAG MIDI" into your DAW.

USER FILES
  ~/Documents/Rogue Echo/  (Presets, Synth Presets, Instrument Templates, FX Templates, Exports, Batch)

- MIDI + MP3 button: one Save writes both files side by side with the same name (web: one .zip with both inside).
