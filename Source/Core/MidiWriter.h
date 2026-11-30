// Blokowisko - zapis wzoru do pliku MIDI (Standard MIDI File, format 0)
#pragma once
#include "Patterns.h"
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace blok
{
inline void putVarLen (std::vector<uint8_t>& o, uint32_t v)
{
    uint8_t tmp[5]; int n = 0;
    tmp[n++] = (uint8_t) (v & 0x7F);
    while ((v >>= 7) != 0) tmp[n++] = (uint8_t) ((v & 0x7F) | 0x80);
    while (n--) o.push_back (tmp[n]);
}

// bars = ile taktow nagrac (wzor jest powtarzany); channel 0..15 (9 = perkusja GM)
inline std::vector<uint8_t> patternToMidi (const Pattern& p, int bars = 4, int channel = 9, float swingOverride = -1)
{
    const int ppq = 96, tick16 = ppq / 4, noteLen = tick16 / 2;
    const float swing = swingOverride >= 0 ? swingOverride : p.swing;
    const int len = std::max (1, p.length);
    const bool threeFour = (len % 12 == 0) && (len % 16 != 0);
    const int stepsPerBar = threeFour ? 12 : 16;
    const int totalSteps = std::max (len, ((stepsPerBar * bars + len - 1) / len) * len);

    struct Ev { uint32_t t; uint8_t a, b, c; };
    std::vector<Ev> evs;
    for (int s = 0; s < totalSteps; ++s)
    {
        const int st = s % len;
        const uint32_t t0 = (uint32_t) (s * tick16 + ((s & 1) ? (int) (swing * tick16) : 0));
        for (int l = 0; l < kNumLanes; ++l)
        {
            const uint8_t v = p.steps[(size_t) l][(size_t) st];
            if (! v) continue;
            const uint8_t note = (uint8_t) kLaneNote[(size_t) l];
            evs.push_back ({ t0, (uint8_t) (0x90 | channel), note, (uint8_t) (v == 2 ? 120 : 92) });
            evs.push_back ({ t0 + (uint32_t) noteLen, (uint8_t) (0x80 | channel), note, 0 });
        }
    }
    std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t || (a.t == b.t && (a.a & 0xF0) < (b.a & 0xF0)); });

    std::vector<uint8_t> trk;
    // nazwa sciezki
    std::string nm = "Blokowisko - " + p.name;
    putVarLen (trk, 0); trk.insert (trk.end(), { 0xFF, 0x03 }); putVarLen (trk, (uint32_t) nm.size()); trk.insert (trk.end(), nm.begin(), nm.end());
    // tempo
    const uint32_t uspq = (uint32_t) (60000000.0 / std::max (20.0f, p.bpm));
    putVarLen (trk, 0); trk.insert (trk.end(), { 0xFF, 0x51, 0x03, (uint8_t) (uspq >> 16), (uint8_t) (uspq >> 8), (uint8_t) uspq });
    // metrum
    putVarLen (trk, 0); trk.insert (trk.end(), { 0xFF, 0x58, 0x04, (uint8_t) (threeFour ? (len == 12 && p.name.find ("6/8") != std::string::npos ? 6 : 3) : 4),
                                                 (uint8_t) (threeFour && p.name.find ("6/8") != std::string::npos ? 3 : 2), 24, 8 });
    uint32_t last = 0;
    for (const auto& e : evs)
    {
        putVarLen (trk, e.t - last); last = e.t;
        trk.push_back (e.a); trk.push_back (e.b); trk.push_back (e.c);
    }
    const uint32_t end = (uint32_t) (totalSteps * tick16);
    putVarLen (trk, end > last ? end - last : 0); trk.insert (trk.end(), { 0xFF, 0x2F, 0x00 });

    std::vector<uint8_t> f { 'M','T','h','d', 0,0,0,6, 0,0, 0,1, (uint8_t) (ppq >> 8), (uint8_t) ppq, 'M','T','r','k' };
    const uint32_t L = (uint32_t) trk.size();
    f.insert (f.end(), { (uint8_t) (L >> 24), (uint8_t) (L >> 16), (uint8_t) (L >> 8), (uint8_t) L });
    f.insert (f.end(), trk.begin(), trk.end());
    return f;
}

// bezpieczna nazwa pliku (polskie litery -> ASCII, bez ukosnikow)
inline std::string safeFileName (const std::string& in)
{
    static const struct { unsigned char a, b; char c; } pl[] = {
        {0xC4,0x85,'a'},{0xC4,0x84,'A'},{0xC4,0x87,'c'},{0xC4,0x86,'C'},{0xC4,0x99,'e'},{0xC4,0x98,'E'},
        {0xC5,0x82,'l'},{0xC5,0x81,'L'},{0xC5,0x84,'n'},{0xC5,0x83,'N'},{0xC3,0xB3,'o'},{0xC3,0x93,'O'},
        {0xC5,0x9B,'s'},{0xC5,0x9A,'S'},{0xC5,0xBA,'z'},{0xC5,0xB9,'Z'},{0xC5,0xBC,'z'},{0xC5,0xBB,'Z'} };
    std::string o;
    auto sep = [&o] { if (! o.empty() && o.back() != '_') o += '_'; };
    for (size_t i = 0; i < in.size(); ++i)
    {
        const unsigned char c = (unsigned char) in[i];
        if (c < 0x80)
        {
            if (std::isalnum (c)) o += (char) c;
            else if (c == '/') o += '-';
            else sep();
            continue;
        }
        char mapped = 0;
        if (i + 1 < in.size())
            for (const auto& m : pl)
                if (m.a == c && m.b == (unsigned char) in[i + 1]) { mapped = m.c; break; }
        if (mapped) { o += mapped; ++i; continue; }
        while (i + 1 < in.size() && (((unsigned char) in[i + 1]) & 0xC0) == 0x80) ++i; // pomin reszte znaku
        sep();
    }
    while (! o.empty() && o.back() == '_') o.pop_back();
    return o.empty() ? "wzor" : o;
}
} // namespace blok
