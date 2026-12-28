#include "Song.h"
#include <map>
#include <functional>
#include <algorithm>
#include <cmath>

namespace erb
{
namespace
{
// ---------------------------------------------------------------- random numbers (mulberry32, as in the web app)
struct Rng
{
    uint32_t a;
    explicit Rng (uint32_t s) : a (s) {}
    double operator()()
    {
        a += 0x6D2B79F5u; uint32_t t = a;
        t = (t ^ (t >> 15)) * (t | 1u);
        t ^= t + (t ^ (t >> 7)) * (t | 61u);
        return (double) (t ^ (t >> 14)) / 4294967296.0;
    }
};
int ri (Rng& r, int n) { return (int) std::floor (r() * n); }
template <typename T> T pickW (Rng& r, const std::vector<std::pair<T, double>>& o)
{
    double tot = 0; for (auto& x : o) tot += std::max (0.0, x.second);
    double x = r() * tot;
    for (auto& e : o) { x -= std::max (0.0, e.second); if (x <= 0) return e.first; }
    return o[0].first;
}
int mod12 (int p) { return ((p % 12) + 12) % 12; }

struct Chord { int root; char q; double at, len; };
using Prog = std::vector<std::vector<std::pair<int, char>>>;
Prog parseProg (const std::string& txt)
{
    Prog out;
    for (auto& bar : juce::StringArray::fromTokens (juce::String (txt), "|", ""))
    {
        std::vector<std::pair<int, char>> b;
        for (auto& c : juce::StringArray::fromTokens (bar.trim(), " ", ""))
            if (c.isNotEmpty()) b.push_back ({ c.getIntValue(), (char) c.getLastCharacter() });
        out.push_back (b);
    }
    return out;
}
std::array<int, 3> pcs (int root, char q) { return { mod12 (root), mod12 (root + (q == 'm' ? 3 : 4)), mod12 (root + 7) }; }
bool has (const std::array<int, 3>& t, int pc) { return std::find (t.begin(), t.end(), pc) != t.end(); }

const std::map<std::string, std::vector<int>> MODES = {
    { "maj", { 0,2,4,5,7,9,11 } }, { "lyd", { 0,2,4,6,7,9,11 } }, { "mix", { 0,2,4,5,7,9,10 } },
    { "min", { 0,2,3,5,7,8,10 } }, { "dor", { 0,2,3,5,7,9,10 } }, { "hmin", { 0,2,3,5,7,8,11 } } };
const std::map<std::string, std::vector<std::string>> RELATED = {
    { "min", { "hmin", "dor", "maj" } }, { "dor", { "min", "hmin", "mix" } }, { "hmin", { "min", "dor", "maj" } },
    { "maj", { "mix", "min", "lyd", "dor" } }, { "mix", { "maj", "min", "dor" } }, { "lyd", { "maj", "mix", "min" } } };
bool isMinor (const std::string& m) { return m == "min" || m == "dor" || m == "hmin"; }

const std::map<std::string, std::vector<std::string>> BANK = {
    { "A", { "0M|5M|0M|7M|0M|5M|7M|0M", "0M|8M|10M|0M|0M|8M|10M 7M|0M", "0M|10M|5M|0M|0M|10M|5M 7M|0M", "0M|4m|5M|7M|0M|4m|5M 7M|0M",
             "0M|9m|5M|7M|0M|9m|2m 7M|0M", "0M|5M|9m|7M|0M|5M|2m 7M|0M", "0M|7M|9m|5M|0M|7M|5M 7M|0M", "0M 5M|0M 7M|0M 5M|7M|0M 5M|0M 7M|5M 7M|0M",
             "0M|3M|5M|0M|0M|3M|5M 7M|0M", "0M|0M|5M|5M|8M|10M|7M|0M", "5M|0M|5M|0M|2m|9m|5M 7M|0M", "0M|2M|5M|0M|0M|2M|7M|0M",
             "0M|10M|0M|10M|8M|10M|7M|0M", "0M 7M|9m 4m|5M 0M|2m 7M|0M 7M|9m 4m|5M 7M|0M", "8M|10M|0M|0M|8M|10M|5M 7M|0M", "0M|4M|9m|5M|0M|4M|5M 7M|0M" } },
    { "A_m", { "0m|8M|10M|0m|0m|8M|10M|0m", "0m|10M|8M|7M|0m|10M|8M 7M|0m", "0m|5m|7M|0m|0m|5m|7M|0m", "0m|3M|10M|5m|0m|3M|7M|0m",
               "0m|10M|0m|10M|8M|10M|7M|0m", "0m|0m|8M|8M|3M|3M|10M 7M|0m", "0m 10M|8M 7M|0m 10M|8M 7M|0m 3M|10M 5m|8M 7M|0m", "5m|0m|5m|0m|8M|10M|7M|0m",
               "0m|7m|8M|5m|0m|3M|10M 7M|0m", "0m|5M|0m|5M|10M|5M|7M|0m", "0m|1M|0m|10m|0m|1M|10m 7M|0m", "0m|8M|3M|10M|0m|8M|10M 7M|0m",
               "0m|3M|5m|7M|0m|3M|5m 7M|0m", "8M|10M|0m|0m|8M|10M|7M|0m" } },
    { "B", { "0m|8M|5m|10M|0m|8M|3M|7M", "0m|10M|8M|7M|0m|10M|8M 10M|0m", "0m|5m|10M|3M|8M|5m|7M|7M", "0m 3M|10M 5m|0m 3M|8M 7M|0m 3M|10M 5m|8M 10M|0m",
             "0m|0m|8M|8M|5m|5m|7M|7M", "5m|10M|3M|8M|5m|7M|0m|7M", "0m|3M|8M|10M|0m|3M|5m 7M|0m", "0m 10M|8M 10M|0m 10M|8M 7M|0m 10M|8M 10M|5m 7M|0m",
             "8M|10M|0m|0m|8M|10M|7M|7M", "0m|8M|10M|0m|0m|8M|10M|7M", "0m|1M|0m|1M|10m|8M|7M|7M" } },
    { "B_m", { "0M|5M|0M|7M|0M|5M|7M|0M", "0M|8M|10M|0M|0M|8M|10M|0M", "0M|10M|5M|0M|0M|10M|5M 7M|0M", "5M|0M|5M|7M|5M|0M|2m 7M|0M",
               "0M|4m|5M|7M|0M|4m|5M 7M|0M", "0M|9m|5M|7M|0M|9m|5M 7M|0M" } },
    { "drums", { "0m|0m|8M|7M", "0m|10M|0m|10M", "0m|8M|0m|7M", "0m|0m|0m|0m", "0m|1M|0m|1M" } },
    { "call", { "7M|7M|0M|0M", "0M|0M|7M|7M", "5M 7M|0M|5M 7M|7M", "0M|10M|0M|7M", "0M|5M|0M|7M" } },
    { "call_m", { "7M|7M|0m|0m", "0m|0m|7M|7M", "8M 10M|0m|8M 10M|7M", "0m|10M|0m|7M" } },
    { "rise", { "5m 10M|10M 10m|10M 7m|7M", "8M 10M|8M 10M|7M|7M", "5m|10M|7M|7M", "3M 10M|8M 10M|5m 7M|7M", "0m|10M|8M|7M" } },
    { "intro", { "0M|5M|0M|7M", "0M|0M|0M|0M", "5M|0M|5M|7M", "0M|10M|5M|7M", "8M|10M|8M|10M", "0M|0M|7M|7M", "0M|5M|0M|5M" } },
    { "intro_m", { "0m|8M|10M|7M", "0m|0m|0m|0m", "0m|5m|0m|7M", "8M|10M|8M|7M", "0m|10M|8M|7M", "0m|0m|7M|7M" } },
    { "outro", { "8M|10M|0M", "5M|7M|0M", "5M|5M 7M|0M", "0M|5M|0M", "8M|8M 10M|0M", "10M|5M|0M", "5M|10M|0M" } },
    { "outro_m", { "8M|10M|0m", "5m|7M|0m", "8M|7M|0m", "10M|8M|0m", "8M|8M 10M|0m" } } };

enum { FL_CALL = -1, FL_TAG = -2 };
struct Kind
{
    juce::String name; std::string at; int fl; std::string br, st, bs, tp; double dyn; char mel = 0;
    bool crash = false, run = false, cresc = false, end = false; std::string snare;
};
Kind kindOf (const std::string& k)
{
    Kind d;
    if (k == "intro") d = { "Intro", "home", 0, "swell", "trem", "pedal", "intro", 0.72 };
    else if (k == "A") d = { "Theme", "home", 2, "late", "feel", "walk", "feel", 0.84, 'A' };
    else if (k == "A2") { d = { "Theme", "home", 2, "feel", "ostinato", "walk", "feel", 0.9, 'A' }; d.crash = true; }
    else if (k == "B") { d = { "Second theme", "far", 2, "stab", "ostinato", "gallop", "battle", 0.96, 'B' }; d.run = d.crash = true; }
    else if (k == "drums") { d = { "War drums", "far", 0, "fanfare", "ostinato", "pedal", "battle", 0.88 }; d.cresc = true; d.snare = "battle"; }
    else if (k == "call") { d = { "Herald's call", "home", FL_CALL, "answer", "trem", "pedal", "pedal", 0.82 }; d.cresc = true; }
    else if (k == "rise") { d = { "Charge", "far", 2, "stab", "gallop", "run", "gallop", 0.95, 'C' }; d.cresc = true; }
    else if (k == "Af") { d = { "Theme, full", "home", 3, "hold", "feel", "walk", "feel", 1.0, 'A' }; d.run = d.crash = true; }
    else { d = { "Finale", "home", FL_TAG, "hold", "trem", "half", "end", 0.92 }; d.end = true; }
    return d;
}

const double PLAN_SEC[] = { 90, 60, 30 };

std::vector<std::pair<std::string, int>> buildForm (Rng& rc, int lenIdx, double bpb, const Settings& S)
{
    if (lenIdx == 3) return { { "A", 8 }, { "Af", 8 } };
    if (lenIdx == 4) return { { "A", 8 } };
    const int maxBars = std::max (8, (int) std::floor (PLAN_SEC[lenIdx] * S.bpm / 60.0 / bpb));
    const int st = S.style;
    const std::string bridge = pickW<std::string> (rc, { { "drums", st == 1 || st == 3 ? 1.6 : 0.9 }, { "call", st == 0 ? 1.6 : 0.8 }, { "rise", st == 1 ? 1.4 : 1.0 } });
    using V = std::vector<std::string>;
    V T = pickW<V> (rc, { { V { "intro", "A", "B", "A2", bridge, "Af", "outro" }, 3 }, { V { "intro", "A", "A2", "B", "Af", "outro" }, 2 },
                          { V { "intro", "A", "B", bridge, "Af", "outro" }, 1.5 }, { V { "intro", "A", "B", "A2", "B", "Af", "outro" }, 1.2 },
                          { V { "intro", "A", bridge, "A2", "B", "Af", "outro" }, 1 } });
    std::map<std::string, int> len { { "intro", 2 + ri (rc, 3) }, { "outro", 2 + ri (rc, 2) }, { "A", 8 }, { "A2", 8 }, { "Af", 8 }, { "B", 8 },
                                     { "drums", 4 }, { "call", 4 + 2 * ri (rc, 2) }, { "rise", 4 } };
    if (bpb <= 2.5) for (auto& e : len) e.second *= 2;
    auto bars = [&] { int a = 0; for (auto& k : T) a += len[k]; return a; };
    if (lenIdx == 2) { T = { "intro", "A", "outro" }; len["intro"] = 1 + ri (rc, 2); len["outro"] = 2; if (bpb <= 2.5) { len["intro"] *= 2; len["outro"] *= 2; } }
    auto count = [&] (const std::string& k) { return (int) std::count (T.begin(), T.end(), k); };
    auto body = [&] { int n = 0; for (auto& x : T) if (x != "intro" && x != "outro") ++n; return n; };
    auto dropOne = [&] {
        for (auto& k : V { bridge, "A2", "B" })
        {
            int i = -1; for (int j = (int) T.size() - 1; j >= 0; --j) if (T[(size_t) j] == k) { i = j; break; }
            if (i > 0 && (k != "B" || count ("B") > 1 || body() > 2) && body() > 2)
            {
                V t2 = T; t2.erase (t2.begin() + i);
                bool bb = false; for (size_t j = 0; j + 1 < t2.size(); ++j) if (t2[j] == "B" && t2[j + 1] == "B") bb = true;
                if (bb) continue;
                T.erase (T.begin() + i); return true;
            }
        }
        return false; };
    const int half4 = bpb <= 2.5 ? 8 : 4;
    while (bars() > maxBars)
    {
        if (len["intro"] > 2) { len["intro"]--; continue; }
        if (len["outro"] > 2) { len["outro"]--; continue; }
        if (dropOne()) continue;
        if (len["intro"] > 1) { len["intro"]--; continue; }
        if (len["A"] > half4) { len["A"] = len["A2"] = len["Af"] = len["B"] = len["A"] / 2; continue; }
        auto it = std::find (T.begin(), T.end(), "intro"); if (it != T.end()) { T.erase (it); continue; }
        break;
    }
    if (lenIdx <= 1)
    {
        int add = 0;
        while (bars() + len["B"] <= maxBars && add < 4)
        {
            auto it = std::find (T.begin(), T.end(), "Af"); if (it == T.end()) break;
            const std::string k = (it != T.begin() && *(it - 1) == "B") ? "A2" : "B";
            T.insert (it, k); add++;
        }
        if (std::find (T.begin(), T.end(), bridge) == T.end() && bars() + len[bridge] <= maxBars)
        { auto it = std::find (T.begin(), T.end(), "Af"); if (it != T.end()) T.insert (it, bridge); }
        while (bars() + 1 <= maxBars && len["intro"] < 4) len["intro"]++;
    }
    std::vector<std::pair<std::string, int>> out;
    for (auto& k : T) out.push_back ({ k, len[k] });
    return out;
}

struct Cell { std::vector<std::pair<double, double>> p; std::array<double, 5> w {}; double first = 0; bool rep = false, span = false, busy = false, tie = false, h = false, x = false, sk = false; };
Cell C (std::vector<std::pair<double, double>> p, std::array<double, 5> w, double first = 0) { Cell c; c.p = std::move (p); c.w = w; c.first = first; return c; }
} // namespace

// ---------------------------------------------------------------- menus
const juce::StringArray& keyNames() { static juce::StringArray a { "C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B" }; return a; }
const juce::StringArray& styles() { static juce::StringArray a { "Royal fanfare", "Battle charge", "Noble anthem", "Medieval march" }; return a; }
const juce::StringArray& styleShort() { static juce::StringArray a { "Fanfare", "Battle", "Anthem", "March" }; return a; }
const juce::StringArray& journeys() { static juce::StringArray a { "Relative minor / major", "Up a 4th", "Down a step", "Up a minor 3rd", "Down a major 3rd", "Up a step", "A tritone away", "Stays home" }; return a; }
static const int JOFF[] = { 999, 5, -2, 3, -4, 2, 6, 0 };
const juce::StringArray& lengths() { static juce::StringArray a { "1.5 minutes", "1 minute", "30 seconds", "16-bar loop", "8-bar loop" }; return a; }
const juce::StringArray& feels() { static juce::StringArray a { "Majestic (long notes)", "Marching", "Fanfare (triplets & dotted)", "Heroic (syncopated)", "Galloping charge" }; return a; }
const std::vector<int>& meterOrder() { static std::vector<int> a { 4, 3, 2, 6, 12, 9, 5, 7, 10, 11 }; return a; }
const Meter& meter (int sig)
{
    static const std::map<int, Meter> M = {
        { 4, { "4/4", { 4, 4, 4, 4 }, 8, 4, 2 } }, { 3, { "3/4", { 4, 4, 4 }, 8, 3, 2 } }, { 2, { "2/4", { 4, 4 }, 4, 2, 2 } },
        { 6, { "6/8", { 6, 6 }, 6, 6, 3 } }, { 9, { "9/8", { 6, 6, 6 }, 12, 9, 3 } }, { 12, { "12/8", { 6, 6, 6, 6 }, 12, 12, 3 } },
        { 5, { "5/4 (3+2)", { 4, 4, 4, 4, 4 }, 12, 5, 2 } }, { 7, { "7/8 (2+2+3)", { 4, 4, 6 }, 8, 7, 3 } },
        { 10, { "5/8 (2+3)", { 4, 6 }, 4, 5, 3 } }, { 11, { "7/4 (4+3)", { 4, 4, 4, 4, 4, 4, 4 }, 16, 7, 2 } } };
    auto it = M.find (sig); return it != M.end() ? it->second : M.at (4);
}

juce::String songName (const Settings& S)
{
    static const char* W1[] = { "Royal","Golden","Crimson","Iron","Silver","Lion","Dragon","Crown","Banner","Eagle","Valiant","Storm","Ember","High","Sun","Steel","Thunder","Noble","Gallant","Ivory" };
    static const char* W2[] = { "Keep","Citadel","Throne","Legion","Vanguard","Bastion","Rampart","Field","Pass","Gate","Host","Hall","Banners","Shield","Lance","Bridge" };
    static const char* W3[] = { "Fanfare","March","Anthem","Charge","Triumph","Herald","Oath","Siege","Procession","Clash","Rally","Coronation","Crusade","Victory","Muster","Tourney" };
    Rng r (S.seed ^ 0x5bd1e995u);
    const juce::String a = W1[ri (r, 20)], b = W2[ri (r, 16)], c = W3[ri (r, 16)];
    return ri (r, 2) ? c + " of the " + a + " " + b : a + " " + b + " " + c;
}

Settings rolled (const Settings& base, juce::Random& R)
{
    Settings st = base;
    Rng r ((uint32_t) R.nextInt());
    static const int keys[] = { 0, 2, 3, 5, 7, 9, 10, 4 };
    st.key = keys[ri (r, 8)];
    st.jour = r() < 0.5 ? 0 : 1 + ri (r, journeys().size() - 2);
    static const int sty[] = { 0, 0, 1, 1, 2, 3 };
    st.style = sty[ri (r, 6)];
    st.bpm = st.style == 1 ? 128 + ri (r, 23) : st.style == 2 ? 76 + ri (r, 19) : 100 + ri (r, 21);
    st.sig = pickW<int> (r, { { 4, 5 }, { 3, st.style == 2 ? 2.5 : 1.2 }, { 6, st.style == 1 ? 2 : 1.4 }, { 12, 1 }, { 2, st.style == 3 ? 2 : 0.8 },
                              { 9, 0.4 }, { 5, 0.3 }, { 7, st.style == 1 ? 0.8 : 0.3 }, { 10, 0.2 }, { 11, 0.2 } });
    if (st.sig == 6 || st.sig == 9 || st.sig == 12) st.bpm = std::min (160, st.style == 2 ? 112 + ri (r, 16) : st.style == 1 ? 140 + ri (r, 21) : 126 + ri (r, 22));
    else if (st.sig == 7 || st.sig == 10) st.bpm = 120 + ri (r, 31);
    else if (st.sig == 2) st.bpm = 96 + ri (r, 25);
    st.dens = (float) std::round ((0.3 + r() * 0.6) * 20) / 20.0f;
    st.orn = (float) std::round ((0.1 + r() * 0.4) * 20) / 20.0f;
    st.vary = (float) std::round ((0.3 + r() * 0.5) * 20) / 20.0f;
    st.seed = (uint32_t) R.nextInt(); st.cseed = (uint32_t) R.nextInt();
    return st;
}

juce::String metaText (const Settings& S, const Song& c)
{
    static const std::map<juce::String, juce::String> MN { { "maj", "" }, { "mix", " Mixolydian" }, { "lyd", " Lydian" }, { "min", " minor" }, { "dor", " Dorian" }, { "hmin", " minor" } };
    const double secs = c.seconds (S.bpm);
    juce::String t = keyNames()[S.key] + (MN.count (c.mode) ? MN.at (c.mode) : juce::String()) + " home";
    if (c.far != c.home) t << " - " << keyNames()[c.far] << " middle";
    t << " - " << juce::String (c.meter).upToFirstOccurrenceOf (" ", false, false) << " - " << c.feel << " - " << S.bpm << " bpm - " << c.bars << " bars - ";
    if (secs >= 60) t << (int) (secs / 60) << ":" << juce::String ((int) std::round (std::fmod (secs, 60.0))).paddedLeft ('0', 2);
    else t << (int) std::round (secs) << " s";
    return t;
}

// ---------------------------------------------------------------- the generator
Song generate (const Settings& S)
{
    Rng r (S.seed), rc (S.cseed ^ 0x2545F491u);
    const Meter& MT = meter (S.sig);
    const std::vector<int>& G = MT.g;
    const int SL = 4; int barSl = 0; for (int x : G) barSl += x;
    const double bpb = barSl / (double) SL; const int half = MT.half;
    std::vector<int> gStarts; { int a = 0; for (int x : G) { gStarts.push_back (a); a += x; } }
    auto isGroupStart = [&] (double o) { double m = std::fmod (std::fmod (o, barSl) + barSl, barSl);
        for (int g : gStarts) if (std::abs (m - g) < 1e-6) return true; return false; };
    const int style = S.style;
    const double vary = std::min (1.0, (double) S.vary + (style == 3 ? 0.15 : 0));
    const bool lively = style == 1, gentle = style == 2, medieval = style == 3, drumsOn = S.drums;
    const int fi = S.feel > 0 ? std::min (5, S.feel) - 1
        : pickW<int> (r, { { 0, 1.6 + (gentle ? 2.5 : 0) }, { 1, 1.6 + (medieval ? 2 : 0) }, { 2, 2.2 + (style == 0 ? 1.5 : 0) }, { 3, 1.2 }, { 4, 1.2 + (lively ? 2.5 : 0) } });
    using SW = std::vector<std::pair<std::string, double>>;
    const SW bassO[] = { { { "half", 2 }, { "root5", 1 } }, { { "root5", 3 }, { "walk8", 1 } }, { { "lilt", 2 }, { "root5", 1.5 } }, { { "sync", 3 }, { "root5", 1 } }, { { "gallop", 3 }, { "walk8", 1 } } };
    const SW brassO[] = { { { "hold", 3 }, { "swell", 1.5 } }, { { "march", 3 }, { "hold", 1 } }, { { "fanfare", 3 }, { "stab", 1 } }, { { "sync", 2.5 }, { "stab", 1.5 } }, { { "gallop", 2 }, { "stab", 2 } } };
    const SW strO[] = { { { "pad", 2 }, { "trem", 1.5 } }, { { "beats", 2 }, { "ostinato", 1.5 } }, { { "ostinato", 2 }, { "after", 1 } }, { { "sync", 2 }, { "ostinato", 1.5 } }, { { "gallop", 3 }, { "ostinato", 1.5 } } };
    const SW timpO[] = { { { "boom", 3 }, { "march", 1 } }, { { "march", 3 } }, { { "march", 2 }, { "fanfare", 1.5 } }, { { "sync", 2 }, { "march", 1 } }, { { "gallop", 3 }, { "battle", 1 } } };
    const std::string fBass = pickW (r, bassO[fi]), fBrass = pickW (r, brassO[fi]), fStr = pickW (r, strO[fi]), fTimp = pickW (r, timpO[fi]);

    const std::string themeMode = lively ? pickW<std::string> (rc, { { "min", 0.5 }, { "hmin", 0.3 }, { "dor", 0.2 } })
        : medieval ? pickW<std::string> (rc, { { "dor", 0.4 }, { "mix", 0.35 }, { "min", 0.25 } })
        : vary < 0.2 ? std::string ("maj") : pickW<std::string> (rc, { { "maj", 0.65 }, { "mix", 0.2 + vary * 0.15 }, { "lyd", 0.05 + vary * 0.1 } });
    const bool minorHome = isMinor (themeMode);
    const std::string farMode = minorHome ? "maj" : "min";
    const int jidx = juce::jlimit (0, 7, S.jour), jOff = JOFF[jidx] == 999 ? (minorHome ? 3 : -3) : JOFF[jidx];
    const int home = S.key, far = mod12 (S.key + jOff);
    const int lenIdx = juce::jlimit (0, 4, S.len);
    const auto form = buildForm (rc, lenIdx, bpb, S);
    const bool hasEnd = form.back().first == "outro";

    std::map<std::string, Prog> progs;
    auto bankOf = [&] (const std::string& fam) -> const std::vector<std::string>& {
        if (fam == "B") return BANK.at (minorHome ? "B_m" : "B");
        if (fam == "A") return BANK.at (minorHome ? "A_m" : "A");
        if (minorHome && BANK.count (fam + "_m")) return BANK.at (fam + "_m");
        return BANK.at (fam); };
    auto choose = [&] (const std::string& fam) {
        const auto& bank = bankOf (fam);
        std::vector<std::pair<int, double>> w; for (int i = 0; i < (int) bank.size(); ++i) w.push_back ({ i, i == 0 && style == 0 ? 1.6 : 1.0 });
        Prog prog = parseProg (bank[(size_t) pickW (rc, w)]);
        for (int bi = 0; bi < (int) prog.size(); ++bi)
            for (auto& c : prog[(size_t) bi])
                if (bi < (int) prog.size() - 1 && bi > 0 && rc() < vary * 0.08)
                    c = c.second == 'M' ? std::make_pair ((c.first + 9) % 12, 'm') : std::make_pair ((c.first + 3) % 12, 'M');
        return prog; };
    auto famOf = [] (const std::string& k) { return k == "A2" || k == "Af" ? std::string ("A") : k; };

    struct Bar { std::string sk; Kind sec; int key; std::string mode; std::vector<Chord> ch; int inSec, secLen, secIdx; };
    std::vector<Bar> bars; Song song;
    std::vector<std::pair<SectionInfo, Kind>> secs;
    for (auto& [k, nbars] : form)
    {
        const std::string fam = famOf (k); Kind def = kindOf (k);
        if (minorHome && (k == "drums" || k == "rise")) def.at = "home";
        const int key = def.at == "home" ? home : far;
        if (! progs.count (fam)) progs[fam] = choose (fam);
        Prog prog = progs[fam];
        if (fam == "intro" || fam == "outro") prog = Prog (prog.end() - std::min ((int) prog.size(), nbars), prog.end());
        if (k == "intro") { if (rc() < 0.55) def.fl = FL_CALL; if (rc() < 0.4) def.st = "pad"; if (rc() < 0.35) def.br = "hold"; }
        if (k == "outro" && rc() < 0.2) def.fl = 0;
        if (k == "B" && lively && rc() < 0.5) def.fl = 3;
        const std::string mode = (fam == "A" || k == "intro" || k == "outro" || k == "call") ? themeMode : def.at == "home" ? themeMode : farMode;
        secs.push_back ({ { k, def.name, (int) bars.size(), nbars }, def });
        for (int b = 0; b < nbars; ++b)
        {
            const auto& src = prog[(size_t) (b % (int) prog.size())];
            std::vector<Chord> ch;
            for (size_t i = 0; i < src.size(); ++i)
                ch.push_back ({ mod12 (key + src[i].first), src[i].second, src.size() > 1 ? (i ? (double) half : 0.0) : 0.0,
                                src.size() > 1 ? (i ? (double) (barSl - half) : (double) half) : (double) barSl });
            bars.push_back ({ k, def, key, mode, ch, b, nbars, (int) secs.size() - 1 });
        }
    }
    Bar& last = bars.back();
    if (hasEnd) last.ch = { { last.key, ! isMinor (last.mode) || r() < 0.6 ? 'M' : 'm', 0.0, (double) barSl } };
    const int nb = (int) bars.size();
    const double total = nb * bpb;
    std::vector<NoteEv>& notes = song.notes;

    auto chordAt = [&] (double slot) -> std::pair<const Bar*, Chord> {
        const Bar& b = bars[(size_t) juce::jlimit (0, nb - 1, (int) std::floor (slot / barSl))];
        const double o = std::fmod (std::fmod (slot, barSl) + barSl, barSl);
        Chord c = b.ch[0]; for (auto& x : b.ch) if (o >= x.at) c = x; return { &b, c }; };
    auto scaleOf = [&] (const Bar& b, const Chord& c) {
        auto mk = [&] (const std::string& m, int root) { std::vector<int> s; for (int x : MODES.at (m)) s.push_back (mod12 (x + root)); return s; };
        const auto tones = pcs (c.root, c.q);
        auto fits = [&] (const std::vector<int>& sc) { for (int t : tones) if (std::find (sc.begin(), sc.end(), t) == sc.end()) return false; return true; };
        auto sec = mk (b.mode, b.key); if (fits (sec)) return sec;
        for (auto& m : RELATED.at (b.mode)) { auto sc = mk (m, b.key); if (fits (sc)) return sc; }
        return mk (c.q == 'M' ? "mix" : "dor", c.root); };
    auto add = [&] (int k, double slot, double len, int p, double v, NoteEv ex = {}) {
        if (slot >= nb * barSl - 1e-6 || slot < 0) return;
        ex.k = k; ex.t = slot / SL; ex.d = std::max (0.04, std::min (len, nb * barSl - slot) / SL); ex.p = p;
        ex.v = juce::jlimit (20, 122, (int) std::round (v)); notes.push_back (ex); };
    auto dynAt = [&] (const Bar& b) { return b.sec.dyn * (b.sec.cresc ? 0.8 + 0.3 * b.inSec / std::max (1, b.secLen - 1) : 1.0); };
    auto groupsIn = [&] (double from, double len) {
        std::vector<std::pair<double, double>> g;
        for (size_t i = 0; i < gStarts.size(); ++i) { const double x = gStarts[i]; if (x >= from && x < from + len) g.push_back ({ x, std::min ((double) G[i], from + len - x) }); }
        if (g.empty()) g.push_back ({ from, len }); return g; };
    auto secEnd = [&] (int bi) { return bars[(size_t) bi].inSec == bars[(size_t) bi].secLen - 1; };
    auto nextBig = [&] (int bi) { return bi + 1 < nb && bars[(size_t) bi + 1].inSec == 0 && (bars[(size_t) bi + 1].sec.dyn >= 0.9 || bars[(size_t) bi + 1].sec.crash); };
    auto sync3 = [] (double len) { std::vector<double> pos; for (double o = 0; o < len; o += 8) { pos.push_back (o); if (o + 3 < len) pos.push_back (o + 3); if (o + 6 < len) pos.push_back (o + 6); } return pos; };

    // ---- low brass & bass
    int prevBass = 40;
    auto nearR = [] (int pc, int around) { int best = 0, bd = 99; for (int p = 28; p <= 52; ++p) if (p % 12 == pc && std::abs (p - around) < bd) { bd = std::abs (p - around); best = p; } return best; };
    for (int bi = 0; bi < nb; ++bi)
    {
        const Bar& b = bars[(size_t) bi]; const double dyn = dynAt (b);
        std::string m = b.sec.bs;
        if (gentle && (m == "walk" || m == "run" || m == "gallop")) m = "half";
        if (lively && m == "half" && ! b.sec.end) m = "walk";
        if (bi == nb - 1 && hasEnd) m = "end";
        if (m == "walk") m = fBass;
        for (auto& c : b.ch)
        {
            const double s0 = bi * barSl + c.at;
            const int rootPc = m == "pedal" ? b.key : c.root;
            const int R = nearR (rootPc, std::max (35, std::min (45, prevBass))), F = R + 7 <= 52 ? R + 7 : R - 5, O = R + 12 <= 55 ? R + 12 : R;
            prevBass = R;
            if (m == "none") continue;
            if (m == "end") { add (3, s0, c.len, R, 92 * dyn); add (3, s0, c.len, R - 12 >= 28 ? R - 12 : R, 70 * dyn); continue; }
            const Chord nextC = chordAt (s0 + c.len).second; const int nextR = nearR (nextC.root, R);
            auto grp = groupsIn (c.at, c.len); auto at = [&] (double g) { return bi * barSl + g; };
            if (m == "pedal") { for (size_t i = 0; i < grp.size(); ++i) add (3, at (grp[i].first), grp[i].second * 0.9, i % 2 ? F : R, (i ? 60 : 76) * dyn); continue; }
            if (m == "half") { const int mid = grp.size() >= 2 ? (int) grp.size() / 2 : -1;
                for (int i = 0; i < (int) grp.size(); ++i) { const double g = grp[(size_t) i].first;
                    if (i == 0) add (3, at (g), (mid > 0 ? grp[(size_t) mid].first - g : c.len) - 0.5, R, 82 * dyn);
                    else if (i == mid) add (3, at (g), c.at + c.len - g - 0.5, F, 70 * dyn); }
                continue; }
            if (m == "root5") { for (size_t i = 0; i < grp.size(); ++i) add (3, at (grp[i].first), grp[i].second * 0.75, i == 0 ? R : i % 2 ? F : R, (i ? 66 : 84) * dyn); continue; }
            if (m == "lilt") { for (size_t i = 0; i < grp.size(); ++i) { const auto [g, l] = grp[i]; const int a = i % 2 ? F : R, bq = i % 2 ? R : F;
                    if (l >= 6) { add (3, at (g), 3.6, a, (i ? 70 : 84) * dyn); add (3, at (g) + 4, 1.7, bq, 60 * dyn); }
                    else if (l >= 4) { add (3, at (g), 2.6, a, (i ? 70 : 84) * dyn); add (3, at (g) + 3, 0.9, bq, 60 * dyn); }
                    else add (3, at (g), l * 0.8, a, 72 * dyn); }
                continue; }
            if (m == "gallop") { for (size_t i = 0; i < grp.size(); ++i) { const auto [g, l] = grp[i];
                    std::vector<std::pair<double, double>> fig = l >= 6 ? std::vector<std::pair<double, double>> { { 0, 2 }, { 4, 1 }, { 5, 1 } }
                        : l >= 4 ? std::vector<std::pair<double, double>> { { 0, 2 }, { 2, 1 }, { 3, 1 } } : std::vector<std::pair<double, double>> { { 0, l } };
                    for (size_t j = 0; j < fig.size(); ++j) add (3, at (g) + fig[j].first, fig[j].second * 0.85, j == 0 && i % 2 ? F : R, (j == 0 ? (i ? 74 : 86) : 58) * dyn); }
                continue; }
            if (m == "sync") { auto pos = sync3 (c.len);
                for (size_t i = 0; i < pos.size(); ++i) { const bool lastOne = i == pos.size() - 1; int p = i == 0 ? R : i % 3 == 1 ? F : O;
                    if (lastOne && nextR != R && i > 0) p = nextR + (nextR > R ? -1 : 1) * 2;
                    add (3, s0 + pos[i], std::min (2.8, (i + 1 < pos.size() ? pos[i + 1] : c.len) - pos[i] - 0.2), p, (i == 0 ? 84 : 66) * dyn); }
                continue; }
            const int pats4[] = { R, O, F, O }, pats6[] = { R, F, O };
            for (auto [g, l] : grp)
                for (double o = 0; o < l; o += 2)
                {
                    const int idx = (int) (o / 2); int p = l >= 6 ? pats6[idx % 3] : pats4[idx % 4];
                    const bool lastOne = g + o + 2 >= c.at + c.len;
                    if ((m == "run" || r() < 0.5) && lastOne && nextR != R) p = nextR + (nextR > R ? -1 : 1) * (r() < 0.5 ? 1 : 2);
                    add (3, at (g) + o, m == "run" ? 1.8 : 1.6, p, (o == 0 ? (g == c.at ? 84 : 72) : 60) * dyn);
                }
        }
    }

    // ---- strings
    using Voicing = std::vector<int>;
    auto voiceChord = [&] (const Chord& c, int lo, int hi, const Voicing* prevV) {
        const auto t = pcs (c.root, c.q); std::vector<Voicing> cands;
        for (int low = lo; low <= hi; ++low) if (has (t, low % 12))
        {
            const int i = (int) (std::find (t.begin(), t.end(), low % 12) - t.begin()); Voicing v { low }; int p = low;
            for (int j = 1; j < 3; ++j) { const int pc = t[(size_t) ((i + j) % 3)]; p++; while (p % 12 != pc) p++; v.push_back (p); }
            v.push_back (low + 12); cands.push_back (v);
        }
        if (prevV == nullptr || prevV->empty()) return cands[cands.size() / 2];
        Voicing best = cands[0]; int bd = 1 << 30;
        for (auto& v : cands) { int d = 0; for (size_t i = 0; i < v.size(); ++i) d += std::abs (v[i] - (*prevV)[i]); if (d < bd) { bd = d; best = v; } }
        return best; };
    Voicing voicing;
    using Fig8 = std::array<int, 8>;
    const Fig8 ostFig = pickW<Fig8> (r, { { Fig8 { 0, 0, 1, 0, 2, 0, 1, 0 }, 1.2 }, { Fig8 { 0, 0, 0, 1, 0, 0, 2, 1 }, 1 }, { Fig8 { 0, 1, 2, 1, 0, 1, 2, 1 }, 0.8 }, { Fig8 { 0, 0, 2, 0, 0, 2, 1, 2 }, 0.8 } });
    NoteEv TR; TR.tr = true; NoteEv OR; OR.o = true;
    for (int bi = 0; bi < nb; ++bi)
    {
        const Bar& b = bars[(size_t) bi]; const double dyn = dynAt (b); std::string m = b.sec.st;
        if (m == "feel") m = gentle && (fStr == "ostinato" || fStr == "gallop") ? "beats" : fStr;
        if (gentle && m == "ostinato") m = "pad";
        if (bi == nb - 1 && hasEnd) m = "trem";
        for (auto& c : b.ch)
        {
            const Voicing v = voiceChord (c, 55, 67, &voicing); voicing = v;
            const double s0 = bi * barSl + c.at; auto grp = groupsIn (c.at, c.len); const int n = lively ? 4 : 3;
            int lowR = 50; while (lowR % 12 != c.root) lowR++;
            const int ost[] = { lowR, lowR + 7, lowR + 12 };
            if (m == "beats") { for (size_t i = 0; i < grp.size(); ++i) for (int j = 0; j < n; ++j) add (2, bi * barSl + grp[i].first, std::min (grp[i].second - 1, 3.4), v[(size_t) j], (i ? 60 : 72) * dyn); }
            else if (m == "after") { auto hits = grp.size() > 1 ? std::vector<std::pair<double, double>> (grp.begin() + 1, grp.end()) : std::vector<std::pair<double, double>> { { c.at + 2, 2 } };
                for (auto [g, l] : hits) for (int j = 0; j < n; ++j) add (2, bi * barSl + g, std::min (l, 3.0) - 0.4, v[(size_t) j], 62 * dyn); }
            else if (m == "ostinato") { const int step = S.bpm > 110 ? 2 : 1;
                int j = 0; for (double o = 0; o < c.len; o += step, ++j) { const bool acc = isGroupStart (c.at + o);
                    add (2, s0 + o, step * 0.8, ost[ostFig[(size_t) (j % 8)]], (acc ? 74 : 54 + (std::fmod (o, 2) != 0 ? 0 : 5)) * dyn); }
                if (dyn >= 0.9) add (2, s0, c.len - 0.3, v[2], 46 * dyn); }
            else if (m == "gallop") { for (size_t i = 0; i < grp.size(); ++i) { const auto [g, l] = grp[i];
                    std::vector<std::pair<double, double>> fig = l >= 6 ? std::vector<std::pair<double, double>> { { 0, 2 }, { 2, 2 }, { 4, 1 }, { 5, 1 } } : std::vector<std::pair<double, double>> { { 0, 2 }, { 2, 1 }, { 3, 1 } };
                    for (size_t jj = 0; jj < fig.size(); ++jj) add (2, bi * barSl + g + fig[jj].first, fig[jj].second * 0.8, jj == 0 ? ost[i % 2 ? 1 : 0] : ost[jj == fig.size() - 1 ? 2 : 0], (jj ? 56 : 72) * dyn);
                    if (i == 0) for (int q = 1; q < 3; ++q) add (2, bi * barSl + g, 1.6, v[(size_t) q], 58 * dyn); } }
            else if (m == "sync") { auto pos = sync3 (c.len);
                for (size_t i = 0; i < pos.size(); ++i) for (int j = 0; j < n; ++j) add (2, s0 + pos[i], std::min (2.6, (i + 1 < pos.size() ? pos[i + 1] : c.len) - pos[i] - 0.3), v[(size_t) j], (i ? 60 : 70) * dyn); }
            else if (m == "trem") { for (int j = 0; j < n; ++j) add (2, s0, c.len - 0.2, v[(size_t) j], 56 * dyn, TR); }
            else { for (int j = 0; j < 3; ++j) add (2, s0, c.len - 0.2, v[(size_t) j], 56 * dyn); }
        }
        if (secEnd (bi) && bi + 1 < nb && bars[(size_t) bi + 1].sec.run && r() < 0.75)
        {
            const Bar& nb1 = bars[(size_t) bi + 1]; const Chord c1 = nb1.ch[0]; const auto sc = scaleOf (nb1, c1); const double end = (bi + 1) * barSl;
            int p = 72; while (p % 12 != c1.root) p++;
            std::vector<int> run; int q = p;
            for (int i = 0; i < 8; ++i) { q--; while (std::find (sc.begin(), sc.end(), mod12 (q)) == sc.end()) q--; run.insert (run.begin(), q); }
            for (int i = 0; i < 8; ++i) add (2, end - 4 + i * 0.5, 0.5, run[(size_t) i], 50 + i * 4, OR);
        }
    }

    // ---- brass
    Voicing bVoice;
    NoteEv SWL; SWL.sw = true;
    for (int bi = 0; bi < nb; ++bi)
    {
        const Bar& b = bars[(size_t) bi]; const double dyn = dynAt (b); std::string m = b.sec.br;
        if (m == "late") m = b.inSec < 4 ? "none" : (fBrass == "hold" || fBrass == "swell") ? "hold" : "march";
        if (m == "feel") m = fBrass;
        if (gentle && (m == "stab" || m == "gallop" || m == "sync")) m = "hold";
        if (bi == nb - 1 && hasEnd) m = "final";
        for (auto& c : b.ch)
        {
            const bool open = medieval ? r() < 0.7 : r() < 0.18;
            Voicing v;
            if (open) { int low = 46; while (low % 12 != c.root) low++; v = { low, low + 7, low + 12, low + 19 }; }
            else { v = voiceChord (c, 50, 61, &bVoice); bVoice = v; }
            const double s0 = bi * barSl + c.at; auto grp = groupsIn (c.at, c.len);
            const int n = dyn >= 0.9 ? 4 : 3; auto at = [&] (double g) { return bi * barSl + g; };
            auto chordHit = [&] (double slot, double len, double vel, int count, NoteEv ex = {}) { for (int j = 0; j < std::min (count, (int) v.size()); ++j) add (1, slot, len, v[(size_t) j], vel, ex); };
            if (m == "none") continue;
            if (m == "hold" || m == "final") chordHit (s0, c.len - 0.25, (m == "final" ? 86 : 64) * dyn, n);
            else if (m == "swell") chordHit (s0, c.len - 0.25, 66 * dyn, n, SWL);
            else if (m == "march") { for (size_t i = 0; i < grp.size(); ++i) chordHit (at (grp[i].first), std::min (grp[i].second * 0.7, 3.0), (i ? 60 : 74) * dyn, n); }
            else if (m == "stab") { for (size_t i = 0; i < grp.size(); i += 2) chordHit (at (grp[i].first), 1.4, (i ? 66 : 80) * dyn, n);
                const auto lg = grp.back(); if (lg.second >= 4) chordHit (at (lg.first) + lg.second - 2, 1.2, 62 * dyn, n); }
            else if (m == "sync") { auto pos = sync3 (c.len);
                for (size_t i = 0; i < pos.size(); ++i) chordHit (s0 + pos[i], std::min (2.6, (i + 1 < pos.size() ? pos[i + 1] : c.len) - pos[i] - 0.3), (i ? 62 : 76) * dyn, n); }
            else if (m == "gallop") { for (auto [g, l] : grp) {
                    std::vector<std::pair<double, double>> fig = l >= 6 ? std::vector<std::pair<double, double>> { { 0, 2 }, { 4, 1 }, { 5, 1 } } : std::vector<std::pair<double, double>> { { 0, 2 }, { 2, 1 }, { 3, 1 } };
                    for (size_t j = 0; j < fig.size(); ++j) chordHit (at (g) + fig[j].first, fig[j].second * 0.8, (j ? 56 : 74) * dyn, j ? 2 : n); } }
            else if (m == "fanfare" || m == "answer")
            {
                if (m == "answer" && b.inSec % 2 == 0) { chordHit (s0, c.len - 0.25, 52 * dyn, 3); continue; }
                for (size_t i = 0; i < grp.size(); ++i)
                {
                    const auto [g, l] = grp[i];
                    if (i == 0) { std::vector<std::pair<double, double>> fig = l >= 6 ? std::vector<std::pair<double, double>> { { 0, 3 }, { 3, 1 }, { 4, 1 }, { 5, 1 } }
                                                                                 : std::vector<std::pair<double, double>> { { 0, 2 }, { 2, 0.667 }, { 2.667, 0.667 }, { 3.333, 0.667 } };
                        for (size_t j = 0; j < fig.size(); ++j) chordHit (at (g) + fig[j].first, fig[j].second * 0.8, (j ? 62 : 76) * dyn, 3); }
                    else if (i == 1) chordHit (at (g), c.at + c.len - g - 0.3, 72 * dyn, n);
                }
            }
        }
    }

    // ---- timpani & drums
    auto timpOf = [&] (int key, const Chord& c) -> std::pair<int, int> {
        int T = 41; while (T % 12 != key) T++; const int D = T + 7 <= 52 ? T + 7 : T - 5, F4 = T + 5 <= 52 ? T + 5 : T - 7;
        const auto t = pcs (c.root, c.q);
        if (c.root == key) return { T, D }; if (c.root == (key + 7) % 12) return { D, T }; if (c.root == (key + 5) % 12) return { F4, T };
        if (has (t, key % 12)) return { T, D }; if (has (t, (key + 7) % 12)) return { D, T };
        int R = 41; while (R % 12 != c.root) R++; return { R, R + 7 <= 52 ? R + 7 : R - 5 }; };
    auto roll = [&] (double from, double to, int p, double v0, double v1, double step = 0.667) {
        const double n = std::max (1.0, (to - from) / step); int i = 0;
        for (double s = from; s < to - 1e-6; s += step, ++i) add (4, s, step * 1.6, p, v0 + (v1 - v0) * i / n, OR); };
    auto snare = [&] (double slot, double v, bool rl = false) { if (! drumsOn) return; NoteEv e; e.dr = 's'; e.rl = rl; add (4, slot, 0.5, 38, v, e); };
    auto crash = [&] (double slot, double v) { if (! drumsOn) return; NoteEv e; e.dr = 'c'; add (4, slot, 8, 49, v, e); };
    auto snRoll = [&] (double from, double to, double v0, double v1) { if (! drumsOn) return; const double n = (to - from) / 0.5; int i = 0;
        for (double s = from; s < to - 1e-6; s += 0.5, ++i) snare (s, v0 + (v1 - v0) * i / n, true); };
    using FigV = std::vector<std::pair<double, double>>;
    for (int bi = 0; bi < nb; ++bi)
    {
        const Bar& b = bars[(size_t) bi]; const double dyn = dynAt (b); std::string m = b.sec.tp;
        if (m == "feel") m = gentle && fTimp != "boom" ? (b.sk == "Af" ? "march" : "boom") : fTimp;
        const double s0b = bi * barSl; const bool rollEnd = secEnd (bi) && nextBig (bi) && r() < (lively ? 0.85 : 0.65);
        if (b.inSec == 0 && b.sec.crash && bi > 0 && dyn >= 0.88) crash (s0b, 92 * dyn);
        if (bi == nb - 1 && hasEnd) { const int P = timpOf (b.key, b.ch[0]).first; add (4, s0b, barSl, P, 112 * dyn); add (4, s0b, barSl, P - 12 >= 36 ? P - 12 : P, 80 * dyn); crash (s0b, 104 * dyn); continue; }
        if (m == "end" && bi == nb - 2 && hasEnd) { const int P = timpOf (b.key, b.ch.back()).first; roll (s0b, s0b + barSl, P, 42, 104); snRoll (s0b + barSl / 2.0, s0b + barSl, 40, 96); continue; }
        if (m == "intro")
        {
            const int P = timpOf (b.key, b.ch[0]).first;
            if (secEnd (bi)) { roll (s0b, s0b + barSl, P, 36, 100); if (lively || r() < 0.5) snRoll (s0b + barSl / 2.0, s0b + barSl, 34, 88); }
            else add (4, s0b, barSl, P, 62 * dyn);
            continue;
        }
        for (auto& c : b.ch)
        {
            const auto [P, Q] = timpOf (b.key, c); const double s0 = s0b + c.at; auto grp = groupsIn (c.at, c.len);
            auto at = [&] (double g) { return s0b + g; };
            const auto lastG = grp.back(); const bool rollHere = rollEnd && &c == &b.ch.back();
            FigV body (grp.begin(), grp.end() - (rollHere ? 1 : 0));
            if (m == "boom" || m == "end") { if (! body.empty()) add (4, s0, c.len, P, 88 * dyn); }
            else if (m == "pedal") { if (c.at == 0 && ! body.empty()) add (4, s0, c.len, P, 54 * dyn); }
            else if (m == "march") { for (size_t i = 0; i < body.size(); ++i) add (4, at (body[i].first), body[i].second, i % 2 ? Q : P, (i ? 64 : 88) * dyn); }
            else if (m == "fanfare") { for (size_t i = 0; i < body.size(); ++i) { const auto [g, l] = body[i];
                    if (i == 0) { FigV fig = l >= 6 ? FigV { { 0, 3 }, { 3, 1 }, { 4, 1 }, { 5, 1 } } : FigV { { 0, 2 }, { 2, 0.667 }, { 2.667, 0.667 }, { 3.333, 0.667 } };
                        for (size_t j = 0; j < fig.size(); ++j) add (4, at (g) + fig[j].first, fig[j].second, P, (j ? 62 : 90) * dyn); }
                    else add (4, at (g), l, i % 2 ? Q : P, 70 * dyn); } }
            else if (m == "gallop") { for (size_t i = 0; i < body.size(); ++i) { const auto [g, l] = body[i];
                    FigV fig = l >= 6 ? FigV { { 0, 2 }, { 4, 1 }, { 5, 1 } } : FigV { { 0, 2 }, { 2, 1 }, { 3, 1 } };
                    for (size_t j = 0; j < fig.size(); ++j) add (4, at (g) + fig[j].first, fig[j].second, j == 0 && i % 2 ? Q : P, (j ? 56 : (i ? 76 : 90)) * dyn); } }
            else if (m == "sync") { auto pos = sync3 (c.len);
                for (size_t i = 0; i < pos.size(); ++i) { if (rollHere && c.at + pos[i] >= lastG.first) continue; add (4, s0 + pos[i], 2, i % 3 == 1 ? Q : P, (i ? 70 : 90) * dyn); } }
            else if (m == "battle") { for (size_t i = 0; i < body.size(); ++i) { const auto [g, l] = body[i];
                    add (4, at (g), l, i % 2 ? Q : P, (i == 0 ? 96 : 76) * dyn);
                    if (i == body.size() - 1 && l >= 4 && ! rollHere) { add (4, at (g) + l - 2, 1, P, 64 * dyn); add (4, at (g) + l - 1, 1, P, 72 * dyn); } } }
            if (rollHere) { roll (at (lastG.first), at (lastG.first) + lastG.second, P, 44, 100); snRoll (at (lastG.first), at (lastG.first) + lastG.second, 38, 92); }
        }
        std::string sm = b.sec.snare;
        if (sm.empty()) sm = m == "battle" ? "battle" : ((m == "march" || m == "gallop" || m == "fanfare") && dyn >= 0.84 && ! gentle) ? "march" : "";
        if (! sm.empty() && drumsOn)
            for (size_t i = 0; i < G.size(); ++i)
            {
                const double g = s0b + gStarts[i]; const int gl = G[i];
                if (rollEnd && i == G.size() - 1) continue;
                if (sm == "battle") { for (int o = 0; o < gl; o += 2) snare (g + o, (o == 0 ? 70 : 44) * dyn); if (i == G.size() - 1) snare (g + gl - 1, 40 * dyn); }
                else if (gl >= 6) { snare (g, (i ? 56 : 66) * dyn); snare (g + 4, 40 * dyn); snare (g + 5, 48 * dyn); }
                else if (i % 2 == 1 || G.size() == 1) { snare (g, 64 * dyn); snare (g + 3, 42 * dyn); }
                else if (r() < 0.5) { snare (g + 2, 40 * dyn); snare (g + 3, 46 * dyn); }
            }
    }

    // ---- trumpet
    std::vector<Cell> CELL4 {
        C ({ { 0, 4 } }, { 4, 3, 2.4, 2.4, 2 }, 3), C ({ { 0, 2 }, { 2, 2 } }, { 1.2, 3, 1.5, 1.4, 1.6 }, 2), C ({ { 0, 3 }, { 3, 1 } }, { 0.8, 1.6, 2.8, 0.6, 1.2 }, 1.5),
        C ({ { 0, 2 }, { 2, 0.667 }, { 2.667, 0.667 }, { 3.333, 0.667 } }, { 0.15, 0.8, 2.6, 0.5, 1.2 }, 1.4),
        C ({ { 0, 1.333 }, { 1.333, 1.333 }, { 2.667, 1.333 } }, { 0.2, 0.5, 1.5, 0.5, 2.6 }, 1),
        C ({ { 0, 2.667 }, { 2.667, 2.667 }, { 5.333, 2.667 } }, { 1.4, 0.5, 1.6, 1, 0.5 }),
        C ({ { 0, 2 }, { 2, 1 }, { 3, 1 } }, { 0, 0.4, 0.7, 0.4, 2.4 }), C ({ { 2, 2 } }, { 0.4, 0.3, 0.5, 2.2, 0.5 }, 1),
        C ({}, { 0, 0.2, 0.3, 2.2, 0.3 }), C ({}, { 5, 2.2, 2, 1.8, 1.4 }), C ({}, { 1, 0.8, 0.8, 0.9, 0.7 }) };
    CELL4[3].rep = true; CELL4[5].span = true; CELL4[6].busy = true; CELL4[8].tie = true; CELL4[9].h = true; CELL4[10].x = true;
    std::vector<Cell> CELL6 {
        C ({ { 0, 6 } }, { 4, 3, 2, 2, 2 }, 3), C ({ { 0, 4 }, { 4, 2 } }, { 2, 3, 2.4, 1.5, 3.5 }, 3),
        C ({ { 0, 2 }, { 2, 2 }, { 4, 2 } }, { 0.6, 2, 1.2, 0.8, 2.2 }, 1.5), C ({ { 0, 3 }, { 3, 1 }, { 4, 2 } }, { 0.3, 0.7, 3, 0.5, 1.4 }, 1.5),
        C ({ { 0, 3 }, { 3, 1 }, { 4, 1 }, { 5, 1 } }, { 0.15, 0.6, 2.4, 0.4, 1.6 }, 1.2),
        C ({ { 0, 2 }, { 2, 4 } }, { 0.4, 1, 0.8, 2.5, 1 }, 1), C ({ { 2, 4 } }, { 0.3, 0.4, 0.4, 2, 0.5 }, 1),
        C ({}, { 5, 2.2, 2, 1.8, 1.4 }), C ({}, { 1, 0.8, 0.8, 0.9, 0.7 }) };
    CELL6[4].rep = true; CELL6[7].h = true; CELL6[8].x = true;
    auto longCell = [] (double g) { Cell c; c.p = { { 0, g } }; return c; };
    auto holdCell = [] { Cell c; c.h = true; return c; };
    const std::vector<std::pair<int, double>> STEPS { { 0, 0.08 }, { 1, 0.22 }, { -1, 0.25 }, { 2, 0.14 }, { -2, 0.12 }, { 3, 0.07 }, { -3, 0.05 }, { 4, 0.05 }, { -4, 0.02 } };
    auto phraseGroups = [&] (int nBars) { std::vector<int> g; for (int i = 0; i < nBars; ++i) g.insert (g.end(), G.begin(), G.end()); return g; };
    struct Motif { std::vector<Cell> cells; std::vector<int> steps; };
    auto makeMotif = [&] (int lvl, const std::vector<int>& groups, int endHold, int mf) {
        Motif out; const double d = S.dens * (lvl >= 3 ? 1.2 : 0.9) * (gentle ? 0.7 : lively ? 1.2 : 1); const int n = (int) groups.size();
        bool forceOff = false;
        for (int i = 0; i < n; ++i)
        {
            const int g = groups[(size_t) i]; const auto& set = g >= 6 ? CELL6 : CELL4; Cell cell;
            if (i >= n - endHold) cell = i == n - endHold ? longCell (g) : holdCell();
            else if (forceOff) { cell = Cell(); cell.p = { { 2, g - 2.0 } }; }
            else if (i == 0) { std::vector<std::pair<int, double>> w; for (int j = 0; j < (int) set.size(); ++j) if (set[(size_t) j].first > 0) w.push_back ({ j, set[(size_t) j].first * (set[(size_t) j].w[(size_t) mf] + 0.3) }); cell = set[(size_t) pickW (r, w)]; }
            else { std::vector<std::pair<int, double>> w;
                for (int j = 0; j < (int) set.size(); ++j) { const Cell& c = set[(size_t) j];
                    if (c.span && ! (i + 1 < n - endHold && groups[(size_t) i + 1] == 4)) continue;
                    w.push_back ({ j, c.w[(size_t) mf] * (c.busy || c.rep ? 0.2 + d * 1.6 : c.h ? 1.5 - d * 0.6 : 1) + 0.01 }); }
                cell = set[(size_t) pickW (r, w)]; }
            forceOff = cell.tie; out.cells.push_back (cell);
            if (cell.span) { Cell s; s.sk = true; out.cells.push_back (s); ++i; }
        }
        for (int i = 0; i < 40; ++i) out.steps.push_back (pickW (r, STEPS));
        return out; };
    auto cutCells = [&] (const std::vector<Cell>& cells, int n) { std::vector<Cell> c (cells.begin(), cells.begin() + std::min ((int) cells.size(), n)); if (! c.empty() && c.back().span) c.back() = longCell (4); return c; };
    int prevMel = 69 + ri (r, 7);
    struct Mel { double slot, len; int p; double v; std::vector<int> sc; Chord c; int lvl; double x; };
    std::vector<Mel> melNotes;
    auto inScale = [] (int p, const std::vector<int>& sc) { return std::find (sc.begin(), sc.end(), mod12 (p)) != sc.end(); };
    auto stepIn = [&] (int p, int n, const std::vector<int>& sc) { int q = p; const int dir = n > 0 ? 1 : n < 0 ? -1 : 0; for (int i = 0; i < std::abs (n); ++i) { q += dir; while (! inScale (q, sc)) q += dir; } return q; };
    auto snapChord = [&] (int p, const Chord& c) { const auto t = pcs (c.root, c.q); int best = p, bd = 99; for (int q = p - 4; q <= p + 4; ++q) if (has (t, mod12 (q)) && std::abs (q - p) < bd) { bd = std::abs (q - p); best = q; } return best; };
    const int LO = 62, HI = 84;
    auto contrast = [&] { std::vector<int> o; for (int x = 0; x < 5; ++x) if (x != fi) o.push_back (x); return o[(size_t) ri (r, (int) o.size())]; };
    std::map<char, int> melFeel { { 'A', fi } }; melFeel['B'] = contrast(); melFeel['C'] = contrast();
    auto writeMelody = [&] (const SectionInfo& sec, const Kind& def, int lvl, std::vector<Mel>& out) {
        const int mf = melFeel.count (def.mel) ? melFeel[def.mel] : fi;
        const int phBars = bpb <= 2.5 ? 4 : 2; const int nPh = (int) std::ceil (sec.n / (double) phBars);
        Motif A; bool haveA = false;
        for (int ph = 0; ph < nPh; ++ph)
        {
            const int bar0 = sec.bar0 + ph * phBars, barsHere = std::min (phBars, sec.bar0 + sec.n - bar0);
            const auto groups = phraseGroups (barsHere); const int beats = (int) groups.size(); const bool finalPh = ph == nPh - 1;
            Motif motif;
            if (lvl == FL_CALL)
            {
                auto rep = [&] (int g) { Cell c; c.rep = true; c.p = g >= 6 ? std::vector<std::pair<double, double>> { { 0, 3 }, { 3, 1 }, { 4, 1 }, { 5, 1 } } : std::vector<std::pair<double, double>> { { 0, 2 }, { 2, 0.667 }, { 2.667, 0.667 }, { 3.333, 0.667 } }; return c; };
                auto tri = [&] (int g) { Cell c; c.p = g >= 6 ? std::vector<std::pair<double, double>> { { 0, 2 }, { 2, 2 }, { 4, 2 } } : std::vector<std::pair<double, double>> { { 0, 1.333 }, { 1.333, 1.333 }, { 2.667, 1.333 } }; return c; };
                const char* kinds = ph % 2 ? "ttlhrlhx" : "rlttrlhx";
                for (int i = 0; i < beats; ++i) { const int g = groups[(size_t) i]; const char k = kinds[i % 8]; Cell c;
                    if (k == 'r') c = rep (g); else if (k == 'l') c = longCell (g); else if (k == 't') c = tri (g); else if (k == 'h') c.h = true; else c.x = true;
                    motif.cells.push_back (c); }
                motif.steps = { -1, 1, -1, -1, 2, -1, -2, 1, -1, 0 };
            }
            else
            {
                const int formI = ph % 4;
                if (! haveA || (formI == 0 && ph >= 4 && r() < vary)) { A = makeMotif (lvl, groups, 1 + ri (r, 2), mf); haveA = true; }
                if (formI == 2) motif = makeMotif (lvl, groups, 1 + ri (r, 2), mf);
                else { motif.cells = cutCells (A.cells, beats); motif.steps = A.steps;
                    if (formI == 1 || formI == 3) { const int k = 3 + ri (r, 4); motif.steps[(size_t) k] = pickW (r, STEPS); motif.steps[(size_t) k + 1] = pickW (r, STEPS); } }
                if ((int) motif.cells.size() < beats) motif = makeMotif (lvl, groups, 1, mf);
            }
            if (finalPh && beats >= 3)
            {
                auto c = motif.cells; c[(size_t) beats - 1] = holdCell(); const Cell pc = c[(size_t) beats - 2];
                if (pc.h || pc.x || pc.tie || pc.sk) { c[(size_t) beats - 2] = longCell (groups[(size_t) beats - 2]); if (c[(size_t) beats - 3].span) c[(size_t) beats - 3] = longCell (groups[(size_t) beats - 3]); }
                motif.cells = c;
            }
            const int arc = 71 + (int) std::round (4 * std::sin (juce::MathConstants<double>::pi * (ph + 0.5) / nPh)) + (lvl >= 3 ? 3 : 0);
            const double startSlot = bar0 * barSl;
            auto [bp, c] = chordAt (startSlot);
            int p = snapChord ((int) std::round ((prevMel + arc) / 2.0), c); size_t si = 0;
            struct Ev { double slot, len; bool rep, leap; bool none; };
            std::vector<Ev> events; double off = 0; bool leapNext = false;
            for (size_t gi = 0; gi < motif.cells.size(); ++gi)
            {
                const Cell& cell = motif.cells[gi]; const int g = gi < groups.size() ? groups[gi] : 4; const double here = startSlot + off; off += g;
                if (cell.sk) continue;
                if (cell.h) { if (! events.empty()) events.back().len += g; continue; }
                if (cell.x) { events.push_back ({ 0, 0, false, false, true }); leapNext = false; continue; }
                if (cell.tie) { events.push_back ({ here + 2, (double) g, false, false, false }); continue; }
                for (size_t j = 0; j < cell.p.size(); ++j) events.push_back ({ here + cell.p[j].first, cell.p[j].second, cell.rep && j > 0, j == 0 && leapNext, false });
                leapNext = cell.rep;
            }
            std::vector<Ev> real; for (auto& e : events) if (! e.none) real.push_back (e);
            for (size_t i = 0; i < real.size(); ++i)
            {
                const Ev& e = real[i]; auto cb = chordAt (e.slot); bp = cb.first; c = cb.second; const Bar& b = *bp;
                const auto sc = scaleOf (b, c);
                if (i > 0 && ! e.rep)
                {
                    if (e.leap) p = stepIn (p, (p > 76 ? -1 : 1) * (r() < 0.55 ? 4 : 3), sc);
                    else p = stepIn (p, motif.steps[si++ % motif.steps.size()], sc);
                }
                if (p > HI) { p = stepIn (p, -2 - ri (r, 3), sc); for (auto& x : motif.steps) x = -std::abs (x) * (r() < 0.6 ? 1 : -1); }
                if (p < LO) p = stepIn (p, 2 + ri (r, 3), sc);
                const bool strong = (isGroupStart (e.slot) || e.len >= 4) && ! e.rep;
                if (strong || e.leap) p = snapChord (p, c);
                if (! inScale (p, sc)) p = stepIn (p, 1, sc);
                if (i == real.size() - 1 && finalPh)
                {
                    const auto t = pcs (c.root, c.q); std::vector<int> targets { t[0] };
                    if (! (def.mel == 'A' || sec.bar0 + sec.n - 1 == nb - 1)) targets.push_back (t[2]);
                    int best = p, bd = 99;
                    for (int q = p - 12; q <= p + 12; ++q) if (q >= LO && q <= HI && std::find (targets.begin(), targets.end(), mod12 (q)) != targets.end() && std::abs (q - p) < bd) { bd = std::abs (q - p); best = q; }
                    p = best;
                }
                while (p > HI + 1) p -= 12; while (p < LO - 2) p += 12;
                const double accent = std::fmod (e.slot, barSl) == 0 ? 8 : isGroupStart (e.slot) ? 3 : e.rep ? -6 : -3;
                const double v = (68 + accent + std::min (10.0, e.len) + ri (r, 7) - 3) * dynAt (b);
                out.push_back ({ e.slot, std::min (e.len, nb * barSl - e.slot), p, v, sc, c, lvl, e.rep ? 1.0 : r() });
            }
            prevMel = p;
        }
    };
    struct Cached { int n; double dyn; std::vector<Mel> notes; };
    std::map<char, Cached> melCache;
    for (auto& [sec, def] : secs)
    {
        int lvl = def.fl;
        if (lvl == 0) continue;
        if (gentle && lvl == 3) lvl = 2;
        const double base = sec.bar0 * barSl, dyn = dynAt (bars[(size_t) sec.bar0]);
        if (lvl == FL_TAG)
        {
            const double endSlot = (sec.bar0 + sec.n - 1) * barSl;
            if (melCache.count ('A') && sec.n >= 2)
                for (auto m : melCache['A'].notes)
                    if (m.slot < barSl && base + m.slot < endSlot)
                    {
                        auto [bp, c] = chordAt (base + m.slot); const auto sc = scaleOf (*bp, c);
                        int p = m.p; if (std::fmod (m.slot, 8) == 0 || m.len >= 4) p = snapChord (p, c); if (! inScale (p, sc)) p = stepIn (p, 1, sc);
                        melNotes.push_back ({ base + m.slot, std::min (m.len, endSlot - base - m.slot), p, m.v * 0.95, sc, c, 3, m.x });
                    }
            auto [bp, c] = chordAt (endSlot); const auto t = pcs (c.root, c.q); int best = 72, bd = 99;
            for (int q = LO + 2; q <= HI; ++q) if ((q % 12 == t[0] || q % 12 == t[2]) && std::abs (q - prevMel - 2) < bd) { bd = std::abs (q - prevMel - 2); best = q; }
            melNotes.push_back ({ endSlot, (double) barSl, best, 84 * dynAt (*bp), scaleOf (*bp, c), c, 3, 1.0 });
            continue;
        }
        const char id = def.mel;
        if (id && melCache.count (id) && melCache[id].n == sec.n)
        {
            const auto& M = melCache[id];
            for (auto m : M.notes) { auto [bp, c] = chordAt (base + m.slot);
                melNotes.push_back ({ base + m.slot, m.len, m.p, m.v * dyn / M.dyn, scaleOf (*bp, c), c, lvl, m.x }); }
            if (! M.notes.empty()) prevMel = M.notes.back().p;
            continue;
        }
        std::vector<Mel> out; writeMelody (sec, def, lvl, out);
        melNotes.insert (melNotes.end(), out.begin(), out.end());
        if (id) { Cached cc { sec.n, dyn, {} }; for (auto m : out) { m.slot -= base; cc.notes.push_back (m); } melCache[id] = cc; }
    }
    // a fanfare pickup into the first theme
    {
        const SectionInfo* firstA = nullptr; for (auto& [s, d] : secs) if (d.mel == 'A') { firstA = &s; break; }
        const Mel* firstN = nullptr;
        if (firstA) for (auto& m : melNotes) if (m.slot == firstA->bar0 * barSl) { firstN = &m; break; }
        if (firstA && firstA->bar0 > 0 && firstN && r() < 0.6)
        {
            bool busy = false; for (auto& m : melNotes) if (m.slot >= firstN->slot - 4 && m.slot < firstN->slot) busy = true;
            if (! busy)
            {
                const Mel fn = *firstN; auto [bp, c] = chordAt (fn.slot - 1); const auto sc = scaleOf (*bp, c); const int q = stepIn (fn.p, -4, sc);
                const double offs[] = { -2, -1.333, -0.667 };
                for (int i = 0; i < 3; ++i) melNotes.push_back ({ fn.slot + offs[i], 0.667, q, 60.0 + i * 4, sc, c, 2, 1.0 });
            }
        }
    }
    // flourishes and the second trumpet
    const double orn = S.orn * (lively ? 1.2 : gentle ? 0.6 : 1);
    std::stable_sort (melNotes.begin(), melNotes.end(), [] (const Mel& a, const Mel& b) { return a.slot < b.slot; });
    NoteEv O1; O1.o = true; NoteEv L1; L1.leg = 1; NoteEv OL; OL.o = true; OL.leg = 1; NoteEv H2; H2.h2 = true;
    for (size_t i = 0; i < melNotes.size(); ++i)
    {
        const Mel& m = melNotes[i]; const double len = i + 1 < melNotes.size() ? std::min (m.len, melNotes[i + 1].slot - m.slot) : m.len;
        const int up = stepIn (m.p, 1, m.sc), dn = stepIn (m.p, -1, m.sc); const double x = m.x;
        if (len >= 8 && x < 0.1 * orn)
        {
            const int a = stepIn (m.p, -3, m.sc), b2 = stepIn (m.p, -2, m.sc);
            add (0, m.slot - 1, 0.33, a, m.v - 14, O1); add (0, m.slot - 0.667, 0.33, b2, m.v - 10, OL); add (0, m.slot - 0.333, 0.33, dn, m.v - 6, OL);
            add (0, m.slot, len * 0.96, m.p, m.v + 4, L1);
        }
        else if (len >= 6 && x < 0.22 * orn) { add (0, m.slot, 0.5, dn, m.v - 6, O1); add (0, m.slot + 0.5, len - 0.5, m.p, m.v, L1); }
        else if (len >= 12 && x < 0.28 * orn)
        {
            const double tl = std::min (len - 4, 4.0); int k = 0;
            for (double q = 0; q < tl; q += 1, ++k) add (0, m.slot + q, 1, k % 2 ? up : m.p, m.v - (k % 2 ? 8 : 4), k ? OL : O1);
            add (0, m.slot + tl, len - tl, m.p, m.v - 2, L1);
        }
        else add (0, m.slot, len * (len <= 2 ? 0.8 : 0.94), m.p, m.v);
        if ((m.lvl == 3 || (lively && m.lvl == 2)) && len >= 2) { int h = stepIn (m.p, -2, m.sc); if (h < 60) h = stepIn (m.p, 2, m.sc); add (0, m.slot, len * 0.92, h, m.v - 12, H2); }
    }
    std::stable_sort (notes.begin(), notes.end(), [] (const NoteEv& a, const NoteEv& b) { return a.t != b.t ? a.t < b.t : a.k != b.k ? a.k < b.k : a.p < b.p; });
    // legato marks: a trumpet note straight after the last one slurs from its pitch (repeated notes are tongued)
    const NoteEv* prev = nullptr;
    for (auto& n : notes)
    {
        if (n.k != 0 || n.h2) continue;
        if (prev && n.t - (prev->t + prev->d) < 0.06 && std::abs (n.p - prev->p) <= 7) n.leg = n.p == prev->p ? 0 : prev->p; else n.leg = 0;
        prev = &n;
    }
    // same part, same pitch, overlapping: trim
    for (int k = 0; k < numParts; ++k)
    {
        std::vector<NoteEv*> ns; for (auto& n : notes) if (n.k == k && ! n.dr) ns.push_back (&n);
        for (size_t i = 0; i < ns.size(); ++i)
            for (size_t j = i + 1; j < ns.size() && ns[j]->t < ns[i]->t + ns[i]->d; ++j)
                if (ns[j]->p == ns[i]->p) { ns[i]->d = std::max (0.04, ns[j]->t - ns[i]->t - 0.01); break; }
    }
    song.bars = nb; song.bpb = bpb; song.total = total; song.meter = MT.n;
    song.feel = feels()[fi].upToFirstOccurrenceOf (" ", false, false); song.mode = themeMode; song.home = home; song.far = far;
    for (auto& [s, d] : secs) song.secs.push_back (s);
    for (auto& b : bars) { juce::StringArray cs; for (auto& c : b.ch) cs.add (keyNames()[c.root] + (c.q == 'm' ? "m" : "")); song.barChords.push_back (cs.joinIntoString (" ")); }
    song.name = songName (S);
    return song;
}

// ---------------------------------------------------------------- MIDI
juce::MidiFile toMidi (const Settings& S, const Song& song, const int programs[numParts], const juce::StringArray& names)
{
    juce::MidiFile mf; const int tpq = 480; mf.setTicksPerQuarterNote (tpq);
    const Meter& M = meter (S.sig);
    juce::MidiMessageSequence meta;
    meta.addEvent (juce::MidiMessage::textMetaEvent (3, song.name));
    meta.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::round (60000000.0 / S.bpm)));
    meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (M.num, 1 << M.den));
    mf.addTrack (meta);
    for (int k = 0; k < numParts; ++k)
    {
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::textMetaEvent (3, names[k]));
        seq.addEvent (juce::MidiMessage::programChange (k + 1, programs[k]));
        for (auto& n : song.notes)
            if (n.k == k && ! n.dr)
            {
                const double on = std::round (n.t * tpq), off = std::max (on + 1, std::round ((n.t + n.d) * tpq));
                seq.addEvent (juce::MidiMessage::noteOn (k + 1, n.p, (juce::uint8) n.v), on);
                seq.addEvent (juce::MidiMessage::noteOff (k + 1, n.p), off);
            }
        seq.updateMatchedPairs(); seq.sort();
        mf.addTrack (seq);
    }
    juce::MidiMessageSequence dr; dr.addEvent (juce::MidiMessage::textMetaEvent (3, "Field drums"));
    bool any = false;
    for (auto& n : song.notes)
        if (n.dr) { any = true; const double on = std::round (n.t * tpq);
            dr.addEvent (juce::MidiMessage::noteOn (10, n.p, (juce::uint8) n.v), on); dr.addEvent (juce::MidiMessage::noteOff (10, n.p), on + 60); }
    if (any) { dr.updateMatchedPairs(); dr.sort(); mf.addTrack (dr); }
    return mf;
}

juce::String fileBaseName (const Settings& S, const Song& song)
{
    return juce::File::createLegalFileName (keyNames()[S.key] + " " + juce::String (S.bpm) + "bpm Epic Royal Battle " + styleShort()[S.style] + " - " + song.name);
}
} // namespace erb
