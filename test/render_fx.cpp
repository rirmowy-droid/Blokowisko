#include "../Source/Core/FxCore.h"
#include "../Source/Core/Engine.h"
#include <cstdio>
#include <string>
using namespace blokfx;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = fopen (path.c_str(), "wb");
    const uint32_t n = (uint32_t) L.size(), data = n * 4;
    auto u32 = [&] (uint32_t v) { fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { fwrite (&v, 2, 1, f); };
    fwrite ("RIFF", 1, 4, f); u32 (36 + data); fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (sr); u32 (sr * 4); u16 (4); u16 (16);
    fwrite ("data", 1, 4, f); u32 (data);
    for (uint32_t i = 0; i < n; ++i) { int16_t a = (int16_t) std::lround (blok::clampf (L[i], -1, 1) * 32767), b = (int16_t) std::lround (blok::clampf (R[i], -1, 1) * 32767); fwrite (&a, 2, 1, f); fwrite (&b, 2, 1, f); }
    fclose (f);
}

// Karplus-Strong: gitara / bas
struct KS { std::vector<float> b; size_t i = 0; float last = 0, damp;
    void pluck (float f, float sr, blok::Rng& r, float bright) { b.assign ((size_t) (sr / f), 0); for (auto& x : b) x = r.next() * 0.5f; i = 0; damp = bright; }
    float tick() { if (b.empty()) return 0; float x = b[i]; size_t j = (i + 1) % b.size(); float y = damp * 0.5f * (x + b[j]) + (1 - damp) * last; last = y; b[i] = y * 0.996f; i = j; return x; } };

static std::vector<float> source (const std::string& kind, int sr, float sec)
{
    std::vector<float> o ((size_t) (sr * sec), 0);
    blok::Rng r (7);
    const float bpm = 132, eighth = 60.0f / bpm / 2;
    if (kind == "Master")
    {
        auto g = source ("Gitara", sr, sec), b = source ("Bas", sr, sec), d = source ("Bębny", sr, sec);
        for (size_t n = 0; n < o.size(); ++n) o[n] = 1.3f * g[n] + 1.3f * b[n] + 2.6f * d[n]; // jak typowy miks: szczyty ok. -1 dBFS
        return o;
    }
    if (kind == "Gitara" || kind == "Wokal")
    {
        // arpeggio Em - C - G - D (wysoko, jak post-punk)
        const float chords[4][3] = { { 329.6f, 493.9f, 659.3f }, { 261.6f, 392.0f, 523.3f }, { 392.0f, 493.9f, 587.3f }, { 293.7f, 440.0f, 587.3f } };
        std::array<KS, 3> s;
        int step = 0;
        for (size_t n = 0; n < o.size(); ++n)
        {
            if (n % (size_t) (eighth * sr) == 0) { int c = (step / 8) % 4; s[(size_t) (step % 3)].pluck (chords[c][step % 3], (float) sr, r, 0.98f); ++step; }
            float y = 0; for (auto& k : s) y += k.tick();
            o[n] = y * 0.25f;
        }
    }
    else if (kind == "Bas")
    {
        const float notes[8] = { 82.4f, 82.4f, 98.0f, 110.0f, 130.8f, 123.5f, 110.0f, 98.0f };
        KS s; int step = 0;
        for (size_t n = 0; n < o.size(); ++n)
        {
            if (n % (size_t) (eighth * sr) == 0) { s.pluck (notes[step % 8] * 2, (float) sr, r, 0.9f); ++step; }
            o[n] = s.tick() * 0.35f;
        }
    }
    else if (kind == "Syntezator")
    {
        const float ch[2][3] = { { 164.8f, 196.0f, 246.9f }, { 130.8f, 164.8f, 196.0f } };
        float ph[3] = {}; blok::OnePole lp; lp.setLP (2500, (float) sr);
        for (size_t n = 0; n < o.size(); ++n)
        {
            int c = (int) (n / (size_t) (sr * 2)) % 2; float y = 0;
            for (int k = 0; k < 3; ++k) { ph[k] += ch[c][k] / sr; ph[k] -= std::floor (ph[k]); y += 2 * ph[k] - 1; }
            o[n] = lp.lp (y) * 0.1f;
        }
    }
    else // bebny z Blokowiska
    {
        blok::Engine e; e.prepare ((float) sr, 256); e.p.hannett = 0; e.p.plate = 0; e.p.tape = 0; e.pattern = blok::library()[0];
        blok::Transport tr; tr.playing = true; tr.bpm = bpm;
        std::vector<float> l (256), rr (256);
        for (size_t pos = 0; pos < o.size(); pos += 256)
        {
            int n = (int) std::min<size_t> (256, o.size() - pos);
            tr.ppq = (double) pos / sr * bpm / 60.0;
            e.process (l.data(), rr.data(), n, tr, nullptr, 0);
            for (int i = 0; i < n; ++i) o[pos + (size_t) i] = 0.5f * (l[(size_t) i] + rr[(size_t) i]) * 0.5f;
        }
    }
    return o;
}

static double measure (const FxParams& prm, const std::string& kind, int sr, std::vector<float>* outL = nullptr, std::vector<float>* outR = nullptr, float* peak = nullptr)
{
    auto src = source (kind, sr, 7.0f);
    Chain c; c.prepare ((float) sr); c.p = prm;
    std::vector<float> L = src, R = src;
    for (size_t pos = 0; pos < L.size(); pos += 512) c.process (L.data() + pos, R.data() + pos, (int) std::min<size_t> (512, L.size() - pos), 132);
    double rmsIn = 0, rmsOut = 0; float pk = 0;
    for (size_t n = 0; n < L.size(); ++n) { rmsIn += src[n] * src[n]; rmsOut += 0.5 * (L[n] * L[n] + R[n] * R[n]); pk = std::max (pk, std::max (std::fabs (L[n]), std::fabs (R[n]))); if (! std::isfinite (L[n])) pk = 99; }
    if (outL) *outL = L; if (outR) *outR = R; if (peak) *peak = pk;
    return 10 * std::log10 (rmsOut / std::max (rmsIn, 1e-12));
}

int main (int argc, char** argv)
{
    const int sr = 48000;
    if (argc > 1 && std::string (argv[1]) == "--trims")
    {
        auto raw = makePresets();
        printf ("// Wyrownanie glosnosci presetow w dB (generuje: test/render_fx --trims). Dolaczane wewnatrz namespace blokfx.\n");
        printf ("inline const std::array<float, %zu> kPresetTrims {", raw.size());
        for (size_t i = 0; i < raw.size(); ++i)
        {
            auto prm = raw[i].p; prm.outDb = 0;
            const double ch = measure (prm, raw[i].source, sr);
            printf ("%s%.1ff", i ? ", " : " ", std::round (((std::string (raw[i].source) == "Master" ? 0.0 : 2.0) - ch) * 10) / 10);
        }
        printf (" };\n");
        return 0;
    }
    const std::string out = argc > 1 ? argv[1] : "out";
    const auto& ps = presets();
    for (size_t i = 0; i < ps.size(); ++i)
    {
        std::vector<float> L, R; float pk = 0;
        const double ch = measure (ps[i].p, ps[i].source, sr, &L, &R, &pk);
        printf ("%2zu %-26s %-17s %-6s %-10s szczyt %.2f  zmiana %+5.1f dB\n", i + 1, ps[i].name, regionName (ps[i].region), ps[i].era ? "modern" : "old", ps[i].source, pk, ch);
        char nm[300]; snprintf (nm, sizeof nm, "%s/fx_%02zu.wav", out.c_str(), i + 1);
        writeWav (nm, L, R, sr);
    }
    // ten sam preset w obu epokach
    for (int e = 0; e < 2; ++e)
    {
        auto prm = ps[0].p; prm.era = e; std::vector<float> L, R;
        measure (prm, "Gitara", sr, &L, &R);
        writeWav (out + (e ? "/era_modern.wav" : "/era_old.wav"), L, R, sr);
    }
    { auto src = source ("Gitara", sr, 7.0f); writeWav (out + "/fx_sucho_gitara.wav", src, src, sr); }
    // test obciazeniowy: wszystko na maksa, kazdy wzmacniacz i modulacja
    for (int a = 0; a < kNumAmps; ++a)
        for (int m = 0; m < kNumMods; ++m)
        {
            auto src = source ("Gitara", sr, 3.0f);
            Chain c; c.prepare ((float) sr);
            c.p = mk (a, 1, 1, 1, 1, 1, m, 10, 1, 1, 0, 1000, 1.05f, 1, 1, 1, 3, 1, 1, 1, 1, 12); c.p.era = (a + m) % 3; c.p.roomType = (m % 2) ? 4 : 3; c.p.lowCut = 300;
            std::vector<float> L = src, R = src;
            for (size_t pos = 0; pos < L.size(); pos += 128) c.process (L.data() + pos, R.data() + pos, (int) std::min<size_t> (128, L.size() - pos), 0);
            for (float x : L) if (! std::isfinite (x) || std::fabs (x) > 0.98f) { printf ("PROBLEM amp %d mod %d: %f\n", a, m, x); break; }
        }
    printf ("test obciazeniowy zakonczony\n");
}
