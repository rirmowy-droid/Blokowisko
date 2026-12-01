// Blokowisko FX - studio post-punkowe: kompresor, wzmacniacz z kolumna,
// modulacja (chorus / flanger / ensemble / wibrato), echo tasmowe,
// podwojenie (ADT), przestrzen, tasma. Bez zaleznosci od JUCE.
#pragma once
#include "Dsp.h"
#include <array>
#include <string>

namespace blokfx
{
using namespace blok;

struct AmpDef
{
    const char* name;
    float preHp, midF, midDb, gMinDb, gMaxDb;
    int clip;
    bool cab;
    float cabHp, pk1F, pk1Db, pk2F, pk2Db, cabLp, trim;
};

constexpr int kNumAmps = 6;
inline const AmpDef& amp (int i)
{
    static const AmpDef a[kNumAmps] = {
        { "Jazz Chorus (tranzystor)", 70, 1000,  0,  0, 24, 0, true,  70, 2500, 2.0f, 120, 1.5f, 6800, 1.0f },
        { "AC30 (dzwon)",            110, 1600,  4,  6, 34, 1, true,  90, 1900, 3.0f, 3600, 2.0f, 5600, 1.0f },
        { "Twin (czysty Fender)",     70,  500, -4,  0, 26, 2, true,  75, 2200, 2.0f, 110, 2.0f, 6200, 1.0f },
        { "Piec z PRL (brud)",       150,  900,  6, 14, 46, 3, true, 100, 1500, 3.0f, 3000, 2.0f, 5000, 1.0f },
        { "Bas lampowy",              35,  700,  2,  2, 30, 4, true,  40, 1200, 2.0f,  90, 3.0f, 4200, 1.0f },
        { "Konsoleta (DI)",           25, 1000,  0,  0, 18, 5, false, 20, 1000, 0.0f, 100, 0.0f, 18000, 1.0f },
    };
    return a[std::clamp (i, 0, kNumAmps - 1)];
}

constexpr int kNumMods = 6;   // Wyl, Chorus, Flanger, Ensemble, Wibrato, Flanger od uderzen
constexpr int kNumRooms = 5;  // Wyl, Pokoj, Plyta, Katedra, Sprezyna
constexpr int kNumSync = 7;   // ms, 1/16, 1/8, 1/8 kropka, 1/4, 1/4 kropka, 1/2
inline float syncBeats (int s)
{
    static const float b[kNumSync] = { 0, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
    return b[std::clamp (s, 0, kNumSync - 1)];
}

struct FxParams
{
    float comp = 0;
    int ampType = 0;
    float drive = 0.15f, bass = 0, mid = 0, treble = 0.2f;
    bool cab = true;
    int modType = 1;
    float modRate = 0.6f, modDepth = 0.5f, modMix = 0.5f;
    int echoSync = 2;
    float echoMs = 350, echoFb = 0.25f, echoWow = 0.2f, echoTone = 0.5f, echoMix = 0.15f;
    int roomType = 1;
    float roomSize = 0.4f, roomMix = 0.2f;
    float doubler = 0.2f, tape = 0.15f, outDb = 0;
    int era = 0; // 0 = old school (1978-85), 1 = modern ciemny (DIY/darkwave), 2 = modern zespolowy
    float lowCut = 20; // filtr dolnozaporowy na wejsciu [Hz]
    float micDist = 0; // domieszka mikrofonu ok. 1 m od glosnika (SM57 + U47 jak u Hedgesa)
    int tapeType = 0;  // 0 studio 2" (UK pro), 1 szpulowiec (AnTrop / Tonpress), 2 kaseta (Portastudio), 3 kopia z kopii (magnitizdat)
    float hiss = 0;    // szum tasmy, domyslnie wylaczony
    int console = 0;   // 0 czysto (DAW), 1 Helios, 2 Neve 1073, 3 SSL 4000E, 4 stol z PRL
    float consDrive = 0.3f;
};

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

// ---------------------------------------------------------------- wzmacniacz (jeden kanal)
class AmpChannel
{
public:
    void prepare (float sr) { fs = sr; last = -1; reset(); }
    void reset() { for (auto* b : { &pre1, &pre2, &lo, &md, &hi, &c1, &c2, &c3, &c4, &c5 }) b->reset(); }

    void update (const FxParams& p)
    {
        const AmpDef& a = amp (p.ampType);
        const float key = (float) p.ampType * 1000 + p.drive * 100 + p.bass * 10 + p.mid * 3 + p.treble * 7 + (p.cab ? 0.5f : 0);
        if (key == last) return;
        last = key;
        pre1.highpass (a.preHp, 0.7f, fs);
        pre2.peak (a.midF, 0.8f, a.midDb, fs);
        lo.lowShelf (120, p.bass * 10, fs);
        md.peak (800, 0.9f, p.mid * 9, fs);
        hi.highShelf (3000, p.treble * 10, fs);
        useCab = a.cab && p.cab;
        c1.highpass (a.cabHp, 0.8f, fs);
        c2.peak (a.pk1F, 1.2f, a.pk1Db, fs);
        c3.peak (a.pk2F, 1.0f, a.pk2Db, fs);
        c4.lowpass (a.cabLp, 0.75f, fs);
        c5.lowpass (a.cabLp * 1.3f, 0.6f, fs);
        clip = a.clip;
        g = std::pow (10.0f, (a.gMinDb + p.drive * (a.gMaxDb - a.gMinDb)) / 20.0f);
        // wyrownanie glosnosci: typowy sygnal gitary ok. 0.15
        const float ref = 0.15f;
        makeup = ref / std::max (1.0e-4f, std::fabs (shape (ref * g))) * a.trim;
    }

    inline float tick (float x)
    {
        x = pre2.tick (pre1.tick (x));
        x = shape (x * g) * makeup;
        x = hi.tick (md.tick (lo.tick (x)));
        if (useCab) x = c5.tick (c4.tick (c3.tick (c2.tick (c1.tick (x)))));
        return x;
    }

private:
    inline float shape (float x) const
    {
        switch (clip)
        {
            case 0: return x / std::pow (1.0f + std::pow (std::fabs (x), 5.0f), 0.2f);       // tranzystor: twarde, czyste do konca
            case 1: return std::tanh (x + 0.15f) - 0.148885f;                                // AC30: asymetria, parzyste harmoniczne
            case 2: return std::tanh (x);
            case 3: { const float y = std::tanh (x * 1.5f); return clampf (y * 1.4f, -1, 1); } // brud
            case 4: return x > 0 ? std::tanh (x) : std::tanh (x * 0.7f) / 0.7f * 0.85f;     // bas lampowy
            default: return std::tanh (x * 0.5f) * 2.0f;                                     // konsoleta
        }
    }
    float fs = 44100, g = 1, makeup = 1, last = -1;
    int clip = 0;
    bool useCab = true;
    Biquad pre1, pre2, lo, md, hi, c1, c2, c3, c4, c5;
};

// ---------------------------------------------------------------- przestrzen (FDN 4x4 o zmiennym rozmiarze)
class Room
{
public:
    void prepare (float sr)
    {
        fs = sr;
        for (int i = 0; i < 4; ++i) { d[i].init ((int) (0.0437f * 3.4f * sr) + 16); lp[i].setLP (6000, sr); }
        preL.init ((int) (0.06f * sr)); preR.init ((int) (0.06f * sr));
        hpL.setLP (150, sr); hpR.setLP (150, sr);
    }
    void clear() { for (auto& x : d) x.clear(); preL.clear(); preR.clear(); }
    void update (int type, float size)
    {
        static const float mul[kNumRooms] = { 1, 0.35f, 0.9f, 2.2f, 0.45f }, rt[kNumRooms] = { 1, 0.45f, 1.8f, 4.5f, 1.4f },
                           damp[kNumRooms] = { 6000, 6000, 7500, 3500, 4500 }, pre[kNumRooms] = { 0, 4, 10, 25, 0 };
        const int t = std::clamp (type, 0, kNumRooms - 1);
        const float m = mul[t] * (0.6f + 0.8f * size), r = rt[t] * (0.5f + size);
        static const float base[4] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f };
        for (int i = 0; i < 4; ++i)
        {
            len[i] = base[i] * m * fs;
            g[i] = std::pow (10.0f, -3.0f * (len[i] / fs) / r);
            lp[i].setLP (damp[t], fs);
        }
        preMs = pre[t];
        spring = (t == 4);
    }
    inline void tick (float inL, float inR, float& oL, float& oR)
    {
        if (spring) // sprezyna: lancuch filtrow wszechprzepustowych daje charakterystyczne „cwierkniecie”
        {
            for (int k = 0; k < 10; ++k)
            {
                const float yl = -0.65f * inL + apL[k]; apL[k] = inL + 0.65f * yl; inL = yl;
                const float yr = -0.65f * inR + apR[k]; apR[k] = inR + 0.65f * yr; inR = yr;
            }
        }
        preL.push (hpL.hp (inL)); preR.push (hpR.hp (inR));
        const float xl = preL.read (std::max (1.0f, preMs * 0.001f * fs)), xr = preR.read (std::max (1.0f, preMs * 0.001f * fs));
        float y[4];
        for (int i = 0; i < 4; ++i) y[i] = lp[i].lp (d[i].read (len[i]));
        const float s = 0.5f * (y[0] + y[1] + y[2] + y[3]);
        d[0].push ((y[0] - s) * g[0] + xl * 0.5f);
        d[1].push ((y[1] - s) * g[1] + xr * 0.5f);
        d[2].push ((y[2] - s) * g[2] + xl * 0.5f);
        d[3].push ((y[3] - s) * g[3] + xr * 0.5f);
        oL = y[0] + y[2] * 0.6f; oR = y[1] + y[3] * 0.6f;
    }
private:
    float fs = 44100, len[4] { 100, 100, 100, 100 }, g[4] {}, preMs = 10, apL[10] {}, apR[10] {};
    bool spring = false;
    DelayLine d[4], preL, preR;
    OnePole lp[4], hpL, hpR;
};

// ---------------------------------------------------------------- caly lancuch
class Chain
{
public:
    FxParams p;

    void prepare (float sampleRate)
    {
        fs = sampleRate;
        ampL.prepare (fs); ampR.prepare (fs);
        modL.init ((int) (0.04f * fs)); modR.init ((int) (0.04f * fs));
        echo.init ((int) (2.3f * fs));
        dblA.init ((int) (0.05f * fs)); dblB.init ((int) (0.05f * fs));
        micL.init ((int) (0.03f * fs)); micR.init ((int) (0.03f * fs));
        micHpL.setLP (160, fs); micHpR.setLP (160, fs); micLpL.setLP (9000, fs); micLpR.setLP (9000, fs);
        room.prepare (fs);
        echoHp.setLP (120, fs);
        tapeL.setLP (16000, fs); tapeR.setLP (16000, fs);
        dcL.setLP (10, fs); dcR.setLP (10, fs);
        wowL.init ((int) (0.01f * fs)); wowR.init ((int) (0.01f * fs));
        lastTape = -1; lastCons = -1; lastMod = -1;
        lastEra = -1; lastLowCut = -1;
        protK = 1.0f - std::exp (-1.0f / (0.3f * fs)); protRise = 1.0f / (0.5f * fs); protGain = 1; ms2 = 0;
        reset();
    }

    void reset()
    {
        wowL.clear(); wowR.clear(); bbdL.reset(); bbdR.reset();
        for (auto* b : { &tBumpL, &tBumpR, &tLpL, &tLpR, &tHpL, &tHpR, &cHpL, &cHpR, &cLoL, &cLoR, &cMidL, &cMidR, &cHiL, &cHiR, &cLpL, &cLpR }) b->reset();
        modL.clear(); modR.clear(); echo.clear(); dblA.clear(); dblB.clear(); room.clear(); micL.clear(); micR.clear(); envF = 0;
        ampL.reset(); ampR.reset();
        env = 0; echoCur = -1; fbL = fbR = 0; glue = 0;
        for (auto* b : { &eHpL, &eHpR, &eLpL, &eLpR, &eLp2L, &eLp2R, &ePkL, &ePkR, &eShL, &eShR }) b->reset();
    }

    void updateEra()
    {
        if (p.era == lastEra) return;
        lastEra = p.era;
        // Krzywe skalibrowane na nagraniach referencyjnych (docs/RESEARCH.md):
        // old school (Joy Division, Kino, Madame) vs modern (Molchat Doma, Lebanon Hanover).
        // Old: wiecej dolu i prezencji 2-3 kHz, jasniejsza gora, szerokie stereo, pelna dynamika.
        // Modern: mniej subbasu, ciemna gora, waskie stereo, glosniej i mocniej scisniete.
        if (p.era == 0)
        {
            // pasmo jak na nagraniach: ponizej 40 Hz prawie nic (31,5 Hz ok. -15 dB), powyzej 10 kHz szybki spadek (12,5 kHz ok. -9 dB)
            for (auto* b : { &eHpL, &eHpR })   b->highpass (45, 0.85f, fs);
            for (auto* b : { &ePkL, &ePkR })   b->lowShelf (150, 3.0f, fs);
            for (auto* b : { &eLp2L, &eLp2R }) b->peak (2300, 1.0f, 2.5f, fs);
            for (auto* b : { &eShL, &eShR })   b->highShelf (6000, 1.0f, fs);
            for (auto* b : { &eLpL, &eLpR })   b->lowpass (11500, 0.7f, fs);
            width = 1.25f;
        }
        else if (p.era == 2)
        {
            // modern zespolowy (Fontaines D.C., IDLES, Interpol): przyblizenie wg wskazowek mikserskich, NIE zmierzone
            for (auto* b : { &eHpL, &eHpR })   b->highpass (32, 0.7f, fs);
            for (auto* b : { &ePkL, &ePkR })   b->lowShelf (90, 1.0f, fs);
            for (auto* b : { &eLp2L, &eLp2R }) b->peak (3000, 1.0f, 1.0f, fs);
            for (auto* b : { &eShL, &eShR })   b->highShelf (12000, 1.5f, fs);
            for (auto* b : { &eLpL, &eLpR })   b->lowpass (20000, 0.5f, fs);
            width = 1.05f;
        }
        else
        {
            for (auto* b : { &eHpL, &eHpR })   b->highpass (48, 0.75f, fs);
            for (auto* b : { &ePkL, &ePkR })   b->lowShelf (150, -3.0f, fs);
            for (auto* b : { &eLp2L, &eLp2R }) b->peak (2300, 1.0f, -2.5f, fs);
            for (auto* b : { &eShL, &eShR })   b->highShelf (6000, -6.0f, fs);
            for (auto* b : { &eLpL, &eLpR })   b->lowpass (8500, 0.6f, fs);
            width = 0.6f;
        }
        sideLp.setLP (150, fs);
    }

    void process (float* L, float* R, int n, double hostBpm)
    {
        ampL.update (p); ampR.update (p);
        room.update (p.roomType, p.roomSize);
        echoLp.setLP (1500.0f + p.echoTone * 7000.0f, fs);
        const TapeDef& td = tapeDef (p.tapeType);
        const float tapeLpF = std::min (18000.0f - p.tape * 9000.0f, td.lpF + (1.0f - p.tape) * 6000.0f);
        tapeL.setLP (tapeLpF, fs); tapeR.setLP (tapeLpF, fs);
        const float tapeK = 1.0f + p.tape * 2.5f * td.satMul, tapeN = 1.0f / tapeK; // wzmocnienie 1 dla cichych sygnalow: nasycenie zalezy od poziomu wejscia, jak na prawdziwej tasmie
        const float tapeKey = p.tapeType * 10.0f + p.tape;
        if (tapeKey != lastTape)
        {
            lastTape = tapeKey;
            const float amt = std::min (1.0f, p.tape * 2.0f);
            for (auto* b : { &tBumpL, &tBumpR }) b->peak (td.bumpF, 1.0f, td.bumpDb * amt, fs);
            for (auto* b : { &tLpL, &tLpR })     b->lowpass (td.lpF + (1.0f - amt) * (19000.0f - td.lpF), 0.7f, fs);
            for (auto* b : { &tHpL, &tHpR })     b->highpass (20.0f + (td.hpF - 20.0f) * amt, 0.7f, fs);
        }
        // wow i flutter: odchylenie czasu = procent / (2*pi*f)
        const float wowAmt = std::min (1.0f, p.tape * 2.0f);
        const float wowMs = wowAmt * 1000.0f * (td.wowPct / 100.0f / (2 * kPi * td.wowHz) + td.flutPct / 100.0f / (2 * kPi * td.flutHz));
        const float wowBase = (wowMs + 0.2f) * 0.001f * fs;
        const float wowA = wowAmt * 1000.0f * td.wowPct / 100.0f / (2 * kPi * td.wowHz) * 0.001f * fs;
        const float flA  = wowAmt * 1000.0f * td.flutPct / 100.0f / (2 * kPi * td.flutHz) * 0.001f * fs;
        const float wowInc = td.wowHz / fs, flInc = td.flutHz / fs;
        const float hissG = p.hiss * 0.004f * (0.5f + 0.5f * (float) p.tapeType);
        // stol
        const ConsoleDef& cd = consoleDef (p.console);
        const float consKey = p.console * 10.0f + p.consDrive;
        if (consKey != lastCons)
        {
            lastCons = consKey;
            for (auto* b : { &cHpL, &cHpR })   b->highpass (cd.hpF, 0.7f, fs);
            for (auto* b : { &cLoL, &cLoR })   b->lowShelf (cd.loF, cd.loDb, fs);
            for (auto* b : { &cMidL, &cMidR }) b->peak (cd.midF, 0.8f, cd.midDb, fs);
            for (auto* b : { &cHiL, &cHiR })   b->highShelf (cd.hiF, cd.hiDb, fs);
            for (auto* b : { &cLpL, &cLpR })   b->lowpass (cd.lpF, 0.7f, fs);
        }
        const bool consOn = p.console > 0;
        const float cG = std::pow (10.0f, cd.gainDb * p.consDrive / 20.0f), cAs = cd.asym;
        const float cOff = std::tanh (cAs);
        const float outG = std::pow (10.0f, p.outDb / 20.0f);

        // kompresor
        const float thr = std::pow (10.0f, (-12.0f - p.comp * 26.0f) / 20.0f);
        const float compMake = std::pow (10.0f, (p.comp * 10.0f) / 20.0f);
        const float att = std::exp (-1.0f / (0.004f * fs)), rel = std::exp (-1.0f / (0.15f * fs));

        // echo
        const float beats = syncBeats (p.echoSync);
        float echoTarget = beats > 0 && hostBpm > 1 ? (float) (beats * 60.0 / hostBpm) * fs : p.echoMs * 0.001f * fs;
        echoTarget = clampf (echoTarget, 0.02f * fs, 2.2f * fs);
        if (echoCur < 0) echoCur = echoTarget;
        const float fb = clampf (p.echoFb, 0, 1.05f);

        const float lfoInc = clampf (p.modRate, 0.02f, 10.0f) / fs;
        if (p.modType != lastMod) { lastMod = p.modType; const float f = p.modType == 6 ? 7000.0f : 9500.0f; bbdL.lowpass (f, 0.7f, fs); bbdR.lowpass (f, 0.7f, fs); }
        updateEra();
        if (p.lowCut != lastLowCut) { inHpL.highpass (p.lowCut, 0.7f, fs); inHpR.highpass (p.lowCut, 0.7f, fs); lastLowCut = p.lowCut; }
        const float eraN = 1.0f / 0.6f;
        const float glueAtt = std::exp (-1.0f / (0.01f * fs)), glueRel = std::exp (-1.0f / (0.2f * fs)), glue2Att = std::exp (-1.0f / (0.05f * fs)); const float glueFast = std::exp (-1.0f / (0.001f * fs));
        for (int i = 0; i < n; ++i)
        {
            float l = inHpL.tick (L[i]), r = inHpR.tick (R[i]);

            // 1) kompresor (polaczony stereo)
            if (p.comp > 0.001f)
            {
                const float a = std::max (std::fabs (l), std::fabs (r));
                env = a > env ? att * env + (1 - att) * a : rel * env + (1 - rel) * a;
                const float gr = env > thr ? std::pow (env / thr, -0.75f) : 1.0f; // 4:1
                l *= gr * compMake; r *= gr * compMake;
            }

            // 2) wzmacniacz + kolumna
            l = ampL.tick (l); r = ampR.tick (r);

            // 2b) mikrofon daleki: ok. 1 m od glosnika = 2,9 ms pozniej, bez efektu zblizeniowego, z pierwszymi odbiciami
            if (p.micDist > 0.001f)
            {
                micL.push (l); micR.push (r);
                const float ms = 0.001f * fs;
                float dl = micL.read (2.9f * ms) + 0.35f * micL.read (7.3f * ms) + 0.25f * micL.read (11.9f * ms) + 0.18f * micL.read (17.1f * ms);
                float dr = micR.read (3.1f * ms) + 0.35f * micR.read (8.1f * ms) + 0.25f * micR.read (13.3f * ms) + 0.18f * micR.read (16.2f * ms);
                dl = micLpL.lp (micHpL.hp (dl)) * 0.6f; dr = micLpR.lp (micHpR.hp (dr)) * 0.6f;
                l = l * (1 - 0.4f * p.micDist) + dl * p.micDist;
                r = r * (1 - 0.4f * p.micDist) + dr * p.micDist;
            }

            // 3) modulacja
            if (p.modType > 0 && p.modMix > 0.001f)
            {
                lfo += lfoInc; if (lfo >= 1) lfo -= 1;
                const float s = std::sin (2 * kPi * lfo), c = std::cos (2 * kPi * lfo);
                const float ms = 0.001f * fs;
                float wl = 0, wr = 0;
                switch (p.modType)
                {
                    case 1: // chorus w stylu JC-120 / Boss CE: BBD przyciemnia powtorzenia (pasmo ok. 9 kHz)
                        modL.push (l); modR.push (r);
                        wl = bbdL.tick (modL.read ((7.0f + p.modDepth * 3.5f * s) * ms));
                        wr = bbdR.tick (modR.read ((7.0f - p.modDepth * 3.5f * s) * ms));
                        l = (l + wl * p.modMix) / (1 + 0.5f * p.modMix);
                        r = (r + wr * p.modMix) / (1 + 0.5f * p.modMix);
                        break;
                    case 2: // flanger
                        modL.push (l + fbL * 0.65f); modR.push (r + fbR * 0.65f);
                        wl = modL.read ((0.4f + p.modDepth * 5.0f * (0.5f + 0.5f * s)) * ms);
                        wr = modR.read ((0.4f + p.modDepth * 5.0f * (0.5f + 0.5f * c)) * ms);
                        fbL = wl; fbR = wr;
                        l = (l + wl * p.modMix) / (1 + 0.6f * p.modMix);
                        r = (r + wr * p.modMix) / (1 + 0.6f * p.modMix);
                        break;
                    case 3: // ensemble (smyczki Solina): 3 glosy + szybkie wibrato
                    {
                        modL.push (l); modR.push (r);
                        vib += 6.0f / fs; if (vib >= 1) vib -= 1;
                        const float v = 0.25f * std::sin (2 * kPi * vib);
                        for (int k = 0; k < 3; ++k)
                        {
                            const float ph = 2 * kPi * (lfo + (float) k / 3.0f);
                            wl += modL.read ((9.0f + p.modDepth * 3.0f * std::sin (ph) + v) * ms);
                            wr += modR.read ((9.0f + p.modDepth * 3.0f * std::cos (ph) + v) * ms);
                        }
                        wl *= 0.4f; wr *= 0.4f;
                        l = l * (1 - 0.7f * p.modMix) + wl * p.modMix;
                        r = r * (1 - 0.7f * p.modMix) + wr * p.modMix;
                        break;
                    }
                    case 5: // flanger od uderzen: przemiatanie sterowane obwiednia, kilka flangerow naraz (Hedges, „A Forest”)
                    {
                        const float a = std::max (std::fabs (l), std::fabs (r));
                        const float relT = clampf (0.6f / std::max (p.modRate, 0.05f), 0.05f, 3.0f);
                        const float relK = std::exp (-1.0f / (relT * fs)), attK = std::exp (-1.0f / (0.001f * fs));
                        envF = a > envF ? attK * envF + (1 - attK) * a : relK * envF + (1 - relK) * a;
                        const float e = clampf ((20.0f * std::log10 (envF + 1e-6f) + 40.0f) / 34.0f, 0.0f, 1.0f);
                        modL.push (l + fbL * 0.55f); modR.push (r + fbR * 0.55f);
                        static const float base[3] = { 0.5f, 1.1f, 2.3f }, range[3] = { 4.0f, 6.0f, 8.0f };
                        for (int k = 0; k < 3; ++k)
                        {
                            wl += modL.read ((base[k] + p.modDepth * range[k] * (1.0f - e)) * ms);
                            wr += modR.read ((base[k] * 1.13f + p.modDepth * range[k] * (1.0f - e)) * ms);
                        }
                        wl *= 0.4f; wr *= 0.4f; fbL = wl; fbR = wr;
                        l = (l + wl * p.modMix) / (1 + 0.6f * p.modMix);
                        r = (r + wr * p.modMix) / (1 + 0.6f * p.modMix);
                        break;
                    }
                    case 6: // chorus Juno (MN3009: 0,64-12,8 ms), LFO trojkatne, kanaly w przeciwfazie, ciemne i lekko brudne powtorzenia
                    {
                        const float tri = 4.0f * std::fabs (lfo - 0.5f) - 1.0f;
                        const float centre = 3.5f, dev = 0.4f + p.modDepth * 1.6f;
                        modL.push (l); modR.push (r);
                        wl = bbdL.tick (std::tanh (1.3f * modL.read ((centre + dev * tri) * ms)) / 1.3f);
                        wr = bbdR.tick (std::tanh (1.3f * modR.read ((centre - dev * tri) * ms)) / 1.3f);
                        l = l * (1 - 0.3f * p.modMix) + wl * p.modMix * 0.8f;
                        r = r * (1 - 0.3f * p.modMix) + wr * p.modMix * 0.8f;
                        break;
                    }
                    default: // wibrato (calkiem mokre)
                        modL.push (l); modR.push (r);
                        wl = modL.read ((5.0f + p.modDepth * 3.0f * s) * ms);
                        wr = modR.read ((5.0f + p.modDepth * 3.0f * s) * ms);
                        l = l * (1 - p.modMix) + wl * p.modMix;
                        r = r * (1 - p.modMix) + wr * p.modMix;
                        break;
                }
            }

            // 4) echo tasmowe (Space Echo): glide czasu, wow, ciemniejace powtorzenia
            if (p.echoMix > 0.001f || fb > 0.001f)
            {
                echoCur += (echoTarget - echoCur) * 0.00025f;
                wowPh += 0.55f / fs; if (wowPh >= 1) wowPh -= 1;
                flPh += 6.5f / fs; if (flPh >= 1) flPh -= 1;
                const float wob = p.echoWow * (0.0025f * fs * std::sin (2 * kPi * wowPh) + 0.00025f * fs * std::sin (2 * kPi * flPh));
                const float y = echo.read (echoCur + wob);
                const float y2 = echo.read (echoCur * 1.013f + wob);
                const float fbSig = echoHp.hp (echoLp.lp (y)) * fb;
                echo.push (0.5f * (l + r) + std::tanh (fbSig * 1.2f) / 1.2f);
                l += y * p.echoMix * 1.2f; r += y2 * p.echoMix * 1.2f;
            }

            // 5) podwojenie (ADT / Hannett)
            if (p.doubler > 0.001f)
            {
                const float m = 0.5f * (l + r);
                dblA.push (m); dblB.push (m);
                adt += 0.27f / fs; if (adt >= 1) adt -= 1;
                const float ms = 0.001f * fs;
                const float a = dblA.read ((12.0f + 0.7f * std::sin (2 * kPi * adt)) * ms);
                const float b = dblB.read ((19.0f + 0.9f * std::cos (2 * kPi * adt * 1.3f)) * ms);
                l = (l + a * p.doubler * 0.8f) / (1 + 0.35f * p.doubler);
                r = (r + b * p.doubler * 0.8f) / (1 + 0.35f * p.doubler);
            }

            // 6) przestrzen
            if (p.roomType > 0 && p.roomMix > 0.001f)
            {
                float rl, rr;
                room.tick (l, r, rl, rr);
                l += rl * p.roomMix * 0.6f; r += rr * p.roomMix * 0.6f;
            }

            // 6b) stol / przedwzmacniacz: EQ + transformator (asymetria = parzyste harmoniczne)
            if (consOn)
            {
                l = cHiL.tick (cMidL.tick (cLoL.tick (cHpL.tick (l))));
                r = cHiR.tick (cMidR.tick (cLoR.tick (cHpR.tick (r))));
                l = cLpL.tick ((std::tanh (l * cG + cAs) - cOff) / cG);
                r = cLpR.tick ((std::tanh (r * cG + cAs) - cOff) / cG);
            }

            // 7) tasma: nasycenie, garb glowicy, utrata gory, wow/flutter, opcjonalny szum
            if (p.tape > 0.001f)
            {
                l = tapeL.lp (std::tanh (l * tapeK) * tapeN);
                r = tapeR.lp (std::tanh (r * tapeK) * tapeN);
                l = tLpL.tick (tBumpL.tick (tHpL.tick (l)));
                r = tLpR.tick (tBumpR.tick (tHpR.tick (r)));
                wPh += wowInc; if (wPh >= 1) wPh -= 1;
                fPh += flInc; if (fPh >= 1) fPh -= 1;
                const float off = wowA * std::sin (2 * kPi * wPh) + flA * std::sin (2 * kPi * fPh);
                wowL.push (l); wowR.push (r);
                l = wowL.read (wowBase + off); r = wowR.read (wowBase + off * 0.97f);
                if (hissG > 0) { l += hissG * rng.next(); r += hissG * rng.next(); }
            }

            // 8) epoka: old school albo modern
            l = eShL.tick (ePkL.tick (eLp2L.tick (eLpL.tick (eHpL.tick (l)))));
            r = eShR.tick (ePkR.tick (eLp2R.tick (eLpR.tick (eHpR.tick (r)))));
            {
                // szerokosc tylko powyzej ~150 Hz, dol zostaje blisko mono (jak w obu grupach nagran)
                const float m = 0.5f * (l + r), sd = 0.5f * (l - r);
                const float sLow = sideLp.lp (sd);
                const float sOut = (sd - sLow) * width + sLow * 0.5f;
                l = m + sOut; r = m - sOut;
            }
            if (p.era == 0) { l = std::tanh (l * 0.6f) * eraN; r = std::tanh (r * 0.6f) * eraN; } // lagodnie: na sumie old school krest zostaje 15-19 dB (pomiar)
            else if (p.era == 1)
            {
                // modern ciemny: glosniej i ciasniej (crest ok. 12 dB zamiast 16-19 dB)
                // detektor szczytowy z szybkim atakiem (1 ms): sciska szczyty, wiec krest spada jak na nagraniach (ok. 12 dB)
                const float a = std::max (std::fabs (l), std::fabs (r));
                glue = a > glue ? glueFast * glue + (1 - glueFast) * a : glueRel * glue + (1 - glueRel) * a;
                const float gr = (glue > 0.05f ? std::pow (glue / 0.05f, -0.667f) : 1.0f) * 1.6f; // 3:1, +4 dB
                l *= gr; r *= gr;
                // miekki ogranicznik na szczyty, ktore przeszly przez atak (jak limiter na sumie w nagraniach DIY)
                l = std::tanh (l * 2.0f) * 0.5f; r = std::tanh (r * 2.0f) * 0.5f;
            }
            else
            {
                // modern zespolowy: delikatne klejenie 2:1, atak 50 ms, powrot 200 ms, ok. 2 dB
                const float a = 0.5f * std::fabs (l + r);
                glue = a > glue ? glue2Att * glue + (1 - glue2Att) * a : glueRel * glue + (1 - glueRel) * a;
                const float gr = (glue > 0.08f ? std::pow (glue / 0.08f, -0.5f) : 1.0f) * 1.26f;
                l *= gr; r *= gr;
            }

            // 9) wyjscie + ochrona uszu
            l = dcL.hp (l) * outG; r = dcR.hp (r) * outG;
            if (! std::isfinite (l) || ! std::isfinite (r)) { reset(); l = r = 0; }
            // ochrona uszu: wyjscie przez ~0,3 s przy pelnej skali = sprzezenie -> wycisz i zresetuj
            ms2 += (0.5f * (l * l + r * r) - ms2) * protK;
            if (ms2 > 0.64f) { reset(); ms2 = 0; protGain = 0; }
            protGain = std::min (1.0f, protGain + protRise);
            l *= protGain; r *= protGain;
            L[i] = 0.97f * std::tanh (l / 0.97f);
            R[i] = 0.97f * std::tanh (r / 0.97f);
        }
    }

private:
    float fs = 44100;
    AmpChannel ampL, ampR;
    DelayLine modL, modR, echo, dblA, dblB;
    Room room;
    OnePole echoLp, echoHp, tapeL, tapeR, dcL, dcR;
    float env = 0, lfo = 0, vib = 0, fbL = 0, fbR = 0, echoCur = -1, wowPh = 0, flPh = 0, adt = 0;
    Biquad eHpL, eHpR, eLpL, eLpR, eLp2L, eLp2R, ePkL, ePkR, eShL, eShR;
    DelayLine micL, micR;
    OnePole micHpL, micHpR, micLpL, micLpR;
    float envF = 0;
    int lastEra = -1;
    float width = 1, glue = 0, lastLowCut = -1, ms2 = 0, protK = 0.0001f, protRise = 0.0001f, protGain = 1;
    Biquad inHpL, inHpR;
    OnePole sideLp;
    Biquad tBumpL, tBumpR, tLpL, tLpR, tHpL, tHpR, cHpL, cHpR, cLoL, cLoR, cMidL, cMidR, cHiL, cHiR, cLpL, cLpR;
    DelayLine wowL, wowR;
    Biquad bbdL, bbdR;
    int lastMod = -1;
    float lastTape = -1, lastCons = -1, wPh = 0, fPh = 0;
    Rng rng;
};

// ---------------------------------------------------------------- presety
// Region (British / American / Europa Wschodnia) x epoka (old school / modern) x zrodlo.
constexpr int kNumRegions = 3;
inline const char* regionName (int r)
{
    static const char* n[kNumRegions] = { "British", "American", "Europa Wschodnia" };
    return n[std::clamp (r, 0, kNumRegions - 1)];
}
inline const char* eraName (int e) { return e == 0 ? "Old school (1978–85)" : (e == 1 ? "Modern ciemny – DIY / darkwave" : "Modern zespołowy – jaśniejszy"); }

struct Preset { const char* name; int region; int era; const char* source; const char* hint; FxParams p; };

inline FxParams mk (int amp, float drive, float bass, float mid, float treble, float comp,
                    int mod, float rate, float depth, float mmix,
                    int sync, float ems, float efb, float ewow, float etone, float emix,
                    int room, float rsize, float rmix, float dbl, float tape, float out = 0)
{
    FxParams p;
    p.ampType = amp; p.drive = drive; p.bass = bass; p.mid = mid; p.treble = treble; p.comp = comp; p.cab = true;
    p.modType = mod; p.modRate = rate; p.modDepth = depth; p.modMix = mmix;
    p.echoSync = sync; p.echoMs = ems; p.echoFb = efb; p.echoWow = ewow; p.echoTone = etone; p.echoMix = emix;
    p.roomType = room; p.roomSize = rsize; p.roomMix = rmix; p.doubler = dbl; p.tape = tape; p.outDb = out;
    return p;
}

enum { UK = 0, US = 1, EE = 2, OLD = 0, NEW = 1 };
// wzmacniacze: 0 Jazz Chorus, 1 AC30, 2 Twin, 3 piec z PRL, 4 bas lampowy, 5 konsoleta
// modulacja: 0 wyl, 1 chorus, 2 flanger, 3 ensemble, 4 wibrato | echo: 0 ms, 2 = 1/8, 3 = 1/8., 4 = 1/4 | przestrzen: 1 pokoj, 2 plyta, 3 katedra
inline std::vector<Preset> makePresets()
{
    std::vector<Preset> v = {
    // ============================================================ BRITISH / OLD SCHOOL
    { "Atmosfera Hannetta", UK, OLD, "Gitara", "Vox UL730 Sumnera z mocą ze stopnia końcowego; Hannett dokładał cyfrowe opóźnienia AMS, Time Modulator i płytę EMT.",
      mk (1, .4f, 0, -.1f, .1f, 0,    1, .2f, .3f, .3f,   0, 380, .3f, .1f, .4f, .15f,   2, .6f, .35f, .6f, .2f) },
    { "Las o północy", UK, OLD, "Gitara", "Jazz Chorus z SM57 przy głośniku i Neumannem U47 ok. metra dalej, flangery sterowane siłą uderzenia (Mike Hedges, The Cure, „A Forest”).",
      mk (0, .1f, 0, 0, .2f, 0,       5, .4f, .7f, .55f, 4, 400, .3f, .1f, .5f, .2f,    1, .5f, .3f, .1f, .1f) },
    { "Funk z fabryki", UK, OLD, "Gitara", "Tranzystorowy Carlsbro, sucho, dużo góry, bez kompresji i prawie bez efektów (Andy Gill, Gang of Four).",
      mk (0, .35f, -.5f, .1f, .7f, 0,  0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .15f, .06f, 0, .05f) },
    { "Metalowe pudło", UK, OLD, "Gitara", "Aluminiowa gitara w mały tranzystorowy „sześcian”, góra na 10, dół na zero, z efektów tylko Electric Mistress (Keith Levene, PiL).",
      mk (0, .45f, -1.0f, -.1f, 1.0f, 0, 2, .25f, .4f, .3f, 2, 300, 0, 0, .5f, 0,         2, .4f, .15f, 0, .05f) },
    { "Echo z Northampton", UK, OLD, "Gitara", "Telecaster w tranzystorową głowę HH i taśmowe echo WEM Copicat (Daniel Ash, Bauhaus).",
      mk (0, .45f, 0, .1f, .3f, 0,    0, .5f, .5f, 0,     0, 330, .45f, .4f, .45f, .3f,  2, .6f, .25f, 0, .2f) },
    { "Bas melodyczny", UK, OLD, "Bas", "Wysoko grany bas przez 100-watowego Marshalla „ze słodkim przesterem”, bez własnych efektów (Peter Hook, „Unknown Pleasures”).",
      mk (4, .55f, -.3f, .3f, .4f, .2f, 0, .5f, .5f, 0,    2, 300, 0, 0, .5f, 0,          2, .3f, .1f, .2f, .15f) },
    { "Bas z „Closer”", UK, OLD, "Bas", "Chorus Electro-Harmonix Clone Theory i delay Yamahy na 80 ms – tak Hook pogrubił bas na „Closer”.",
      mk (4, .35f, 0, .2f, .3f, .2f,  1, .6f, .6f, .6f,   0, 80, 0, 0, .6f, .3f,         2, .3f, .1f, 0, .1f) },
    { "Smyczki Solina", UK, OLD, "Syntezator", "Ensemble jak w ARP Solina / Omni – płaszcz smyczków na „Closer”.",
      mk (5, .05f, 0, 0, 0, 0,        3, .7f, .7f, .9f,   2, 300, 0, 0, .5f, 0,          2, .7f, .35f, .2f, .1f) },
    { "Hannett na bębnach", UK, OLD, "Bębny", "Werbel wysłany w AMS z bardzo krótkim opóźnieniem i rozpanoramowany, do tego płyta EMT (Martin Hannett).",
      mk (5, .1f, 0, 0, 0, .3f,       0, .5f, .5f, 0,     0, 25, .15f, 0, .6f, .2f,     2, .4f, .25f, .5f, .15f) },
    { "Baryton w katedrze", UK, OLD, "Wokal", "Niski głos w długim pogłosie z lekkim podwojeniem (Ian Curtis).",
      mk (5, .1f, 0, 0, .1f, .4f,     0, .5f, .5f, 0,     4, 400, .3f, .1f, .5f, .15f,   3, .6f, .3f, .2f, .1f) },
    // ============================================================ BRITISH / MODERN
    { "Mówiony post-punk", UK, NEW, "Gitara", "Twarda, sucha gitara pod melorecytację (Shame, Squid, black midi).",
      mk (2, .45f, 0, .3f, .3f, .3f,  0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .4f, .15f, 0, .1f) },
    { "Dublińska ściana", UK, NEW, "Gitara", "Fender na płasko jako baza, mocny przester z przedwzmacniacza sprężynowego pogłosu, SM57 na środku głośnika (Fontaines D.C.).",
      mk (2, .65f, 0, .2f, .2f, 0,    0, .5f, .5f, 0,     4, 400, .25f, .1f, .45f, .12f, 2, .5f, .25f, .4f, .05f) },
    { "Stadionowy chłód", UK, NEW, "Gitara", "Czysta gitara, chorus i kropkowane echo w dużej płycie (Editors, White Lies).",
      mk (0, .15f, 0, 0, .3f, 0,      1, .5f, .4f, .4f,   3, 350, .35f, .1f, .55f, .25f, 2, .7f, .3f, .5f, .05f) },
    { "Bas w przesterze", UK, NEW, "Bas", "Gruby, przesterowany bas z głowy Orange i kolumny Ampeg (Adam Devonshire, IDLES).",
      mk (4, .8f, .1f, .4f, .2f, .4f, 0, .5f, .5f, 0,      2, 300, 0, 0, .5f, 0,          1, .2f, .08f, 0, .05f) },
    { "Głos z megafonu", UK, NEW, "Wokal", "Wokal przez mały piec – wąsko, z pazurem i krótkim echem.",
      mk (1, .3f, -.6f, .2f, -.2f, .3f, 0, .5f, .5f, 0,    2, 300, .2f, 0, .5f, .15f,     1, .3f, .15f, 0, .1f) },
    // ============================================================ AMERICAN / OLD SCHOOL
    { "Gitary splecione", US, OLD, "Gitara", "Jazzmaster i Strat w lampowe Fendery (Super Reverb) lekko pchnięte w przester, mało efektów (Television, „Marquee Moon”).",
      mk (2, .35f, 0, .2f, .35f, 0,   0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .3f, .12f, 0, .1f) },
    { "Ostinato z Nowego Jorku", US, OLD, "Gitara", "Ściśnięte, jasne funkowe ostinato (Talking Heads, „Remain in Light”).",
      mk (0, .1f, -.1f, 0, .4f, .6f,  0, .5f, .5f, 0,     1, 300, .1f, 0, .6f, .1f,      1, .2f, .1f, 0, .1f) },
    { "Pętle Swope'a", US, OLD, "Gitara", "Gitara i taśmowe pętle z magnetofonu przy stole: zwalnianie, przyspieszanie, odwracanie (Mission of Burma, Martin Swope).",
      mk (2, .6f, 0, .2f, .1f, 0,     0, .5f, .5f, 0,     0, 450, .6f, .7f, .4f, .3f,    1, .4f, .2f, 0, .25f) },
    { "EML z Cleveland", US, OLD, "Syntezator", "Modularny EML 200 bez klawiatury: szumy, piski i pulsujące plamy dźwięku zamiast melodii (Allen Ravenstine, Pere Ubu).",
      mk (5, .5f, 0, .3f, 0, 0,       0, .5f, .5f, 0,     0, 180, .45f, .6f, .45f, .3f,  1, .3f, .15f, 0, .3f) },
    { "Bas DI na taśmę", US, OLD, "Bas", "Bas prosto w stół i na taśmę – ciasny i równy.",
      mk (5, .3f, .2f, 0, 0, .5f,     0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          0, .3f, 0, 0, .5f) },
    { "Bębny w piwnicy", US, OLD, "Bębny", "Ściśnięty automat w małym pokoju i na taśmie (Suicide).",
      mk (5, .25f, 0, 0, 0, .5f,      0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .5f, .3f, 0, .35f) },
    // ============================================================ AMERICAN / MODERN
    { "Nowojorski chłód", US, NEW, "Gitara", "Casino w Fender Twin Reverb, lekki przester Vox, cyfrowe delaye Boss i trochę „brudnego” pogłosu z lat 60. (Daniel Kessler, Interpol).",
      mk (2, .35f, 0, .1f, .2f, 0,    0, .5f, .5f, 0,     2, 300, .3f, 0, .7f, .18f,     2, .5f, .3f, .3f, .05f) },
    { "Detroit", US, NEW, "Gitara", "Brudny Twin w dużej sali, ciężko i szeroko (Protomartyr).",
      mk (2, .5f, .1f, 0, 0, 0,       0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          3, .4f, .2f, .3f, .1f) },
    { "Darkwave z garażu", US, NEW, "Syntezator", "Syntezator z chorusem, kropkowane echo i katedra (Boy Harsher).",
      mk (5, .3f, 0, 0, 0, 0,         1, .3f, .6f, .5f,   3, 350, .4f, .1f, .45f, .3f,   3, .7f, .35f, .2f, .1f) },
    { "Gotycki shoegaze", US, NEW, "Gitara", "Gęsty chorus, długie echo i ogromna katedra (Drab Majesty).",
      mk (0, .15f, 0, 0, .2f, 0,      1, .3f, .9f, .9f,   4, 400, .5f, .15f, .4f, .35f,  3, .9f, .45f, .4f, .05f) },
    // ============================================================ EUROPA WSCHODNIA / OLD SCHOOL
    { "Kasparian", EE, OLD, "Gitara", "Stratocaster, chorus Boss (CE-3) i lekki overdrive (OD-2), echo na kropkowaną ósemkę – melodyjne solówki Kino.",
      mk (0, .3f, 0, .1f, .25f, .1f,  1, .9f, .6f, .7f,   3, 350, .35f, .15f, .55f, .28f, 2, .55f, .3f, .3f, .1f) },
    { "Brud z PRL", EE, OLD, "Gitara", "Surowy punk z Jarocina ’84: rozkręcony piec bez upiększeń, mały pokój (stara Siekiera, Dezerter).",
      mk (3, .7f, 0, .3f, .1f, 0,     0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .3f, .15f, 0, .3f) },
    { "Nowa Aleksandria", EE, OLD, "Gitara", "Zimna fala w stylu Killing Joke: przesterowana, metaliczna gitara w dużej przestrzeni (Siekiera, studio Tonpress KAW, 1985).",
      mk (1, .5f, 0, .2f, .2f, 0,     1, .4f, .5f, .4f,   2, 300, .3f, .1f, .45f, .2f,   3, .6f, .3f, .3f, .15f) },
    { "Polivoks przez echo", EE, OLD, "Syntezator", "Ostry radziecki syntezator w taśmowe echo z falowaniem.",
      mk (5, .4f, 0, .2f, 0, 0,       0, .5f, .5f, 0,     3, 350, .55f, .5f, .45f, .35f, 3, .5f, .25f, 0, .3f) },
    { "Bas z magnetofonu", EE, OLD, "Bas", "Bas nagrany w domowych warunkach lat 80.: ciemny, ściśnięty i nasycony taśmą.",
      mk (4, .4f, .2f, 0, -.3f, .4f,  0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .3f, .1f, 0, .6f) },
    { "Głos z Rock-Klubu", EE, OLD, "Wokal", "Wokal z taśmowym echem i płytą jak z leningradzkich nagrań.",
      mk (5, .1f, 0, 0, 0, .5f,       0, .5f, .5f, 0,     2, 300, .25f, .4f, .5f, .2f,   2, .5f, .25f, 0, .3f) },
    // ============================================================ EUROPA WSCHODNIA / MODERN
    { "Doomer", EE, NEW, "Gitara", "Szeroki, falujący chorus, katedra i taśma (Molchat Doma).",
      mk (0, .2f, 0, 0, .2f, 0,       1, .4f, .8f, .8f,   4, 400, .3f, .25f, .45f, .2f,  3, .4f, .22f, .2f, .3f) },
    { "Szkło z bloku", EE, NEW, "Gitara", "Czysty tranzystor z chorusem i krótkim echem (Ploho, Buerak).",
      mk (0, .15f, -.1f, 0, .3f, 0,   1, .6f, .5f, .6f,   2, 350, .25f, .2f, .5f, .2f,   1, .4f, .2f, .2f, .15f) },
    { "Władywostok", EE, NEW, "Gitara", "Jasna, delikatna gitara z lekkim chorusem (Motorama).",
      mk (0, .1f, 0, 0, .4f, 0,       1, .8f, .3f, .4f,   2, 300, .2f, .1f, .55f, .15f,  2, .4f, .2f, .1f, .1f) },
    { "Bas z Mińska", EE, NEW, "Bas", "Bas z głębokim chorusem, prowadzi melodię (Molchat Doma).",
      mk (4, .3f, 0, .1f, .2f, .3f,   1, .6f, .7f, .7f,   2, 300, 0, 0, .5f, 0,          2, .3f, .15f, 0, .15f) },
    { "Ściana pogłosu", EE, NEW, "Syntezator", "Wszystko w przestrzeń: ensemble, długie echo i katedra.",
      mk (5, 0, 0, 0, 0, 0,           3, .3f, .5f, .5f,   4, 400, .5f, .2f, .4f, .3f,    3, .9f, .5f, .2f, .15f) },
    { "Bębny z blokowiska", EE, NEW, "Bębny", "Automat w pokoju, podwojony i lekko na taśmie (Ploho, Molchat Doma).",
      mk (5, .3f, 0, 0, 0, .4f,       0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .4f, .25f, .3f, .2f) },
    // ============================================================ OLD SCHOOL – BRUDNE (dopisane na koncu, zeby nie przesuwac numerow w starych projektach)
    // Pomiar 6 nagran z lat 1979-90: widmo 1-6 kHz o 6-15 dB „gestsze” (przester, tasma, przesluchy) niz nasze czyste presety.
    { "Strawberry na taśmie", UK, OLD, "Gitara", "AC30 pchnięty w przester, kompresja, stół Helios dociśnięty i taśma 2\" mocno nasycona – brud zamiast połysku (Joy Division / Hannett).",
      mk (1, .65f, .1f, .3f, 0, .3f,  0, .5f, .5f, 0,     0, 380, .25f, .15f, .35f, .12f, 2, .45f, .2f, .35f, .55f) },
    { "Brudny Hook", UK, OLD, "Bas", "Bas grany wysoko przez rozkręcony piec, ściśnięty i nasycony na stole i taśmie.",
      mk (4, .8f, 0, .45f, .2f, .4f,  0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .3f, .1f, .15f, .5f) },
    { "Werbel przez Heliosa", UK, OLD, "Bębny", "Automat ostro ściśnięty i przepchnięty przez transformatory stołu i taśmę, z małym pokojem.",
      mk (5, .5f, .1f, .2f, 0, .45f,    0, .5f, .5f, 0,     0, 25, .1f, 0, .5f, .12f,      1, .35f, .2f, .3f, .55f) },
    { "Wokal przez kompresor", UK, OLD, "Wokal", "Głos mocno ściśnięty, z pazurem ze stołu, płyta i taśma.",
      mk (5, .3f, 0, .2f, .1f, .7f,    0, .5f, .5f, 0,     4, 400, .2f, .1f, .45f, .12f,  2, .5f, .25f, .2f, .45f) },
    { "CBGB na taśmie", US, OLD, "Gitara", "Lampowy Fender rozkręcony do granicy, stół i taśma 2\" na czerwono.",
      mk (2, .7f, .1f, .3f, .1f, .25f, 0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .3f, .15f, 0, .5f) },
    { "Dom Pioniera", EE, OLD, "Gitara", "Piec z epoki rozkręcony, stół z PRL przesterowany i domowy szpulowiec – nagrania z prowizorycznego studia (AnTrop, Leningrad).",
      mk (3, .55f, .1f, .35f, 0, .25f,   1, .7f, .4f, .35f,  3, 350, .3f, .3f, .4f, .15f,   1, .35f, .25f, .2f, .6f) },
    { "Magnitizdat", EE, OLD, "Gitara", "Czysta gitara z chorusem, ale przegrana kilka razy z taśmy na taśmę: ciemno, pływa i gęstnieje.",
      mk (0, .45f, .1f, .3f, .1f, .25f, 1, .8f, .5f, .5f,  3, 350, .3f, .3f, .4f, .2f,    2, .5f, .25f, .25f, .5f) },
    { "Jarocin z kasety", EE, OLD, "Bębny", "Bębny jak z koncertowej kasety: ściśnięte, przesterowane na stole, kaseta.",
      mk (5, .55f, .1f, .3f, -.1f, .5f, 0, .5f, .5f, 0,   2, 300, 0, 0, .5f, 0,          1, .5f, .3f, 0, .6f) },
    { "Bas z Tonpressu", EE, OLD, "Bas", "Bas przez lampowy piec i stół z epoki na szpulowiec – ciepło, brudno, równo.",
      mk (4, .7f, .1f, .35f, 0, .4f,   0, .5f, .5f, 0,     2, 300, 0, 0, .5f, 0,          1, .3f, .1f, 0, .55f) },
    // ============================================================ CHORUS BBD (Juno-60: tryby I i II ok. 0,4 i 0,6 Hz, kanaly w przeciwfazie)
    { "Juno I – zimne smyczki", EE, OLD, "Syntezator", "Chorus jak w Juno-60, tryb I: wolny (ok. 0,4 Hz), ciemny i lekko szumiący BBD, szeroko w stereo.",
      mk (5, .05f, 0, 0, 0, 0,        6, .4f, .5f, .6f,   2, 300, 0, 0, .5f, 0,          2, .5f, .2f, 0, .15f) },
    { "Juno II – gitara z bloku", EE, NEW, "Gitara", "Czysta gitara w chorus jak Juno-60, tryb II (ok. 0,6 Hz): wolny, szeroki, 15–25 ms nie rozmywa rytmu.",
      mk (0, .15f, 0, 0, .2f, 0,      6, .6f, .7f, .65f,  2, 300, .2f, .1f, .45f, .15f,  2, .45f, .2f, 0, .15f) },
    // ============================================================ MASTER: na sume miksu (bez efektow, tylko stol, tasma i epoka)
    { "Master: Strawberry 1979", UK, OLD, "Master", "Na sumę: stół Helios i taśma 2\", pasmo i szerokość jak na nagraniach Joy Division z 1979.",
      mk (5, 0, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .12f)},
    { "Master: Londyn 1981", UK, OLD, "Master", "Na sumę: stół w stylu Neve, taśma 2\", krzywa old school.",
      mk (5, 0, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .1f)},
    { "Master: Nowy Jork 1978", US, OLD, "Master", "Na sumę: stół w stylu Neve i taśma 2\" mocniej nasycona.",
      mk (5, 0, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .15f)},
    { "Master: AnTrop na szpuli", EE, OLD, "Master", "Na sumę: stół z epoki i domowy szpulowiec – jak leningradzkie nagrania rozsyłane na szpulach.",
      mk (5, 0, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .15f)},
    { "Master: magnitizdat", EE, OLD, "Master", "Na sumę: kopia z kopii – ciemno, pływa, gęsto. Jak album przegrywany z taśmy na taśmę.",
      mk (5, 0, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .2f)},
    { "Master: kaseta z Jarocina", EE, OLD, "Master", "Na sumę: przesterowany stół i kaseta.",
      mk (5, 0, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .2f)},
    { "Master: Mińsk 2018", EE, NEW, "Master", "Na sumę: modern ciemny – ciemna góra, wąskie stereo, głośno i ściśnięte; nagranie w DAW z odrobiną kasety (Molchat Doma).",
      mk (5, .05f, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .15f) },
    { "Master: darkwave", US, NEW, "Master", "Na sumę: modern ciemny bez taśmy – czysto, ciemno i głośno.",
      mk (5, .05f, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .05f) },
    { "Master: zespół na żywo", UK, NEW, "Master", "Na sumę: modern zespołowy – stół SSL, pełne pasmo i delikatne klejenie 2:1.",
      mk (5, .05f, 0, 0, 0, 0,  0, .5f, .5f, 0,  2, 300, 0, 0, .5f, 0,  0, .4f, 0, 0, .1f) },
    };
    // modern zespolowy, sprezyna i slapback wg wskazowek dla wspolczesnego post-punku (przyblizone)
    auto ov = [&v] (const char* name, auto fn) { for (auto& x : v) if (std::string (x.name) == name) fn (x); };
    ov ("Las o północy", [] (Preset& x) { x.p.micDist = .5f; });
    ov ("Mówiony post-punk", [] (Preset& x) { x.era = 2; x.p.mid = -.2f; x.p.treble = .4f; x.p.echoSync = 0; x.p.echoMs = 110; x.p.echoFb = .1f; x.p.echoMix = .12f; x.p.roomType = 4; x.p.roomSize = .4f; x.p.roomMix = .15f; });
    ov ("Dublińska ściana", [] (Preset& x) { x.era = 2; x.p.roomType = 4; x.p.roomSize = .5f; x.p.roomMix = .25f; });
    ov ("Stadionowy chłód", [] (Preset& x) { x.era = 2; x.p.mid = -.3f; });
    ov ("Bas w przesterze", [] (Preset& x) { x.era = 2; });
    ov ("Głos z megafonu", [] (Preset& x) { x.era = 2; });
    ov ("Nowojorski chłód", [] (Preset& x) { x.era = 2; x.p.roomType = 4; x.p.roomSize = .5f; x.p.roomMix = .3f; });
    ov ("Detroit", [] (Preset& x) { x.era = 2; });
    for (auto& x : v)
    {
        x.p.era = x.era;
        const std::string src = x.source;
        x.p.lowCut = src == "Gitara" ? (x.era == 0 ? 80.0f : 120.0f) : src == "Bas" ? 40.0f : src == "Wokal" ? 160.0f : src == "Bębny" ? 30.0f : 50.0f;
        // stol i tasma wg regionu i epoki (docs/RESEARCH.md: co potwierdzone, co przyblizone)
        if (x.era == 0)
        {
            if (x.region == EE)      { x.p.console = 4; x.p.tapeType = 1; } // AnTrop / Tonpress: stol z epoki + szpulowiec
            else                     { x.p.console = 2; x.p.tapeType = 0; } // zawodowe studio: Neve-podobny stol + 2"
        }
        else if (x.era == 2)         { x.p.console = 3; x.p.tapeType = 0; } // zespol w studiu: SSL
        else                         { x.p.console = 0; x.p.tapeType = 0; } // DIY w DAW (Molchat Doma: FL Studio)
    }
    // Strawberry Studios (Stockport) mialo stol Helios – wszystkie presety Hannetta / Joy Division
    for (auto* n : { "Atmosfera Hannetta", "Bas melodyczny", "Bas z „Closer”", "Smyczki Solina", "Hannett na bębnach", "Baryton w katedrze" })
        ov (n, [] (Preset& x) { x.p.console = 1; });
    ov ("Brud z PRL",          [] (Preset& x) { x.p.tapeType = 2; x.p.consDrive = .5f; }); // koncertowe nagrania na kasecie
    ov ("Bas z magnetofonu",   [] (Preset& x) { x.p.tapeType = 2; });
    ov ("Pętle Swope'a",       [] (Preset& x) { x.p.tapeType = 1; x.p.console = 0; });
    ov ("Bębny w piwnicy",     [] (Preset& x) { x.p.tapeType = 1; x.p.console = 0; });
    ov ("Doomer",              [] (Preset& x) { x.p.tapeType = 2; });
    ov ("Bębny z blokowiska",  [] (Preset& x) { x.p.tapeType = 2; });
    ov ("Głos z Rock-Klubu",   [] (Preset& x) { x.p.tapeType = 3; x.p.tape = .25f; }); // nagrania kopiowane z tasmy na tasme (magnitizdat)
    // brudne old school: mocniej dociskany stol
    for (auto* n : { "Strawberry na taśmie", "Brudny Hook", "Werbel przez Heliosa", "Wokal przez kompresor" })
        ov (n, [] (Preset& x) { x.p.console = 1; x.p.consDrive = .75f; });
    ov ("CBGB na taśmie",    [] (Preset& x) { x.p.consDrive = .7f; });
    ov ("Dom Pioniera",      [] (Preset& x) { x.p.consDrive = .8f; });
    ov ("Magnitizdat",       [] (Preset& x) { x.p.consDrive = .6f; x.p.tapeType = 3; });
    ov ("Jarocin z kasety",  [] (Preset& x) { x.p.consDrive = .85f; x.p.tapeType = 2; });
    ov ("Bas z Tonpressu",   [] (Preset& x) { x.p.consDrive = .7f; });
    ov ("Master: Strawberry 1979",   [] (Preset& x) { x.p.console = 1; x.p.consDrive = .1f; });
    ov ("Master: Londyn 1981",       [] (Preset& x) { x.p.console = 2; x.p.consDrive = .1f; });
    ov ("Master: Nowy Jork 1978",    [] (Preset& x) { x.p.console = 2; x.p.consDrive = .15f; x.p.tapeType = 0; });
    ov ("Master: AnTrop na szpuli",  [] (Preset& x) { x.p.console = 4; x.p.consDrive = .2f; x.p.tapeType = 1; });
    ov ("Master: magnitizdat",       [] (Preset& x) { x.p.console = 4; x.p.consDrive = .2f; x.p.tapeType = 3; });
    ov ("Master: kaseta z Jarocina", [] (Preset& x) { x.p.console = 4; x.p.consDrive = .25f; x.p.tapeType = 2; });
    ov ("Master: Mińsk 2018",        [] (Preset& x) { x.p.console = 0; x.p.tapeType = 2; });
    ov ("Master: darkwave",          [] (Preset& x) { x.p.console = 0; });
    ov ("Master: zespół na żywo",    [] (Preset& x) { x.era = 2; x.p.era = 2; x.p.console = 3; x.p.consDrive = .3f; });
    for (auto& x : v) if (std::string (x.source) == "Master") { x.p.lowCut = 20; x.p.cab = false; }
    return v;
}

#include "FxTrims.h"

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> v = [] {
        auto w = makePresets();
        for (size_t i = 0; i < w.size() && i < kPresetTrims.size(); ++i) w[i].p.outDb = kPresetTrims[i];
        return w;
    }();
    return v;
}
} // namespace blokfx
