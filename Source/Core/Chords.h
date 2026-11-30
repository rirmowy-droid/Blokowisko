// Blokowisko Synth - generator akordow i linii basu (bez JUCE)
#pragma once
#include "MidiWriter.h"
#include <cmath>
#include <string>
#include <vector>

namespace bchords
{
enum Q { Maj = 0, Min, Sus2, Maj7, Min7, Dom7, Dim };

struct ChordDef { int root; Q q; int bass = -1; };   // root/bass: poltony od toniki, bass -1 = jak root
struct Progression { const char* name; const char* hint; std::vector<ChordDef> chords; };

inline const std::vector<Progression>& progressions()
{
    static const std::vector<Progression> v = {
        { "i – VI – III – VII", "Klasyk zimnej fali i darkwave'u (w a-moll: Am F C G).", { {0,Min}, {8,Maj}, {3,Maj}, {10,Maj} } },
        { "i – VII – VI – VII", "Kołysanie między molem a dwoma durami (Am G F G).", { {0,Min}, {10,Maj}, {8,Maj}, {10,Maj} } },
        { "i – iv", "Dwa akordy w kółko – trans, dużo miejsca na bas i wokal (Am Dm).", { {0,Min}, {5,Min} } },
        { "i – VI", "Najprostszy smutek z bloku (Am F).", { {0,Min}, {8,Maj} } },
        { "i – bII (frygijski)", "Gotycki półton w górę (Am A#).", { {0,Min}, {1,Maj} } },
        { "i – VI – VII – VII", "Narastanie do VII i powrót (Am F G G).", { {0,Min}, {8,Maj}, {10,Maj}, {10,Maj} } },
        { "Jeden akord", "Jeden durowy akord przez cały czas – melodię niosą bas i syntezator (tak gra gitara w „Love Will Tear Us Apart”).", { {0,Maj} } },
        { "i – v – VI – iv", "Molowa dominanta, bardzo melancholijnie (Am Em F Dm).", { {0,Min}, {7,Min}, {8,Maj}, {5,Min} } },
        { "i – III – VII – IV (dorycki)", "Jaśniejszy, dorycki kolor (Am C G D).", { {0,Min}, {3,Maj}, {10,Maj}, {5,Maj} } },
        { "i – iv – VII – III", "Krąg kwintowy w molu (Am Dm G C).", { {0,Min}, {5,Min}, {10,Maj}, {3,Maj} } },
        { "VI – VII – i – i", "Wznoszenie do toniki (F G Am Am).", { {8,Maj}, {10,Maj}, {0,Min}, {0,Min} } },
        { "Opadający bas", "Ten sam akord, a bas schodzi chromatycznie (Am Am/G Am/F# Fmaj7).", { {0,Min,0}, {0,Min,10}, {0,Min,9}, {8,Maj7,8} } },
        { "Darkwave sus", "Zawieszone i septymowe akordy, mgliście (Asus2 Fmaj7 C G).", { {0,Sus2}, {8,Maj7}, {3,Maj}, {10,Maj} } },
        { "i – i – VI – VII", "Długo na tonice, potem szybki obrót (Am Am F G).", { {0,Min}, {0,Min}, {8,Maj}, {10,Maj} } },
        { "I – V – vi – IV (dur)", "Durowy new wave, jaśniej i bardziej przebojowo (w C-dur: C G Am F).", { {0,Maj}, {7,Maj}, {9,Min}, {5,Maj} } },
    };
    return v;
}

inline const char* chordRhythmName (int r)
{
    static const char* n[] = { "Plama (cała nuta)", "Ósemki", "Ćwierćnuty", "Na „i” (off-beat)", "Synkopa 3-3-2",
                                "Arpeggio ósemkowe", "Arpeggio 16 (góra-dół)", "Szarpane szesnastki" };
    return n[std::clamp (r, 0, 7)];
}
constexpr int kNumChordRhythms = 8;
inline const char* bassRhythmName (int r)
{
    static const char* n[] = { "Cała nuta", "Ósemki", "Oktawy", "Melodyczny (wysoko)", "Galop" };
    return n[std::clamp (r, 0, 4)];
}
constexpr int kNumBassRhythms = 5;

inline const char* noteName (int pc)
{
    static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; // jak w piano rollu FL
    return n[((pc % 12) + 12) % 12];
}

struct Settings
{
    int key = 9;            // A
    int prog = 0;
    int chordLen = 1;       // 0 = pol taktu, 1 = takt, 2 = dwa takty
    int chordRhythm = 0;
    int bassRhythm = 1;
    int octave = 0;
    bool sevenths = false;
};

struct NoteEv { int start, len, note, vel; };
constexpr int kPpq = 96, kStep = kPpq / 4;

inline std::vector<int> intervals (Q q)
{
    switch (q)
    {
        case Maj:  return { 0, 4, 7 };
        case Min:  return { 0, 3, 7 };
        case Sus2: return { 0, 2, 7 };
        case Maj7: return { 0, 4, 7, 11 };
        case Min7: return { 0, 3, 7, 10 };
        case Dom7: return { 0, 4, 7, 10 };
        default:   return { 0, 3, 6 };
    }
}

inline Q withSeventh (const ChordDef& c)
{
    switch (c.q)
    {
        case Maj: return (c.root == 10 || c.root == 7) ? Dom7 : Maj7;
        case Min: return Min7;
        default:  return c.q;
    }
}

inline std::string chordName (const Settings& s, const ChordDef& c)
{
    const Q q = s.sevenths ? withSeventh (c) : c.q;
    std::string n = noteName (s.key + c.root);
    switch (q)
    {
        case Min: n += "m"; break; case Sus2: n += "sus2"; break; case Maj7: n += "maj7"; break;
        case Min7: n += "m7"; break; case Dom7: n += "7"; break; case Dim: n += "dim"; break; default: break;
    }
    if (c.bass >= 0 && c.bass != c.root) { n += "/"; n += noteName (s.key + c.bass); }
    return n;
}

inline int stepsPerChord (const Settings& s) { return s.chordLen == 0 ? 8 : (s.chordLen == 2 ? 32 : 16); }
inline int totalSteps (const Settings& s) { return stepsPerChord (s) * (int) progressions()[(size_t) std::clamp (s.prog, 0, (int) progressions().size() - 1)].chords.size(); }

// voice leading: wybierz przewrot najblizszy poprzedniemu akordowi
inline std::vector<int> voice (const std::vector<int>& iv, int pc, double target)
{
    std::vector<int> best; double bestCost = 1e9;
    const int n = (int) iv.size();
    for (int inv = 0; inv < n; ++inv)
        for (int oct = 2; oct <= 6; ++oct)
        {
            std::vector<int> v;
            for (int k = 0; k < n; ++k) { const int idx = (k + inv) % n; v.push_back (12 * oct + pc + iv[(size_t) idx] + (k + inv >= n ? 12 : 0)); }
            for (size_t k = 1; k < v.size(); ++k) while (v[k] <= v[k - 1]) v[k] += 12;
            double mean = 0; for (int x : v) mean += x; mean /= n;
            const double cost = std::fabs (mean - target) + (v.back() - v.front() > 14 ? 3 : 0);
            if (cost < bestCost) { bestCost = cost; best = v; }
        }
    return best;
}

struct Generated { std::vector<NoteEv> chords, bass; int lengthTicks = 0; std::vector<std::string> names; };

inline Generated generate (const Settings& s)
{
    Generated g;
    const auto& pr = progressions()[(size_t) std::clamp (s.prog, 0, (int) progressions().size() - 1)];
    const int S = stepsPerChord (s);
    const double center = 64.0 + 12.0 * s.octave;
    double target = center;
    int t0 = 0;
    for (const auto& c : pr.chords)
    {
        g.names.push_back (chordName (s, c));
        const Q q = s.sevenths ? withSeventh (c) : c.q;
        auto v = voice (intervals (q), ((s.key + c.root) % 12 + 12) % 12, target);
        double mean = 0; for (int x : v) mean += x; target = 0.5 * (mean / (double) v.size()) + 0.5 * center;

        // akordy
        auto hit = [&] (int step, float lenSteps, int vel) {
            if (step >= S) return;
            const int len = std::max (6, (int) (lenSteps * kStep) - 4);
            for (int n : v) g.chords.push_back ({ t0 + step * kStep, len, n, vel });
        };
        std::vector<int> arp = v; arp.push_back (v.front() + 12);
        switch (s.chordRhythm)
        {
            case 0: hit (0, (float) S, 92); break;
            case 1: for (int st = 0; st < S; st += 2) hit (st, 1.6f, st % 4 == 0 ? 96 : 80); break;
            case 2: for (int st = 0; st < S; st += 4) hit (st, 3.0f, st % 16 == 0 ? 100 : 86); break;
            case 3: for (int st = 2; st < S; st += 4) hit (st, 1.5f, 92); break;
            case 4: for (int b = 0; b < S; b += 16) { hit (b, 5, 100); hit (b + 6, 5, 88); hit (b + 12, 3.5f, 92); } break;
            case 5: { int k = 0; for (int st = 0; st < S; st += 2, ++k) g.chords.push_back ({ t0 + st * kStep, 2 * kStep - 6, arp[(size_t) (k % (int) arp.size())], k % 4 == 0 ? 100 : 84 }); } break;
            case 6:
            {
                std::vector<int> ud = arp; for (int k = (int) arp.size() - 2; k > 0; --k) ud.push_back (arp[(size_t) k]);
                int k = 0; for (int st = 0; st < S; ++st, ++k) g.chords.push_back ({ t0 + st * kStep, kStep - 4, ud[(size_t) (k % (int) ud.size())], k % 4 == 0 ? 100 : 78 });
            } break;
            default:
            {
                static const char* pat = "x.x.xx.x.x.xx.x.";
                for (int st = 0; st < S; ++st) if (pat[st % 16] == 'x') hit (st, 0.8f, st % 4 == 0 ? 98 : 80);
            } break;
        }

        // bas
        const int bpc = ((s.key + (c.bass >= 0 ? c.bass : c.root)) % 12 + 12) % 12;
        int bn = 36 + bpc; if (bn > 43) bn -= 12;
        auto b = [&] (int st, float lenSteps, int note, int vel) { if (st < S) g.bass.push_back ({ t0 + st * kStep, std::max (6, (int) (lenSteps * kStep) - 4), note, vel }); };
        const int fifth = bn + 7;
        switch (s.bassRhythm)
        {
            case 0: b (0, (float) S, bn, 100); break;
            case 1: for (int st = 0; st < S; st += 2) b (st, 1.7f, bn, st % 4 == 0 ? 104 : 90); break;
            case 2: for (int st = 0; st < S; st += 2) b (st, 1.7f, (st / 2) % 2 ? bn + 12 : bn, 96); break;
            case 3: { const int hiN[4] = { bn + 12, fifth + 12, bn + 24, fifth + 12 }; int k = 0; for (int st = 0; st < S; st += 2, ++k) b (st, 1.8f, hiN[k % 4], k % 4 == 0 ? 104 : 92); } break;
            default: for (int st = 0; st < S; st += 4) { b (st, 1.6f, bn, 104); b (st + 2, 0.8f, bn, 86); b (st + 3, 0.8f, bn, 90); } break;
        }
        t0 += S * kStep;
    }
    g.lengthTicks = t0;
    return g;
}

// zapis do MIDI: jedna lub kilka sciezek (format 1)
inline void trackBytes (std::vector<uint8_t>& out, const std::vector<NoteEv>& ev, int repeats, int lenTicks, const std::string& name, int channel, float bpm, bool withTempo)
{
    std::vector<uint8_t> trk;
    using blok::putVarLen;
    putVarLen (trk, 0); trk.insert (trk.end(), { 0xFF, 0x03 }); putVarLen (trk, (uint32_t) name.size()); trk.insert (trk.end(), name.begin(), name.end());
    if (withTempo)
    {
        const uint32_t uspq = (uint32_t) (60000000.0 / std::max (20.0f, bpm));
        putVarLen (trk, 0); trk.insert (trk.end(), { 0xFF, 0x51, 0x03, (uint8_t) (uspq >> 16), (uint8_t) (uspq >> 8), (uint8_t) uspq });
        putVarLen (trk, 0); trk.insert (trk.end(), { 0xFF, 0x58, 0x04, 4, 2, 24, 8 });
    }
    struct E { uint32_t t; uint8_t a, b, c; };
    std::vector<E> es;
    for (int r = 0; r < repeats; ++r)
        for (const auto& e : ev)
        {
            const uint32_t t = (uint32_t) (e.start + r * lenTicks);
            es.push_back ({ t, (uint8_t) (0x90 | channel), (uint8_t) std::clamp (e.note, 0, 127), (uint8_t) std::clamp (e.vel, 1, 127) });
            es.push_back ({ t + (uint32_t) e.len, (uint8_t) (0x80 | channel), (uint8_t) std::clamp (e.note, 0, 127), 0 });
        }
    std::stable_sort (es.begin(), es.end(), [] (const E& x, const E& y) { return x.t < y.t || (x.t == y.t && (x.a & 0xF0) < (y.a & 0xF0)); });
    uint32_t last = 0;
    for (const auto& e : es) { putVarLen (trk, e.t - last); last = e.t; trk.push_back (e.a); trk.push_back (e.b); trk.push_back (e.c); }
    const uint32_t end = (uint32_t) (repeats * lenTicks);
    putVarLen (trk, end > last ? end - last : 0); trk.insert (trk.end(), { 0xFF, 0x2F, 0x00 });
    out.insert (out.end(), { 'M','T','r','k' });
    const uint32_t L = (uint32_t) trk.size();
    out.insert (out.end(), { (uint8_t) (L >> 24), (uint8_t) (L >> 16), (uint8_t) (L >> 8), (uint8_t) L });
    out.insert (out.end(), trk.begin(), trk.end());
}

// what: 0 = akordy, 1 = bas, 2 = obie sciezki
inline std::vector<uint8_t> toMidi (const Settings& s, int what, float bpm)
{
    const auto g = generate (s);
    const int repeats = std::max (1, (16 * 4 * kStep + g.lengthTicks - 1) / std::max (1, g.lengthTicks)); // min. 4 takty
    const auto& pr = progressions()[(size_t) std::clamp (s.prog, 0, (int) progressions().size() - 1)];
    const std::string base = std::string ("Blokowisko - ") + pr.name;
    const int ntr = what == 2 ? 2 : 1;
    std::vector<uint8_t> f { 'M','T','h','d', 0,0,0,6, 0, (uint8_t) (ntr == 2 ? 1 : 0), 0, (uint8_t) ntr, (uint8_t) (kPpq >> 8), (uint8_t) kPpq };
    if (what == 0 || what == 2) trackBytes (f, g.chords, repeats, g.lengthTicks, base + " (akordy)", 0, bpm, true);
    if (what == 1 || what == 2) trackBytes (f, g.bass, repeats, g.lengthTicks, base + " (bas)", what == 2 ? 1 : 0, bpm, what == 1);
    return f;
}
} // namespace bchords
