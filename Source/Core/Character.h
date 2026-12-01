// Stol, tasma i pasmo epoki - wspolne dla Blokowisko FX, perkusji i syntezatora. Bez JUCE.
#pragma once
#include "Dsp.h"
#include <algorithm>
#include <cmath>

namespace blok
{
constexpr int kNumTapes = 4, kNumConsoles = 5;
inline const char* tapeTypeName (int t)
{
    static const char* n[kNumTapes] = { "Studio 2\"", "Szpulowiec", "Kaseta", "Kopia z kopii" };
    return n[std::clamp (t, 0, kNumTapes - 1)];
}
inline const char* consoleName (int c)
{
    static const char* n[kNumConsoles] = { "Czysto (DAW)", "Helios", "Neve 1073", "SSL 4000E", "Stol z PRL" };
    return n[std::clamp (c, 0, kNumConsoles - 1)];
}

// Charakter tasmy (przyblizenia z typowych danych: garb glowicy, pasmo, wow/flutter dla danej predkosci).
struct TapeDef { float bumpF, bumpDb, lpF, hpF, satMul, wowPct, wowHz, flutPct, flutHz; };
inline const TapeDef& tapeDef (int t)
{
    static const TapeDef d[kNumTapes] = {
        { 55,  2.0f, 18000, 20, 1.0f, 0.03f, 0.5f, 0.02f, 9.0f },  // 2" 15/30 ips: szerokie pasmo, maly garb, niskie wow
        { 80,  2.5f, 14000, 30, 1.3f, 0.08f, 0.6f, 0.05f, 7.0f },  // domowy/polprofesjonalny szpulowiec 19 cm/s
        { 100, 3.0f, 10000, 40, 1.6f, 0.15f, 0.8f, 0.10f, 6.0f },  // kaseta 4,76 cm/s (Portastudio, dyktafon)
        { 110, 3.0f,  7000, 70, 1.8f, 0.25f, 0.6f, 0.12f, 5.0f },  // kilka pokolen kopiowania: ciemno, waskie pasmo
    };
    return d[std::clamp (t, 0, kNumTapes - 1)];
}

// Barwa stolu / przedwzmacniacza (przyblizenia; w Heliosie i Neve charakter daje transformator i EQ).
struct ConsoleDef { float hpF, loF, loDb, midF, midDb, hiF, hiDb, lpF, asym, gainDb; };
inline const ConsoleDef& consoleDef (int c)
{
    static const ConsoleDef d[kNumConsoles] = {
        { 10,  100, 0,     1000, 0,    10000, 0,     22000, 0,     0 },
        { 20,  100, 1.5f,  2500, 0.5f, 10000, 1.0f,  18000, 0.12f, 9 },  // Helios: gruby dol, otwarta gora, transformator
        { 25,  110, 1.5f,  1600, 1.0f, 12000, 1.5f,  20000, 0.08f, 8 },  // Neve 1073: srodek z „miesem”, jedwabista gora
        { 30,  80,  0.5f,  3000, 0.5f, 8000,  1.0f,  22000, 0.02f, 4 },  // SSL 4000E: czysto, ciasno, jasniej
        { 50,  150, 1.0f,  1000, 1.5f, 6000, -1.5f,  12000, 0.18f, 12 }, // stol z PRL: waskie pasmo, wczesniej sie przesterowuje
    };
    return d[std::clamp (c, 0, kNumConsoles - 1)];
}

struct CharParams
{
    int console = 0; float consDrive = 0.3f;
    int tapeType = 0; float tape = 0;
    int era = 0; // 0 bez, 1 old school (pasmo 45 Hz - 11,5 kHz, lagodne nasycenie), 2 modern ciemny (48 Hz - 8,5 kHz)
};

// Na koniec toru: stol -> tasma -> pasmo epoki. Wzmocnienie 1 dla cichych sygnalow, nasycenie zalezy od poziomu.
class Character
{
public:
    void prepare (float sr) { fs = sr; wowL.init ((int) (0.01f * fs)); wowR.init ((int) (0.01f * fs)); lastC = lastT = -1; lastE = -1; reset(); }
    void reset()
    {
        wowL.clear(); wowR.clear();
        for (auto* b : { &cHp[0], &cHp[1], &cLo[0], &cLo[1], &cMid[0], &cMid[1], &cHi[0], &cHi[1], &cLp[0], &cLp[1],
                         &tBump[0], &tBump[1], &tLp[0], &tLp[1], &tHp[0], &tHp[1], &eHp[0], &eHp[1], &eLp[0], &eLp[1] }) b->reset();
    }
    void update (const CharParams& p)
    {
        cp = p;
        const ConsoleDef& cd = consoleDef (p.console);
        const float ck = p.console * 10.0f + p.consDrive;
        if (ck != lastC)
        {
            lastC = ck;
            for (int c = 0; c < 2; ++c)
            {
                cHp[c].highpass (cd.hpF, 0.7f, fs); cLo[c].lowShelf (cd.loF, cd.loDb, fs); cMid[c].peak (cd.midF, 0.8f, cd.midDb, fs);
                cHi[c].highShelf (cd.hiF, cd.hiDb, fs); cLp[c].lowpass (cd.lpF, 0.7f, fs);
            }
        }
        cG = std::pow (10.0f, cd.gainDb * p.consDrive / 20.0f); cAs = cd.asym; cOff = std::tanh (cAs);
        const TapeDef& td = tapeDef (p.tapeType);
        const float tk = p.tapeType * 10.0f + p.tape;
        const float amt = std::min (1.0f, p.tape * 2.0f);
        if (tk != lastT)
        {
            lastT = tk;
            for (int c = 0; c < 2; ++c)
            {
                tBump[c].peak (td.bumpF, 1.0f, td.bumpDb * amt, fs);
                tLp[c].lowpass (std::min (18000.0f - p.tape * 9000.0f, td.lpF + (1.0f - amt) * (19000.0f - td.lpF)), 0.7f, fs);
                tHp[c].highpass (20.0f + (td.hpF - 20.0f) * amt, 0.7f, fs);
            }
        }
        tK = 1.0f + p.tape * 2.5f * td.satMul;
        wowA = amt * td.wowPct / 100.0f / (2 * kPi * td.wowHz) * fs;
        flA  = amt * td.flutPct / 100.0f / (2 * kPi * td.flutHz) * fs;
        wowBase = wowA + flA + 0.0002f * fs; wowInc = td.wowHz / fs; flInc = td.flutHz / fs;
        if (p.era != lastE)
        {
            lastE = p.era;
            for (int c = 0; c < 2; ++c)
            {
                if (p.era == 1) { eHp[c].highpass (45, 0.85f, fs); eLp[c].lowpass (11500, 0.7f, fs); }
                else            { eHp[c].highpass (48, 0.75f, fs); eLp[c].lowpass (8500, 0.6f, fs); }
            }
        }
    }
    inline void tick (float& l, float& r)
    {
        if (cp.console > 0)
        {
            l = cHi[0].tick (cMid[0].tick (cLo[0].tick (cHp[0].tick (l))));
            r = cHi[1].tick (cMid[1].tick (cLo[1].tick (cHp[1].tick (r))));
            l = cLp[0].tick ((std::tanh (l * cG + cAs) - cOff) / cG);
            r = cLp[1].tick ((std::tanh (r * cG + cAs) - cOff) / cG);
        }
        if (cp.tape > 0.001f)
        {
            l = std::tanh (l * tK) / tK; r = std::tanh (r * tK) / tK;
            l = tLp[0].tick (tBump[0].tick (tHp[0].tick (l)));
            r = tLp[1].tick (tBump[1].tick (tHp[1].tick (r)));
            wPh += wowInc; if (wPh >= 1) wPh -= 1;
            fPh += flInc; if (fPh >= 1) fPh -= 1;
            const float off = wowA * std::sin (2 * kPi * wPh) + flA * std::sin (2 * kPi * fPh);
            wowL.push (l); wowR.push (r);
            l = wowL.read (wowBase + off); r = wowR.read (wowBase + off * 0.97f);
        }
        if (cp.era > 0)
        {
            l = eLp[0].tick (eHp[0].tick (l)); r = eLp[1].tick (eHp[1].tick (r));
            if (cp.era == 1) { l = std::tanh (l * 0.6f) / 0.6f; r = std::tanh (r * 0.6f) / 0.6f; }
        }
    }
private:
    float fs = 44100, cG = 1, cAs = 0, cOff = 0, tK = 1, wowA = 0, flA = 0, wowBase = 1, wowInc = 0, flInc = 0, wPh = 0, fPh = 0;
    float lastC = -1, lastT = -1; int lastE = -1;
    CharParams cp;
    Biquad cHp[2], cLo[2], cMid[2], cHi[2], cLp[2], tBump[2], tLp[2], tHp[2], eHp[2], eLp[2];
    DelayLine wowL, wowR;
};
} // namespace blok
