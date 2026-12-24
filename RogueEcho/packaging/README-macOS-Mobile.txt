ROGUE ECHO MOBILE - big-button layout for using Rogue Echo from a phone (macOS, Universal)
=====================================================================================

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

The same Rogue Echo instrument, but the plugin window always opens in the mobile layout:
page buttons across the top (Generator, SEQ, VST3, Synth, FX, Mixer, Batch) and large
buttons, dropdowns, knobs and text, so it is easy to use on an iPhone through a
remote-screen app such as StudioPort.

It has its own plugin ID, so it installs next to the regular Rogue Echo. In your DAW it
shows up as "Rogue Echo Mobile".

WHAT'S IN THE ZIP
  Rogue Echo Mobile.vst3       VST3 instrument (Ableton Live, Reaper, Bitwig, Cubase, Studio One ...)
  Rogue Echo Mobile.component  Audio Unit instrument (Logic Pro, GarageBand, MainStage)
  Rogue Echo Mobile.app        standalone app with the same layout

INSTALL
  VST3:       copy "Rogue Echo Mobile.vst3" to       ~/Library/Audio/Plug-Ins/VST3/
  Audio Unit: copy "Rogue Echo Mobile.component" to  ~/Library/Audio/Plug-Ins/Components/
  (In Finder: Go > Go to Folder..., paste the path. Create the folder if it is missing.)
  Then rescan plug-ins in your DAW (Logic: restart it).

  The plug-ins are not notarized. If macOS blocks them, run once in Terminal:
    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Rogue Echo Mobile.vst3"
    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Rogue Echo Mobile.component"

NEW IN 1.9
  - Nothing plays until you press Play, and Stop always stops (also while AUM / StudioPort /
    the DAW keeps its transport running).
  - MIDI / MP3 / WAV export: a Save As panel opens inside the plugin window with the Rogue Echo
    file name filled in (key, scale, BPM, mood, name). Pick a folder, press Save.
  - VST3 page: "Load AUv3..." and "Load AUv3 using AUM..." load AUv3 instruments.

TIPS
  - Make the plugin window taller than it is wide and the pages switch to a portrait
    layout (good for holding the phone upright); wider than tall gives the landscape layout.
  - "Desktop Layout" on the Generator page switches this instance to the classic layout;
    "Mobile" (top left) switches back. The choice is saved with your project.

- MIDI + MP3 button: one Save writes both files side by side with the same name (web: one .zip with both inside).
