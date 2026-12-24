#include "Generator.h"
#include <map>
#include "NameGenerator.h"
#include "ExtraModes.h"

namespace arp::Generator
{
juce::StringArray arpStyles()
{
    return { "Up", "Down", "Up-Down", "Down-Up", "Converge", "Cascade", "Broken", "Pendulum", "Random Walk", "Sparkle", "Harp Sweep", "Ostinato Pedal" };
}

juce::StringArray motifStyles()
{
    return { "Rising Call", "Falling Lament", "Arch", "Wave", "Question & Answer", "Ostinato", "Drone Bells", "Wanderer" };
}

juce::StringArray stylesFor (GenMode m)
{
    switch (m)
    {
        case GenMode::Arp:    return arpStyles();
        case GenMode::Motif:  return motifStyles();
        case GenMode::Theme:  return ExtraModes::moodNames();
        case GenMode::Groove: return ExtraModes::grooveNames();
        case GenMode::Phrase: return ExtraModes::phraseNames();
        case GenMode::Echo:   return echoStyles();
    }
    return arpStyles();
}

GenMode randomMode (juce::Random& r)
{
    juce::ignoreUnused (r);
    return GenMode::Echo;   // Rogue Echo always makes its echo motifs; the other modes stay in the drop-down
}

juce::StringArray modeNames() { return { "Arpeggio", "Motif", "Theme", "Groove", "Phrase", "Rogue Echo" }; }
juce::String modeShortName (GenMode m) { return juce::StringArray { "Arp", "Motif", "Theme", "Groove", "Phrase", "Echo" }[(int) m]; }

juce::StringArray echoStyles()
{
    return { "Evolving", "Neutral Ambient", "Steady", "Sparse" };
}

int barsForSeconds (double seconds, double bpm, double beatsPerBar)
{
    // Rogue Echo works in 2-bar phrases: an even number of bars
    const double phrases = seconds * juce::jmax (1.0, bpm) / 60.0 / juce::jmax (0.5, beatsPerBar) / 2.0;
    return 2 * juce::jlimit (1, 8, (int) std::round (phrases));
}

juce::StringArray echoProgressions()
{
    // one chord per 2-bar phrase; the first is the Neutral Ambient 8 file's own (E F C D E C in C major)
    return { "iii IV I ii iii I", "I V vi IV I V", "vi IV I V vi I", "I iii IV ii I V", "ii IV I vi ii I", "IV I V vi IV I",
             "I vi IV V", "I IV vi V", "vi V IV V", "I iii vi IV", "IV V iii vi", "I V IV IV", "ii V I vi", "I IV I V vi IV",
             "vi ii V I", "IV vi V I iii IV", "I ii iii IV V vi", "iii vi ii V I IV", "I V vi iii IV I IV V",
             "i VI III VII i VII", "i iv VI III i VII", "i VII VI VII i iv", "i VI VII i", "i iv v i", "i III VII VI",
             "VI VII i i", "i v VI III iv i iv v", "i VII VI v" };
}

int numMajorEchoProgressions() { return 19; }

static bool isDimIn (int d, const ScaleDef& sc)
{
    const int n = (int) sc.steps.size();
    return n == 7 && ((sc.steps[(size_t) ((d + 4) % 7)] - sc.steps[(size_t) (d % 7)] + 12) % 12) != 7;
}

bool progressionFits (const juce::String& oneChordPerPhrase, const ScaleDef& sc)
{
    for (int d : Theory::parseProgression (oneChordPerPhrase)) if (isDimIn (d, sc)) return false;
    return true;
}

juce::String walkProgression (juce::Random& r, bool minor, const ScaleDef& sc)
{
    // a walk over the chords that sound well in the scale (no diminished chords), one chord per phrase
    using Opts = std::vector<std::pair<int, int>>;
    static const std::map<int, Opts> maj { { 0, { {3,25},{4,20},{5,25},{1,15},{2,15} } }, { 1, { {4,40},{3,20},{5,20},{2,20} } },
        { 2, { {3,40},{5,40},{1,20} } }, { 3, { {0,35},{4,25},{1,15},{5,25} } }, { 4, { {0,40},{5,35},{3,25} } }, { 5, { {3,35},{1,25},{4,20},{2,20} } } };
    static const std::map<int, Opts> mnr { { 0, { {5,30},{3,20},{6,25},{2,25} } }, { 2, { {5,30},{6,35},{3,20},{0,15} } },
        { 3, { {0,35},{6,30},{5,20},{4,15} } }, { 4, { {0,40},{5,35},{3,25} } }, { 5, { {2,30},{6,35},{3,20},{0,15} } }, { 6, { {0,40},{2,35},{5,25} } } };
    const auto& W = minor ? mnr : maj;
    static const int lens[] = { 4, 4, 5, 6, 6, 8 };
    const int len = lens[r.nextInt (6)];
    int d = r.nextFloat() < 0.7f ? 0 : (minor ? (r.nextBool() ? 5 : 2) : (r.nextBool() ? 5 : 3));
    if (isDimIn (d, sc) || W.count (d) == 0) d = 0;
    std::vector<int> out { d };
    while ((int) out.size() < len)
    {
        Opts o;
        for (auto& e : W.at (W.count (d) ? d : 0)) if (! isDimIn (e.first, sc)) o.push_back (e);
        if (o.empty()) o.push_back ({ 0, 1 });
        int tot = 0; for (auto& e : o) tot += e.second;
        int x = r.nextInt (tot);
        for (auto& e : o) { if (x < e.second) { d = e.first; break; } x -= e.second; }
        out.push_back (d);
    }
    static const char* R[] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    juce::StringArray names;
    const int n = (int) sc.steps.size();
    for (int x : out)
    {
        juce::String name (R[x]);
        if (n == 7 && ((sc.steps[(size_t) ((x + 2) % 7)] - sc.steps[(size_t) x] + 12) % 12) == 3) name = name.toLowerCase();
        names.add (name);
    }
    return names.joinIntoString (" ");
}

juce::String phraseProgression (const juce::String& oneChordPerPhrase)
{
    juce::StringArray out, in;
    in.addTokens (oneChordPerPhrase, " ", "");
    in.removeEmptyStrings();
    for (auto& t : in) { out.add (t); out.add (t); }
    return out.joinIntoString (" ");
}

int rangeOctaves (float r) { return juce::jlimit (1, 4, 1 + (int) std::round (juce::jlimit (0.0f, 1.0f, r) * 3.0f)); }

namespace
{
    /** Chord-tone pool for a bar: diatonic chord on `degree` spread over the given octave span. */
    std::vector<int> chordPool (const Clip& c, int degree, int baseMidi, int octaves, bool sevenths)
    {
        auto chord = Theory::diatonicChord (c.scale(), degree, sevenths);
        std::vector<int> pool;
        for (int o = 0; o < octaves; ++o)
            for (auto iv : chord)
            {
                int p = baseMidi + iv + o * 12;
                while (p - baseMidi >= octaves * 12 + 1) p -= 12;
                if (p >= 0 && p <= 127) pool.push_back (p);
            }
        pool.push_back (baseMidi + chord[0] + octaves * 12); // top root caps the arc
        std::sort (pool.begin(), pool.end());
        pool.erase (std::unique (pool.begin(), pool.end()), pool.end());
        return pool;
    }

    int patternIndex (int style, int step, int n, juce::Random& walkRng, int& walkPos)
    {
        if (n <= 1) return 0;
        switch (style)
        {
            case 0: return step % n;                                   // up
            case 1: return n - 1 - (step % n);                         // down
            case 2: { const int p = 2 * (n - 1); const int s = step % p; return s < n ? s : p - s; } // up-down
            case 3: { const int p = 2 * (n - 1); const int s = step % p; return s < n ? n - 1 - s : s - (n - 1); }
            case 4: { const int s = step % n; return (s % 2 == 0) ? s / 2 : n - 1 - s / 2; } // converge
            case 5: { const int grp = step / 4, s = step % 4; return juce::jlimit (0, n - 1, ((grp * 2) % n) + 3 - s); } // cascade
            case 6: { static const int b[] = { 0, 2, 1, 3, 2, 4, 3, 1 }; return b[step % 8] % n; } // broken
            case 7: return (step % 2 == 0) ? 0 : 1 + ((step / 2) % (n - 1)); // pendulum
            case 8:
            {
                walkPos += walkRng.nextBool() ? 1 : -1;
                if (walkRng.nextFloat() < 0.15f) walkPos += walkRng.nextBool() ? 2 : -2;
                walkPos = juce::jlimit (0, n - 1, walkPos);
                return walkPos;
            }
            case 9: return walkRng.nextInt (n);                        // sparkle
            case 10: { const int p = n + 2; const int s = step % p; return juce::jmin (s, n - 1); } // harp sweep with rest
            case 11: { static const int o[] = { 0, 2, 1, 2, 0, 3, 1, 2 }; return o[step % 8] % n; }
            default: return step % n;
        }
    }

    double contour (int style, double t, juce::Random& r, double phrasePos)
    {
        using juce::MathConstants;
        switch (style)
        {
            case 0: return -0.8 + 1.6 * t + 0.15 * std::sin (t * 9.0);
            case 1: return 0.8 - 1.6 * t + 0.15 * std::sin (t * 7.0);
            case 2: return std::sin (t * MathConstants<double>::pi) * 1.4 - 0.6;
            case 3: return 0.8 * std::sin (t * MathConstants<double>::twoPi * 2.0);
            case 4: return phrasePos < 0.5 ? (-0.4 + phrasePos * 2.0) : (0.6 - (phrasePos - 0.5) * 2.4);
            case 5: return 0.3 * std::sin (t * MathConstants<double>::twoPi * 8.0);
            case 6: return (r.nextFloat() - 0.5) * 1.6;
            case 7: return 0.9 * std::sin (t * 5.3 + 1.0) * std::cos (t * 2.1);
            default: return 0.0;
        }
    }
}

/** Rogue Echo: in every bar, 4 consecutive different notes, then the last two notes echo at the same
    volume towards the end of the bar, then a short pause. The bar is cut into 8 steps:
        steps 0-3  the four notes      steps 4-5  echo of notes 3 and 4      steps 6-7  pause
    The four notes come from the bar's chord (or the scale for Stepwise), so the motif follows the
    progression while its shape (the style) repeats in every bar. */
/* Rogue Echo phrases, modelled on the NeutralAmbient8 MIDI: six phrase shapes of about 5 seconds, quantized to
   triplet 8ths (24 slots per 2-bar phrase) and cleaned of transcription glitches.
   Roles: L = the low note of the phrase's chord (fast echoes, then held), P = the 5th of the key (the echoing
   pivot), U0 / U1 / Um = soft upper notes: the octave, the 9th and the 7th. */
namespace
{
    enum Role { L, P, U0, U1, Um };
    struct TNote { int slot, len; Role role; int vel; };
    const std::vector<std::vector<TNote>>& phraseTemplates()
    {
        static const std::vector<std::vector<TNote>> t {
            { { 0,1,L,80 },{ 1,2,L,88 },{ 3,1,L,90 },{ 4,1,L,78 },{ 5,1,L,86 },{ 6,16,L,66 },                                   // A
              { 6,1,P,70 },{ 7,1,P,93 },{ 8,1,P,94 },{ 9,2,P,86 },{ 11,2,P,84 },{ 13,3,P,80 },{ 16,12,P,66 },
              { 0,16,U1,60 },{ 3,1,U0,55 },{ 4,2,U0,52 },{ 7,1,U0,55 },{ 8,2,U0,53 },{ 12,1,U0,60 },{ 17,1,U0,54 },{ 17,4,U1,48 } },
            { { 0,3,U1,52 },{ 0,1,L,76 },{ 1,1,L,84 },{ 3,3,L,80 },{ 3,3,U0,55 },{ 4,4,U1,56 },{ 6,3,U0,58 },                   // B
              { 6,1,P,74 },{ 7,1,P,95 },{ 8,1,P,94 },{ 9,3,P,80 },{ 11,1,P,92 },{ 12,12,P,70 },{ 7,15,L,58 },
              { 9,3,U1,48 },{ 10,5,U0,53 },{ 16,1,U0,46 },{ 19,1,U1,44 } },
            { { 0,3,U0,70 },{ 0,1,L,74 },{ 1,1,L,83 },{ 3,3,L,82 },{ 3,3,U0,58 },{ 6,2,U0,48 },{ 6,12,L,61 },                   // C
              { 6,1,P,74 },{ 7,1,P,92 },{ 8,1,P,83 },{ 9,1,P,79 },{ 10,3,P,85 },{ 12,4,P,81 },{ 17,5,P,69 },
              { 8,10,Um,58 },{ 18,2,U0,44 } },
            { { 0,2,U1,74 },{ 0,1,L,73 },{ 1,1,L,82 },{ 2,7,U1,70 },{ 3,1,U0,74 },{ 4,10,U0,62 },{ 6,1,L,70 },{ 10,2,L,48 },{ 14,2,L,49 },  // D
              { 6,1,P,62 },{ 7,1,P,91 },{ 8,1,P,87 },{ 9,2,P,76 },{ 11,1,P,86 },{ 12,3,P,76 },{ 16,8,P,68 },
              { 8,16,U1,58 },{ 15,3,U0,54 },{ 20,3,U0,47 } },
            { { 0,1,L,78 },{ 1,4,L,85 },{ 5,1,L,75 },{ 6,4,L,56 },{ 10,4,L,52 },{ 14,3,L,58 },{ 18,2,L,56 },                   // E
              { 0,6,U1,66 },{ 7,7,U1,56 },{ 14,7,U1,56 },{ 3,3,U0,70 },{ 6,14,U0,62 },{ 21,3,U0,52 },
              { 6,2,P,70 },{ 8,3,P,60 },{ 12,1,P,78 },{ 13,2,P,62 },{ 15,9,P,50 } },
        };
        return t;
    }
    const int fileOrder[6] = { 1, 4, 0, 2, 3, 0 };   // B E A C D A: the order of the phrases in the file
}

static void writeEcho (Clip& c, const GenParams& p, int, int, bool)
{
    const auto& sc = c.scale();
    const double bpb = c.beatsPerBar();
    const int bars = juce::jmax (2, (int) std::round (c.lengthBeats / bpb));
    const int phrases = juce::jmax (1, bars / 2);
    const double total = c.lengthBeats, slot = 2.0 * bpb / 24.0;
    const int style = juce::jlimit (0, echoStyles().size() - 1, p.style);    // Evolving, Neutral Ambient, Steady, Sparse
    static const float variationOf[] = { 0.65f, 0.35f, 0.25f, 0.55f };
    const float V = variationOf[style];
    const int tonic = 60 + c.key - (c.key > 6 ? 12 : 0);
    const int n = juce::jmax (1, (int) sc.steps.size());
    auto pitchOf = [&] (int deg) { return Theory::degreeToPitch (tonic, sc, deg); };
    auto fold = [] (int pt, int lo, int hi) { while (pt > hi) pt -= 12; while (pt < lo) pt += 12; return pt; };
    const double hold = 0.7 + juce::jlimit (0.0f, 1.0f, p.density) * 0.6;    // density: how long the held notes ring
    const float upperAmt = juce::jlimit (0.0f, 1.0f, p.range);                // range: how many soft upper sprinkles
    juce::Random r (p.seed * 7919 + 13);
    auto pickW = [&r] (std::initializer_list<std::pair<int, float>> o)
    {
        float tot = 0; for (auto& e : o) tot += juce::jmax (0.0f, e.second);
        float x = r.nextFloat() * tot;
        for (auto& e : o) { x -= juce::jmax (0.0f, e.second); if (x <= 0) return e.first; }
        return o.begin()->first;
    };
    int prev = -1;
    const int nT = (int) phraseTemplates().size();

    for (int ph = 0; ph < phrases; ++ph)
    {
        const double t0 = ph * 2.0 * bpb;
        const int deg = ((c.degreeAtBeat (t0 + 1.0e-3) % n) + n) % n;
        int tk = style == 2 ? 0 : style == 1 ? fileOrder[ph % 6] : -1;
        if (tk < 0) { do tk = r.nextInt (nT); while (tk == prev && nT > 1); }
        prev = tk;

        // ---- which notes play: inversions, chord-tone pivots and little upper melodies come with variation
        const int fifthDeg = n >= 5 ? (n == 7 ? 4 : 3) : n - 1;
        int lowP = fold (pitchOf (pickW ({ { deg, 1.0f }, { deg + 2, 0.45f * V }, { deg + 4, 0.35f * V } })), tonic - 7, tonic + 5);
        if (r.nextFloat() < 0.15f * V) lowP -= 12;
        const int pivP = fold (pitchOf (pickW ({ { fifthDeg, 1.2f - V }, { deg + 4, 0.6f * V }, { deg + 2, 0.35f * V }, { deg + n, 0.25f * V } })), lowP + 3, lowP + 14);
        std::vector<int> pool;
        for (int x : { n, n + 1, n - 1, deg + n, deg + 2 + n, deg + 4 + n })
        {
            const int q = fold (pitchOf (x), pivP + 2, pivP + 14);
            if (std::find (pool.begin(), pool.end(), q) == pool.end()) pool.push_back (q);
        }
        std::sort (pool.begin(), pool.end());
        const int fixedUp[3] = { fold (pitchOf (n), pivP + 1, pivP + 13), fold (pitchOf (n + 1), pivP + 1, pivP + 13), fold (pitchOf (n - 1), pivP + 1, pivP + 13) };
        int uIdx = r.nextInt ((int) pool.size()), uDir = r.nextBool() ? 1 : -1;
        const bool melodic = r.nextFloat() < 0.4f + 0.6f * V;

        // ---- how the phrase moves
        const bool swapRoles = r.nextFloat() < 0.3f * V;                     // the pivot echoes first, then the low note
        static const double rates[] = { 1.0, 0.75, 1.5, 1.25 };
        const double rate = rates[pickW ({ { 0, 2.0f - V }, { 1, 0.8f * V }, { 2, 0.7f * V }, { 3, 0.4f * V } })];
        const bool dropOne = r.nextFloat() < 0.35f * V, addOne = r.nextFloat() < 0.35f * V;
        struct X { double at; int len; Role role; int vel; };
        std::vector<X> tpl;
        for (auto& tn : phraseTemplates()[(size_t) tk]) tpl.push_back ({ (double) tn.slot, tn.len, tn.role, tn.vel });
        if (swapRoles) for (auto& x : tpl) x.role = x.role == L ? P : x.role == P ? L : x.role;
        for (Role role : { L, P })
        {
            double g0 = 1.0e9; bool any = false;
            for (auto& x : tpl) if (x.role == role && x.len < 4) { g0 = juce::jmin (g0, x.at); any = true; }
            if (! any) continue;
            for (auto& x : tpl) if (x.role == role) x.at = g0 + (x.at - g0) * rate;
            std::vector<size_t> shorts;
            for (size_t i = 0; i < tpl.size(); ++i) if (tpl[i].role == role && tpl[i].len < 4) shorts.push_back (i);
            std::sort (shorts.begin(), shorts.end(), [&] (size_t a, size_t b) { return tpl[a].at < tpl[b].at; });
            if (role == P && addOne && shorts.size() > 1)
            {
                auto a = tpl[shorts.back()], b = tpl[shorts[shorts.size() - 2]];
                tpl.push_back ({ a.at + (a.at - b.at) * 1.4, 1, role, juce::jmax (40, a.vel - 12) });
            }
            if (role == P && dropOne && shorts.size() > 3)
                tpl.erase (tpl.begin() + (long) shorts[1 + (size_t) r.nextInt ((int) shorts.size() - 2)]);
        }
        std::vector<X> kept;
        for (auto& x : tpl) if (x.at < 23.5) kept.push_back (x);
        std::stable_sort (kept.begin(), kept.end(), [] (const X& a, const X& b) { return a.at < b.at; });

        int pCount = 0;
        const int jit = (int) std::round (3 + 6 * V);
        for (auto& x : kept)
        {
            const bool isUpper = x.role >= U0, isShort = x.len < 4;
            const float coin = r.nextFloat();
            const int jitter = r.nextInt (2 * jit + 1) - jit;
            if (isUpper && isShort && coin > upperAmt) continue;
            if (style == 3 && ((isUpper && isShort) || (x.role == P && isShort && ++pCount > 4))) continue;
            const double t = t0 + std::round (x.at * 4.0) / 4.0 * slot;      // stays on a quarter-slot grid
            if (t >= total - 1.0e-6) continue;
            int pitch;
            if (! isUpper) pitch = x.role == L ? lowP : pivP;
            else if (melodic)
            {
                pitch = pool[(size_t) uIdx];
                uIdx += r.nextFloat() < 0.25f ? 0 : uDir;
                if (uIdx < 0 || uIdx >= (int) pool.size()) { uDir = -uDir; uIdx = juce::jlimit (0, (int) pool.size() - 1, uIdx + 2 * uDir); }
            }
            else pitch = fixedUp[x.role - U0];
            Note nt;
            nt.pitch = juce::jlimit (0, 127, pitch);
            nt.start = t;
            nt.length = isShort ? x.len * slot * 0.85 * juce::jmin (1.0, rate) : x.len * slot * hold;
            nt.velocity = juce::jlimit (0.24f, 0.87f, (float) (x.vel + jitter) / 127.0f);
            c.notes.push_back (nt);
        }
    }

    // Same pitch at the same moment: one note. A note is cut short where the same pitch plays again.
    std::sort (c.notes.begin(), c.notes.end(), [] (const Note& a, const Note& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
    std::vector<Note> merged;
    for (auto& nt : c.notes)
    {
        bool dup = false;
        for (auto& m : merged)
            if (m.pitch == nt.pitch && std::abs (m.start - nt.start) < 1.0e-6)
            { m.velocity = juce::jmax (m.velocity, nt.velocity); m.length = juce::jmax (m.length, nt.length); dup = true; break; }
        if (! dup) merged.push_back (nt);
    }
    for (size_t i = 0; i < merged.size(); ++i)
        for (size_t j = i + 1; j < merged.size(); ++j)
            if (merged[j].pitch == merged[i].pitch)
            {
                if (merged[j].start < merged[i].end()) merged[i].length = juce::jmax (slot * 0.5, merged[j].start - merged[i].start - 1.0e-4);
                break;
            }
    for (auto& nt : merged) if (nt.end() > total) nt.length = juce::jmax (slot * 0.5, total - nt.start - 1.0e-4);
    c.notes = std::move (merged);
}

static Clip generateBase (const Clip& context, const GenParams& p)
{
    Clip c = context;
    c.notes.clear();
    c.bass.clear();
    c.mode = p.mode;
    c.style = p.style;
    c.section = juce::jlimit (0, sectionNames().size() - 1, p.section);
    c.lengthBeats = juce::jlimit (1, 16, p.lengthBars) * c.beatsPerBar();
    c.grid = 0.25;

    // Three independent random streams so density changes add/remove notes but keep pitches & rhythm.
    juce::Random presence (p.seed * 7919 + 1), pitchR (p.seed * 104729 + 3), rhythmR (p.seed * 1299709 + 5);
    const float d = juce::jlimit (0.0f, 1.0f, p.density);
    const int octaves = rangeOctaves (p.range);
    const int base = c.rootMidi() - 12 * (octaves / 2) - (p.mode == GenMode::Arp ? 12 : 0);
    const bool sevenths = pitchR.nextFloat() < 0.5f;

    if (p.mode == GenMode::Echo)
    {
        writeEcho (c, p, c.rootMidi() - 12 * (octaves / 2), octaves, sevenths);
    }
    else if (p.mode == GenMode::Theme || p.mode == GenMode::Groove || p.mode == GenMode::Phrase)
    {
        if (p.mode == GenMode::Theme)       ExtraModes::writeTheme (c, p);
        else if (p.mode == GenMode::Groove) ExtraModes::writeGroove (c, p);
        else                                ExtraModes::writePhrase (c, p);
    }
    else if (p.mode == GenMode::Arp)
    {
        const double step = d < 0.25f ? 0.5 : 0.25;
        const double sustain = 0.9 + rhythmR.nextFloat() * 1.4;   // ambient arps ring over each other
        const float keep = d < 0.25f ? 0.55f + d * 1.8f : 0.45f + (d - 0.25f) * 0.75f;
        int walkPos = 0, stepIdx = 0;
        juce::Random walk (p.seed + 99);
        const int style = juce::jlimit (0, arpStyles().size() - 1, p.style);

        for (double t = 0.0; t < c.lengthBeats - 1.0e-9; t += step, ++stepIdx)
        {
            const int deg = c.degreeAtBeat (t);
            auto pool = chordPool (c, deg, base, octaves, sevenths);
            const int idx = patternIndex (style, stepIdx, (int) pool.size(), walk, walkPos);
            const float gate = presence.nextFloat();
            const bool downbeat = std::fmod (t, c.beatsPerBar()) < 1.0e-6;
            if (style == 10 && (stepIdx % ((int) pool.size() + 2)) >= (int) pool.size()) continue;
            if (! downbeat && gate > keep) continue;

            Note n;
            n.pitch = pool[(size_t) idx];
            n.start = t;
            n.length = step * sustain;
            const bool onBeat = std::fmod (t, 1.0) < 1.0e-6;
            n.velocity = juce::jlimit (0.2f, 1.0f, (downbeat ? 0.92f : onBeat ? 0.78f : 0.62f) + (pitchR.nextFloat() - 0.5f) * 0.1f);
            c.notes.push_back (n);

            // Very dense settings add 32nd-note grace sparkles.
            if (d > 0.85f && presence.nextFloat() < (d - 0.85f) * 3.0f && idx + 1 < (int) pool.size())
            {
                Note g = n;
                g.start = t + step * 0.5;
                g.length = step * 0.5;
                g.pitch = pool[(size_t) idx + 1];
                g.velocity *= 0.7f;
                c.notes.push_back (g);
            }
        }
        // Optional sustained bass root per bar for a fuller bed at higher density.
        if (d > 0.55f)
            for (int bar = 0; bar < c.numBars(); ++bar)
            {
                const double t = bar * c.beatsPerBar();
                Note n;
                n.pitch = base + Theory::diatonicChord (c.scale(), c.degreeAtBeat (t), false)[0];
                n.start = t;
                n.length = c.beatsPerBar();
                n.velocity = 0.55f;
                if (presence.nextFloat() < d) c.notes.push_back (n);
            }
    }
    else
    {
        const int style = juce::jlimit (0, motifStyles().size() - 1, p.style);
        const int degSpan = juce::jmax (4, (int) c.scale().steps.size() * octaves);
        const int rootDeg = Theory::pitchToDegree (c.rootMidi(), c.scale(), c.rootMidi());

        // Rhythm cells chosen by density (in beats). Sparse = long, floating notes.
        static const std::vector<std::vector<double>> sparse { { 2.0, 2.0 }, { 3.0, 1.0 }, { 1.5, 2.5 }, { 4.0 }, { 1.0, 3.0 } };
        static const std::vector<std::vector<double>> medium { { 1.0, 1.0, 2.0 }, { 1.5, 0.5, 1.0, 1.0 }, { 0.5, 0.5, 1.0, 2.0 }, { 1.0, 0.5, 0.5, 2.0 }, { 2.0, 1.0, 1.0 } };
        static const std::vector<std::vector<double>> dense { { 0.5, 0.5, 0.5, 0.5, 1.0, 1.0 }, { 0.25, 0.25, 0.5, 1.0, 0.5, 1.5 }, { 0.75, 0.25, 0.5, 0.5, 1.0, 1.0 }, { 0.5, 0.25, 0.25, 0.5, 0.5, 2.0 } };
        const auto& cells = d < 0.33f ? sparse : (d < 0.7f ? medium : dense);

        // Build a 1- or 2-bar rhythmic motif, then repeat it with development.
        std::vector<double> motifRhythm;
        const int cellsPerPhrase = juce::jmax (1, (int) std::round (c.beatsPerBar() * 2.0 / 4.0));
        for (int i = 0; i < cellsPerPhrase; ++i)
        {
            auto& cell = cells[(size_t) rhythmR.nextInt ((int) cells.size())];
            motifRhythm.insert (motifRhythm.end(), cell.begin(), cell.end());
        }

        double t = 0.0;
        size_t ri = 0;
        int prevDeg = rootDeg;
        const double phraseLen = c.beatsPerBar() * 2.0;
        while (t < c.lengthBeats - 1.0e-9)
        {
            const double dur = motifRhythm[ri % motifRhythm.size()];
            ++ri;
            const double frac = t / c.lengthBeats;
            const double phrasePos = std::fmod (t, phraseLen) / phraseLen;
            const double target = contour (style, frac, pitchR, phrasePos);
            int deg = rootDeg + (int) std::round (target * degSpan * 0.5);
            // Smooth melodic motion: limit leaps, prefer steps.
            const int leap = deg - prevDeg;
            if (std::abs (leap) > 4) deg = prevDeg + (leap > 0 ? 2 + pitchR.nextInt (3) : -2 - pitchR.nextInt (3));
            if (pitchR.nextFloat() < 0.25f) deg += pitchR.nextBool() ? 1 : -1;

            // Land on a chord tone on strong beats.
            const bool strong = std::fmod (t, 1.0) < 1.0e-6;
            if (strong)
            {
                auto chord = Theory::diatonicChord (c.scale(), c.degreeAtBeat (t), false);
                const int pitch = Theory::degreeToPitch (c.rootMidi(), c.scale(), deg);
                int best = pitch, bestD = 99;
                for (int o = -2; o <= 2; ++o)
                    for (auto iv : chord)
                    {
                        const int cand = c.rootMidi() + iv + o * 12;
                        if (std::abs (cand - pitch) < bestD) { bestD = std::abs (cand - pitch); best = cand; }
                    }
                deg = Theory::pitchToDegree (c.rootMidi(), c.scale(), best);
            }
            deg = juce::jlimit (rootDeg - degSpan / 2 - 2, rootDeg + degSpan / 2 + 2, deg);
            prevDeg = deg;

            const bool phraseEndRest = phrasePos > 0.8 && presence.nextFloat() > d + 0.2f;
            const float gate = presence.nextFloat();
            if (! phraseEndRest && (gate < 0.55f + d * 0.6f || strong))
            {
                Note n;
                n.pitch = Theory::degreeToPitch (c.rootMidi(), c.scale(), deg);
                n.start = t;
                n.length = juce::jmin (dur * (0.85 + rhythmR.nextFloat() * 0.6), c.lengthBeats - t);
                n.velocity = juce::jlimit (0.25f, 1.0f, (strong ? 0.85f : 0.68f) + (float) target * 0.08f);
                c.notes.push_back (n);

                if (style == 6 && strong)
                {
                    Note b = n; // drone bells: sparkling 5th/octave above
                    b.pitch = Theory::degreeToPitch (c.rootMidi(), c.scale(), deg + (pitchR.nextBool() ? 4 : 7));
                    b.velocity *= 0.6f;
                    b.length *= 0.5;
                    c.notes.push_back (b);
                }
            }
            t += dur;
        }

        // Soft drone / harmony under each bar, amount scaled by density.
        for (int bar = 0; bar < c.numBars(); ++bar)
        {
            const double bt = bar * c.beatsPerBar();
            if (presence.nextFloat() > 0.35f + d * 0.4f) continue;
            Note n;
            n.pitch = c.rootMidi() - 12 + Theory::diatonicChord (c.scale(), c.degreeAtBeat (bt), false)[0];
            n.start = bt;
            n.length = c.beatsPerBar();
            n.velocity = 0.45f;
            c.notes.push_back (n);
        }
    }

    c.clampToLength();
    juce::Random nameR (p.seed * 31 + 17);
    c.name = NameGenerator::generate (c, nameR);
    return c;
}

Clip variation (const Clip& src, juce::Random& rng)
{
    Clip c = src;
    std::vector<Note> out;
    const auto& sc = c.scale();
    const double g = c.grid > 0 ? c.grid : 0.25;
    const float intensity = 0.25f + rng.nextFloat() * 0.25f;

    for (auto n : src.notes)
    {
        n.selected = false;
        const float r = rng.nextFloat();
        if (r > intensity) { out.push_back (n); continue; }

        switch (rng.nextInt (6))
        {
            case 0: // neighbour tone
            {
                const int deg = Theory::pitchToDegree (c.rootMidi(), sc, n.pitch);
                n.pitch = Theory::degreeToPitch (c.rootMidi(), sc, deg + (rng.nextBool() ? 1 : -1));
                out.push_back (n);
                break;
            }
            case 1: // third/fifth leap
            {
                const int deg = Theory::pitchToDegree (c.rootMidi(), sc, n.pitch);
                n.pitch = Theory::degreeToPitch (c.rootMidi(), sc, deg + (rng.nextBool() ? 2 : -2) * (rng.nextBool() ? 1 : 2));
                out.push_back (n);
                break;
            }
            case 2: // split into two
            {
                if (n.length >= g * 2)
                {
                    Note a = n, b = n;
                    a.length = std::round (n.length / g / 2.0) * g;
                    b.start = n.start + a.length;
                    b.length = n.length - a.length;
                    const int deg = Theory::pitchToDegree (c.rootMidi(), sc, n.pitch);
                    b.pitch = Theory::degreeToPitch (c.rootMidi(), sc, deg + (rng.nextBool() ? 1 : -1));
                    b.velocity *= 0.85f;
                    out.push_back (a);
                    out.push_back (b);
                }
                else out.push_back (n);
                break;
            }
            case 3: // octave displacement
                n.pitch += rng.nextBool() ? 12 : -12;
                out.push_back (n);
                break;
            case 4: // rest (drop) — keep downbeats
                if (std::fmod (n.start, c.beatsPerBar()) < 1.0e-6) out.push_back (n);
                break;
            default: // rhythmic nudge on grid
                n.start = juce::jmax (0.0, n.start + (rng.nextBool() ? g : -g));
                out.push_back (n);
                break;
        }
    }
    c.notes = out;
    c.clampToLength();
    c.name = NameGenerator::generate (c, rng);
    return c;
}
juce::StringArray sectionNames()
{
    return { "Free", "Intro", "Verse", "Pre-Chorus", "Chorus", "Bridge", "Breakdown", "Build-Up", "Interlude", "Outro", "Ending" };
}

namespace
{
struct SectionShape
{
    float density = 1, range = 1;   // multipliers on the knobs
    float keepStart = 1, keepEnd = 1; // probability a note survives at the start / end of the clip
    float velStart = 0, velEnd = 0;   // velocity offset at the start / end
    int degreeShift = 0;              // in-scale contour shift
    float accent = 0;                 // extra velocity on downbeats
    double lengthMul = 1;             // note length multiplier
};

SectionShape shapeFor (int s)
{
    SectionShape x;
    switch ((Section) s)
    {
        case Section::Intro:     x.density = 0.6f;  x.range = 0.7f; x.keepStart = 0.45f; x.keepEnd = 1.0f; x.velStart = -0.25f; x.velEnd = -0.05f; break;
        case Section::Verse:     x.density = 0.8f;  x.range = 0.75f; x.velStart = -0.1f; x.velEnd = -0.1f; x.degreeShift = -1; break;
        case Section::PreChorus: x.density = 0.95f; x.keepStart = 0.6f; x.keepEnd = 1.0f; x.velStart = -0.12f; x.velEnd = 0.08f; break;
        case Section::Chorus:    x.density = 1.3f;  x.range = 1.25f; x.velStart = 0.08f; x.velEnd = 0.08f; x.accent = 0.12f; x.degreeShift = 2; break;
        case Section::Bridge:    x.density = 0.85f; x.range = 1.1f; x.velStart = -0.04f; x.velEnd = -0.04f; x.degreeShift = 2; break;
        case Section::Breakdown: x.density = 0.4f;  x.range = 0.6f; x.keepStart = 0.75f; x.keepEnd = 0.75f; x.velStart = -0.22f; x.velEnd = -0.22f; x.lengthMul = 2.0; break;
        case Section::BuildUp:   x.density = 1.25f; x.range = 1.0f; x.keepStart = 0.25f; x.keepEnd = 1.0f; x.velStart = -0.3f; x.velEnd = 0.15f; x.degreeShift = 1; break;
        case Section::Interlude: x.density = 0.7f;  x.range = 0.85f; x.velStart = -0.12f; x.velEnd = -0.12f; break;
        case Section::Outro:     x.density = 0.8f;  x.keepStart = 1.0f; x.keepEnd = 0.35f; x.velStart = -0.05f; x.velEnd = -0.3f; break;
        case Section::Ending:    x.density = 0.75f; x.keepStart = 0.9f; x.keepEnd = 0.3f; x.velStart = -0.05f; x.velEnd = -0.3f; break;
        default: break;
    }
    return x;
}
} // namespace

Clip generate (const Clip& context, const GenParams& p)
{
    if (p.mode == GenMode::Echo) return generateBase (context, p);   // the echo pattern is the same in every section
    if (p.section <= 0 || p.section >= sectionNames().size()) return generateBase (context, p);
    const auto x = shapeFor (p.section);
    auto q = p;
    q.density = juce::jlimit (0.0f, 1.0f, p.density * x.density);
    q.range = juce::jlimit (0.0f, 1.0f, p.range * x.range);
    Clip c = generateBase (context, q);
    if (c.notes.empty() || c.lengthBeats <= 0) return c;

    c.sortNotes();
    juce::Random r (p.seed * 7919 + p.section * 131 + 5);
    const auto& sc = c.scale();
    const double bpb = c.beatsPerBar();
    std::vector<Note> out;
    for (size_t i = 0; i < c.notes.size(); ++i)
    {
        Note n = c.notes[i];
        const float t = (float) juce::jlimit (0.0, 1.0, n.start / c.lengthBeats);
        const float keep = x.keepStart + (x.keepEnd - x.keepStart) * t;
        const float roll = r.nextFloat();
        if (i > 0 && roll > keep && p.mode != GenMode::Echo) continue;   // always keep the first note; Echo keeps its pattern
        if (x.degreeShift != 0)
        {
            const int deg = Theory::pitchToDegree (c.rootMidi(), sc, Theory::snapToScale (n.pitch, c.key, sc));
            n.pitch = juce::jlimit (0, 127, Theory::degreeToPitch (c.rootMidi(), sc, deg + x.degreeShift));
        }
        float v = n.velocity + x.velStart + (x.velEnd - x.velStart) * t;
        if (x.accent > 0 && std::abs (std::fmod (n.start + 1.0e-6, bpb)) < 2.0e-6) v += x.accent;
        n.velocity = juce::jlimit (0.12f, 1.0f, v);
        if (p.mode != GenMode::Echo) n.length = juce::jmin (n.length * x.lengthMul, c.lengthBeats - n.start);
        out.push_back (n);
    }
    c.notes = out;

    if ((Section) p.section == Section::Ending)
    {
        // Resolve: the last bar is a single long tonic (plus its octave below).
        const double lastBar = juce::jmax (0.0, c.lengthBeats - bpb);
        c.notes.erase (std::remove_if (c.notes.begin(), c.notes.end(), [lastBar] (const Note& n) { return n.start >= lastBar - 1.0e-9; }),
                       c.notes.end());
        for (auto& n : c.notes) n.length = juce::jmin (n.length, lastBar - n.start);
        Note tonic;
        tonic.pitch = c.rootMidi();
        tonic.start = lastBar;
        tonic.length = bpb;
        tonic.velocity = 0.55f;
        c.notes.push_back (tonic);
        Note low = tonic;
        low.pitch = c.rootMidi() - 12;
        low.velocity = 0.45f;
        c.notes.push_back (low);
    }
    c.clampToLength();
    return c;
}

std::vector<Note> makeBass (const Clip& c)
{
    std::vector<Note> out;
    if (c.lengthBeats <= 0) return out;
    const auto& sc = c.scale();
    const double bpb = c.beatsPerBar();
    // the pulse the bass can land on: dotted quarter in compound metres, else the beat
    const double pulse = (c.sig.den == 8 && c.sig.num % 3 == 0) ? 1.5 : (c.sig.den == 8 ? 1.0 : 4.0 / juce::jmax (1, c.sig.den));
    int lowestMelody = 127;
    for (auto& n : c.notes) lowestMelody = juce::jmin (lowestMelody, n.pitch);
    const int ceiling = juce::jlimit (40, 55, lowestMelody - 3);   // keep the bass under the melody

    auto fold = [ceiling] (int p)
    {
        while (p > ceiling) p -= 12;
        while (p < 28) p += 12;
        return p;
    };

    for (int bar = 0; bar < c.numBars(); ++bar)
    {
        const double b0 = bar * bpb, b1 = juce::jmin (c.lengthBeats, b0 + bpb);
        if (b1 <= b0 + 1.0e-9) break;
        const int deg = c.degreeAtBeat (b0 + 1.0e-3);
        const int rootP = Theory::degreeToPitch (c.rootMidi(), sc, deg);
        const int root = fold (rootP - 24);
        const int fifth = root + (Theory::degreeToPitch (c.rootMidi(), sc, deg + 4) - rootP);
        const int octave = root + 12 <= ceiling + 7 ? root + 12 : fifth;

        float velSum = 0; int velN = 0;
        std::vector<double> onsets { b0 };
        for (double t = b0 + pulse; t < b1 - 1.0e-6; t += pulse)
            for (auto& n : c.notes)
                if (n.start >= t - 0.02 && n.start < t + pulse * 0.5) { onsets.push_back (t); break; }
        for (auto& n : c.notes)
            if (n.start >= b0 - 1.0e-9 && n.start < b1 - 1.0e-9) { velSum += n.velocity; ++velN; }
        const float vel = juce::jlimit (0.3f, 0.95f, (velN > 0 ? velSum / (float) velN : 0.6f) * 0.92f);

        for (size_t i = 0; i < onsets.size(); ++i)
        {
            Note n;
            n.start = onsets[i];
            const double next = i + 1 < onsets.size() ? onsets[i + 1] : b1;
            n.length = juce::jmax (1.0 / 16.0, (next - n.start) * 0.95);
            n.pitch = i == 0 ? root : (i % 2 == 1 ? fifth : (i % 4 == 2 ? octave : root));
            n.pitch = juce::jlimit (0, 127, n.pitch);
            n.velocity = juce::jlimit (0.2f, 1.0f, i == 0 ? vel + 0.05f : vel - 0.06f);
            out.push_back (n);
        }
    }
    return out;
}

void applyRests (Clip& c, float amount, juce::int64 seed)
{
    amount = juce::jlimit (0.0f, 1.0f, amount);
    if (amount <= 0.0f || c.notes.empty()) return;
    c.sortNotes();
    juce::Random r (seed * 4093 + 77);
    std::vector<Note> kept;
    const float threshold = amount * 0.8f;     // 100 % still leaves about a fifth of the notes
    for (size_t i = 0; i < c.notes.size(); ++i)
    {
        const float roll = r.nextFloat();      // one roll per note: monotonic in `amount`
        if (i == 0 || roll >= threshold) kept.push_back (c.notes[i]);
    }
    c.notes = kept;
}

void applyLoopEnd (Clip& c, double beats)
{
    if (beats <= 1.0e-9) return;
    const double cut = c.lengthBeats - beats;
    c.notes.erase (std::remove_if (c.notes.begin(), c.notes.end(), [cut] (const Note& n) { return n.start >= cut - 1.0e-9; }),
                   c.notes.end());
}
} // namespace arp::Generator
