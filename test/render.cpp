#include "../Source/Core/Engine.h"
#include "../Source/Core/MidiWriter.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace blok;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = fopen (path.c_str(), "wb");
    const uint32_t n = (uint32_t) L.size(), data = n * 4;
    auto u32 = [&] (uint32_t v) { fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { fwrite (&v, 2, 1, f); };
    fwrite ("RIFF", 1, 4, f); u32 (36 + data); fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (sr); u32 (sr * 4); u16 (4); u16 (16);
    fwrite ("data", 1, 4, f); u32 (data);
    for (uint32_t i = 0; i < n; ++i)
    {
        int16_t a = (int16_t) std::lround (clampf (L[i], -1, 1) * 32767), b = (int16_t) std::lround (clampf (R[i], -1, 1) * 32767);
        fwrite (&a, 2, 1, f); fwrite (&b, 2, 1, f);
    }
    fclose (f);
}

static void render (Engine& e, const Pattern& pat, int machineIdx, float seconds, std::vector<float>& L, std::vector<float>& R, int sr, bool kitRoll = false)
{
    e.pattern = pat; e.p.machine = machineIdx; e.p.swing = pat.swing;
    const int block = 256; const int total = (int) (seconds * sr);
    Transport tr; tr.playing = ! kitRoll; tr.bpm = pat.bpm;
    std::vector<float> bl (block), br (block);
    int lane = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        tr.ppq = (double) pos / sr * tr.bpm / 60.0;
        std::vector<Event> ev;
        if (kitRoll && pos % (int) (1.3 * sr) < block && lane < kNumLanes) ev.push_back ({ 0, lane++, 1.0f });
        e.process (bl.data(), br.data(), n, tr, ev.data(), (int) ev.size());
        L.insert (L.end(), bl.begin(), bl.begin() + n); R.insert (R.end(), br.begin(), br.begin() + n);
    }
}

int main (int argc, char** argv)
{
    const std::string out = argc > 1 ? argv[1] : "out";
    const int sr = 48000;
    Engine e; e.prepare ((float) sr, 512);
    if (getenv ("DRY")) { e.p.hannett = 0; e.p.plate = 0; e.p.tape = 0; }
    const auto& lib = library();
    printf ("wzorow: %zu\n", lib.size());
    // 1) kazdy automat: przeglad zestawu + rytm
    const int demoPat[7] = { 12, 15, 9, 18, 6, 17, 13 };
    for (int m = 0; m < 7; ++m)
    {
        std::vector<float> L, R;
        render (e, lib[0], m, 13.2f, L, R, sr, true);
        render (e, lib[(size_t) demoPat[m]], m, 8.0f, L, R, sr);
        float pk = 0; bool bad = false;
        for (size_t i = 0; i < L.size(); ++i) { pk = std::max (pk, std::max (std::fabs (L[i]), std::fabs (R[i]))); if (! std::isfinite (L[i])) bad = true; }
        printf ("%-20s szczyt %.3f %s  (%s)\n", machine (m).name, pk, bad ? "NaN!" : "", lib[(size_t) demoPat[m]].name.c_str());
        writeWav (out + "/automat_" + std::to_string (m) + ".wav", L, R, sr);
        std::vector<float> L2, R2;
        render (e, lib[(size_t) demoPat[m]], m, 9.0f, L2, R2, sr);
        writeWav (out + "/rytm_" + std::to_string (m) + ".wav", L2, R2, sr);
    }
    // 2) wszystkie wzory na Osiemsetce (kontrola sekwencera)
    for (size_t i = 0; i < lib.size(); ++i)
    {
        auto bytes = patternToMidi (lib[i], lib[i].category == "Przejścia" ? 1 : 4);
        char nm[256]; snprintf (nm, sizeof nm, "%s/midi/%02zu_%s.mid", out.c_str(), i + 1, safeFileName (lib[i].name).c_str());
        FILE* f = fopen (nm, "wb"); fwrite (bytes.data(), 1, bytes.size(), f); fclose (f);
    }
    // 3) efekty: Hannett + plyta + tasma
    {
        std::vector<float> L, R;
        e.p.hannett = 0.6f; e.p.hannettMs = 28; e.p.plate = 0.5f; e.p.tape = 0.5f;
        render (e, lib[7], 4, 8.0f, L, R, sr);
        writeWav (out + "/efekty_hannett.wav", L, R, sr);
    }
    return 0;
}
