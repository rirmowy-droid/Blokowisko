#include "../Source/Core/SynthPresets.h"
#include "../Source/Core/Chords.h"
#include <cstdio>
#include <string>
using namespace bsynth;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = fopen (path.c_str(), "wb"); const uint32_t n = (uint32_t) L.size(), data = n * 4;
    auto u32 = [&] (uint32_t v) { fwrite (&v, 4, 1, f); }; auto u16 = [&] (uint16_t v) { fwrite (&v, 2, 1, f); };
    fwrite ("RIFF", 1, 4, f); u32 (36 + data); fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2); u32 (sr); u32 (sr * 4); u16 (4); u16 (16); fwrite ("data", 1, 4, f); u32 (data);
    for (uint32_t i = 0; i < n; ++i) { int16_t a = (int16_t) std::lround (blok::clampf (L[i], -1, 1) * 32767), b = (int16_t) std::lround (blok::clampf (R[i], -1, 1) * 32767); fwrite (&a, 2, 1, f); fwrite (&b, 2, 1, f); }
    fclose (f);
}

// odtwarza wygenerowane nuty przez silnik
static void play (const SynthParams& prm, const std::vector<bchords::NoteEv>& ev, int lenTicks, float bpm, int sr, float seconds, std::vector<float>& L, std::vector<float>& R)
{
    Engine e; e.prepare ((float) sr); e.p = prm;
    const int total = (int) (seconds * sr);
    L.assign ((size_t) total, 0); R.assign ((size_t) total, 0);
    const double ticksPerSample = bpm / 60.0 * bchords::kPpq / sr;
    struct On { int sample; int note; float vel; bool on; };
    std::vector<On> sched;
    for (int rep = 0; rep * lenTicks * (1.0 / ticksPerSample) < total; ++rep)
        for (const auto& n : ev)
        {
            sched.push_back ({ (int) ((n.start + rep * lenTicks) / ticksPerSample), n.note, n.vel / 127.0f, true });
            sched.push_back ({ (int) ((n.start + n.len + rep * lenTicks) / ticksPerSample), n.note, 0, false });
        }
    std::stable_sort (sched.begin(), sched.end(), [] (const On& a, const On& b) { return a.sample < b.sample || (a.sample == b.sample && ! a.on && b.on); });
    size_t k = 0; int pos = 0;
    while (pos < total)
    {
        while (k < sched.size() && sched[k].sample <= pos) { if (sched[k].on) e.noteOn (sched[k].note, sched[k].vel); else e.noteOff (sched[k].note); ++k; }
        int next = total;
        if (k < sched.size()) next = std::min (next, sched[k].sample);
        next = std::min (next, pos + 256);
        if (next <= pos) next = pos + 1;
        e.render (L.data() + pos, R.data() + pos, next - pos, bpm);
        pos = next;
    }
}

int main (int argc, char** argv)
{
    const int sr = 48000;
    const bool trims = argc > 1 && std::string (argv[1]) == "--trims";
    const std::string out = argc > 1 && ! trims ? argv[1] : "out";
    bchords::Settings s; s.key = 9; s.prog = 0;
    auto raw = makePresets();
    const auto& ps = trims ? raw : presets();
    if (trims) printf ("// Glosnosc presetow (generuje: test/render_synth --trims)\ninline const std::vector<float> kSynthTrims { ");
    for (size_t i = 0; i < ps.size(); ++i)
    {
        auto st = s;
        if (ps[i].mono) { st.bassRhythm = 1; } else { st.chordRhythm = ps[i].p.aA > 0.1f ? 0 : 1; }
        auto g = bchords::generate (st);
        auto& ev = ps[i].mono ? g.bass : g.chords;
        auto prm = ps[i].p;
        if (ps[i].mono && std::string (ps[i].name).find ("lead") != std::string::npos) { st.bassRhythm = 3; g = bchords::generate (st); ev = g.bass; }
        if (std::string (ps[i].name).find ("arp") != std::string::npos) { st.chordRhythm = 5; g = bchords::generate (st); ev = g.chords; }
        std::vector<float> L, R;
        play (prm, ev, g.lengthTicks, 120, sr, 8.0f, L, R);
        double rms = 0; float pk = 0; bool bad = false;
        for (size_t n = 0; n < L.size(); ++n) { rms += 0.5 * (L[n] * L[n] + R[n] * R[n]); pk = std::max (pk, std::max (std::fabs (L[n]), std::fabs (R[n]))); if (! std::isfinite (L[n])) bad = true; }
        const double rdb = 10 * std::log10 (rms / L.size() + 1e-12);
        if (trims) { const double target = -20.0; printf ("%s%.3ff", i ? ", " : "", std::min (1.5, prm.volume * std::pow (10.0, (target - rdb) / 20.0))); continue; }
        printf ("%2zu %-24s %-17s %-6s RMS %6.1f dB  szczyt %.2f %s\n", i + 1, ps[i].name, regionName (ps[i].region), ps[i].era ? "modern" : "old", rdb, pk, bad ? "NaN!" : "");
        char nm[256]; snprintf (nm, sizeof nm, "%s/syn_%02zu.wav", out.c_str(), i + 1); writeWav (nm, L, R, sr);
    }
    if (trims) { printf (" };\n"); return 0; }
    // MIDI: wszystkie progresje (akordy osemkami + bas osemkami) w a-moll
    for (size_t p = 0; p < bchords::progressions().size(); ++p)
    {
        auto st = s; st.prog = (int) p; st.chordRhythm = 0; st.bassRhythm = 1;
        for (int what = 0; what < 2; ++what)
        {
            auto bytes = bchords::toMidi (st, what, 120);
            char nm[300]; snprintf (nm, sizeof nm, "%s/midi/%02zu_%s_%s.mid", out.c_str(), p + 1, blok::safeFileName (bchords::progressions()[p].name).c_str(), what ? "bas" : "akordy");
            FILE* f = fopen (nm, "wb"); fwrite (bytes.data(), 1, bytes.size(), f); fclose (f);
        }
        printf ("%-30s %s\n", bchords::progressions()[p].name, [&] { std::string r; for (auto& n : bchords::generate (st).names) r += n + " "; return r; }().c_str());
    }
    // test obciazeniowy: szybkie nuty, rezonans max, wszystkie filtry
    for (int ft = 0; ft < 3; ++ft)
    {
        SynthParams prm; prm.filterType = ft; prm.reso = 1; prm.drive = 1; prm.fenv = 1; prm.fm = 1; prm.echoMix = 1; prm.echoFb = 1; prm.room = 2; prm.roomMix = 1; prm.ens = 2; prm.ensMix = 1; prm.lfoCutoff = 1;
        auto st = s; st.chordRhythm = 6; auto g = bchords::generate (st);
        std::vector<float> L, R; play (prm, g.chords, g.lengthTicks, 180, sr, 4, L, R);
        for (float x : L) if (! std::isfinite (x) || std::fabs (x) > 0.98f) { printf ("PROBLEM filtr %d\n", ft); break; }
    }
    printf ("test obciazeniowy zakonczony\n");
}
