#!/usr/bin/env bash
# Regenerates the audio examples with the built-in Dungeon Synth.
# Usage: examples/render_examples.sh path/to/dr_cli
set -euo pipefail
CLI="${1:-build/dr_cli}"
cd "$(dirname "$0")"
OUT=tmp_render
mkdir -p "$OUT" audio loops midi

render () {
  local name="$1"; shift
  "$CLI" new "$@" --name "$(echo "$name" | sed 's/_/ /g')" --out "$OUT/$name"
  mv "$OUT/$name.mp3" audio/; mv "$OUT/$name.mid" midi/; mv "$OUT/$name.drloop" loops/
}

render crypt_procession  --mood Crypt --seed 11 --scale Phrygian --key E --bpm 60 --ts 4/4 --progression "Tomb Procession" \
  --tracks "Pads/Strings::Crypt Choir,Melody::Ritual Bells,Bass::Catacomb Bass,Drone::Abyss Drone,Counter Melody::Monk Chant"
render enchanted_forest  --mood "Enchanted Forest" --seed 21 --scale Dorian --key A --bpm 72 --ts 4/4 --progression "Elder Forest" \
  --tracks "Arpeggio::Forest Harp,Melody::Ancient Flute,Pads/Strings::Velvet Shroud,Bass::Dungeon Sub"
render winter_keep       --mood "Winter Keep" --seed 31 --scale "Natural Minor" --key D --bpm 55 --ts 4/4 --progression "Frozen Keep" \
  --tracks "Pads/Strings::Frozen Pad,Melody::Moonlit Celesta,Drone::Ember Drone,Bass::Dungeon Sub,Counter Melody::Winter Strings"
render wizards_tower     --mood "Wizard's Tower" --seed 41 --scale "Harmonic Minor" --key C --bpm 80 --ts 4/4 --progression "Wizard's Study" \
  --tracks "Chords::Dark Harpsichord,Melody::Wizard Organ,Arpeggio::Rune Arp,Bass::Grim Cello Bass"
render throne_room       --mood "Throne Room" --seed 51 --scale "Natural Minor" --key G --bpm 66 --ts 4/4 --progression "Royal Decree" \
  --tracks "Pads/Strings::Castle Strings,Melody::Horn of the Keep,Bass::Catacomb Bass,Rhythm::Timpani Doom,Chords::Chapel Organ"
render celestial_ruins   --mood Celestial --seed 61 --scale Lydian --key F --bpm 50 --ts 4/4 --progression "Celestial Gate" \
  --tracks "Pads/Strings::Celestial Shimmer,Melody::Moonlit Celesta,Arpeggio::Fairy Ring Arp,Drone::Elven Glow"

# ---- v2 moods
render cheerful_village  --mood "Cheerful Village" --seed 71 --scale "Major (Ionian)" --key G --bpm 112 --ts 4/4 --progression "Maypole Dance" \
  --tracks "Chords::Village Lute,Melody::Pan Flute,Bass::Round Bass,Arpeggio::Glockenspiel,Rhythm::Hand Drum"
render mysterious_grotto --mood "Mysterious Grotto" --seed 81 --scale "Phrygian Dominant" --key E --bpm 70 --ts 4/4 --progression "Hidden Door" \
  --tracks "Pads/Strings::Grotto Mist,Arpeggio::Crystal Drip,Melody::Riddle Harp,Bass::Dungeon Sub,Drone::Oracle Glass"
render nostalgic_hearth  --mood "Nostalgic Hearth" --seed 91 --scale "Major (Ionian)" --key D --bpm 78 --ts 4/4 --progression "Old Photograph" \
  --tracks "Chords::Tape Keys,Melody::Faded Flute,Pads/Strings::Memory Pad,Bass::Round Bass"
render epic_quest        --mood "Epic Quest" --seed 111 --scale "Natural Minor" --key D --bpm 96 --ts 4/4 --progression "Call to Arms" \
  --tracks "Pads/Strings::Epic Strings,Melody::Heroic Horn,Bass::Catacomb Bass,Rhythm::Thunder Timpani,Chords::Brass Section"
render dreamy_clouds     --mood "Dreamy Clouds" --seed 121 --scale Lydian --key C --bpm 62 --ts 4/4 --progression "Cloud Drift" \
  --tracks "Pads/Strings::Dream Pad,Arpeggio::Kalimba,Melody::Cloud Bells,Drone::Silk Pad"

# a full song pattern: Intro > Verse > Chorus > Bridge > Chorus > Ending, built from two epic loops
"$CLI" new --mood "Epic Quest" --seed 201 --scale "Natural Minor" --key D --bpm 92 --ts 4/4 --progression "Siege of Dawn" \
  --tracks "Pads/Strings::Epic Strings,Melody::Heroic Horn,Bass::Catacomb Bass,Rhythm::Thunder Timpani" --name "Siege of Dawn" --out "$OUT/ea"
"$CLI" new --mood "Epic Quest" --seed 202 --scale "Natural Minor" --key D --bpm 92 --ts 4/4 --progression "Hero's Oath" \
  --tracks "Pads/Strings::Heroic Choir,Melody::Brass Section,Bass::Catacomb Bass,Arpeggio::Rune Arp" --name "Hero's Oath" --out "$OUT/eb"
"$CLI" pattern "$OUT/ea.drloop" "$OUT/eb.drloop" --seed 9 --blocks 6 --out "$OUT/epic_song_sections"
mv "$OUT/epic_song_sections.mp3" audio/; mv "$OUT/epic_song_sections.mid" midi/; mv "$OUT/epic_song_sections.drpat" loops/

# a full ~2 minute pattern built from three crypt loops
"$CLI" new --mood Crypt --seed 101 --scale "Natural Minor" --key D --bpm 64 --ts 4/4 --progression "Crypt Descent" \
  --tracks "Pads/Strings::Cathedral Ah,Melody::Ancient Flute,Bass::Catacomb Bass,Drone::Abyss Drone" --name "Crypt A" --out "$OUT/pa"
"$CLI" new --mood Crypt --seed 102 --scale "Natural Minor" --key D --bpm 64 --ts 4/4 --progression "Lament Bass" \
  --tracks "Pads/Strings::Crypt Choir,Melody::Ritual Bells,Bass::Catacomb Bass,Counter Melody::Shadow Oboe" --name "Crypt B" --out "$OUT/pb"
"$CLI" new --mood Crypt --seed 103 --scale "Natural Minor" --key D --bpm 64 --ts 4/4 --progression "Haunted Hall" \
  --tracks "Pads/Strings::Mellotron Mist,Arpeggio::Glass Lute,Bass::Grim Cello Bass,Melody::Bone Whistle" --name "Crypt C" --out "$OUT/pc"
"$CLI" pattern "$OUT/pa.drloop" "$OUT/pb.drloop" "$OUT/pc.drloop" --seed 7 --blocks 4 --out "$OUT/crypt_pattern_full"
mv "$OUT/crypt_pattern_full.mp3" audio/; mv "$OUT/crypt_pattern_full.mid" midi/; mv "$OUT/crypt_pattern_full.drpat" loops/
rm -rf "$OUT"
