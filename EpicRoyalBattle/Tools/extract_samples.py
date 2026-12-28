"""Extracts the recorded notes Epic Royal Battle plays from the FluidR3 General MIDI SoundFont (MIT licence), as served
for MIDI.js (https://github.com/gleitz/midi-js-soundfonts): one MP3 note every three semitones over each instrument's
playing range. Usage: python3 extract_samples.py <folder with the *-mp3.js files> <output folder>"""
import base64, json, os, sys
NAMES = {19: "church_organ", 40: "violin", 41: "viola", 42: "cello", 43: "contrabass", 44: "tremolo_strings", 45: "pizzicato_strings",
         46: "orchestral_harp", 47: "timpani", 48: "string_ensemble_1", 49: "string_ensemble_2", 52: "choir_aahs", 53: "voice_oohs",
         56: "trumpet", 57: "trombone", 58: "tuba", 59: "muted_trumpet", 60: "french_horn", 61: "brass_section", 68: "oboe", 70: "bassoon", 109: "bagpipe"}
# MIDI range each instrument is played over (after its octave shift), from the parts it can be chosen for
RANGE = {19: (33, 82), 40: (36, 92), 41: (36, 90), 42: (24, 90), 43: (24, 66), 44: (36, 90), 45: (24, 90), 46: (36, 90), 47: (30, 64),
         48: (33, 92), 49: (33, 90), 52: (33, 90), 53: (33, 82), 56: (33, 92), 57: (24, 82), 58: (24, 70), 59: (48, 92), 60: (24, 82),
         61: (24, 92), 68: (48, 92), 70: (24, 66), 109: (48, 92)}
NOTE = ["C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"]
name = lambda m: NOTE[m % 12] + str(m // 12 - 1)
src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
total = 0
for gm, fn in NAMES.items():
    t = open(os.path.join(src, fn + "-mp3.js")).read()
    a = t.index("{", t.rindex("MIDI.Soundfont.")); b = t.rindex("}")
    body = t[a:b + 1].rstrip()
    if body.endswith(",}"): body = body[:-2] + "}"
    import re
    body = re.sub(r",\s*}$", "}", body)
    data = json.loads(body)
    lo, hi = RANGE[gm]
    for m in range(lo - lo % 3, hi + 1, 3):
        for d in (0, 1, -1, 2, -2):          # the nearest recorded note
            if name(m + d) in data:
                uri = data[name(m + d)]; raw = base64.b64decode(uri[uri.index(",") + 1:])
                out = os.path.join(dst, f"s{gm}_{m + d}.mp3")
                if not os.path.exists(out):
                    open(out, "wb").write(raw); total += len(raw)
                break
print("bytes", total, "files", len(os.listdir(dst)))
