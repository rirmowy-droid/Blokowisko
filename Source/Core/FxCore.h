// Blokowisko FX - studio post-punkowe: kompresor, wzmacniacz z kolumna,
// modulacja (chorus / flanger / ensemble / wibrato), echo tasmowe,
// podwojenie (ADT), przestrzen, tasma. Bez zaleznosci od JUCE.
#pragma once
#include "Dsp.h"
#include <array>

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

constexpr int kNumMods = 5;   // Wyl, Chorus, Flanger, Ensemble, Wibrato
constexpr int kNumRooms = 4;  // Wyl, Pokoj, Plyta, Katedra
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
};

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
        static const float mul[kNumRooms] = { 1, 0.35f, 0.9f, 2.2f }, rt[kNumRooms] = { 1, 0.45f, 1.8f, 4.5f },
                           damp[kNumRooms] = { 6000, 6000, 7500, 3500 }, pre[kNumRooms] = { 0, 4, 10, 25 };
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
    }
    inline void tick (float inL, float inR, float& oL, float& oR)
    {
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
    float fs = 44100, len[4] { 100, 100, 100, 100 }, g[4] {}, preMs = 10;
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
        room.prepare (fs);
        echoHp.setLP (120, fs);
        tapeL.setLP (16000, fs); tapeR.setLP (16000, fs);
        dcL.setLP (10, fs); dcR.setLP (10, fs);
        reset();
    }

    void reset()
    {
        modL.clear(); modR.clear(); echo.clear(); dblA.clear(); dblB.clear(); room.clear();
        ampL.reset(); ampR.reset();
        env = 0; echoCur = -1; fbL = fbR = 0;
    }

    void process (float* L, float* R, int n, double hostBpm)
    {
        ampL.update (p); ampR.update (p);
        room.update (p.roomType, p.roomSize);
        echoLp.setLP (1500.0f + p.echoTone * 7000.0f, fs);
        const float tapeLpF = 18000.0f - p.tape * 9000.0f;
        tapeL.setLP (tapeLpF, fs); tapeR.setLP (tapeLpF, fs);
        const float tapeK = 1.0f + p.tape * 2.5f, tapeN = 1.0f / std::tanh (tapeK);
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
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];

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

            // 3) modulacja
            if (p.modType > 0 && p.modMix > 0.001f)
            {
                lfo += lfoInc; if (lfo >= 1) lfo -= 1;
                const float s = std::sin (2 * kPi * lfo), c = std::cos (2 * kPi * lfo);
                const float ms = 0.001f * fs;
                float wl = 0, wr = 0;
                switch (p.modType)
                {
                    case 1: // chorus w stylu JC-120
                        modL.push (l); modR.push (r);
                        wl = modL.read ((7.0f + p.modDepth * 3.5f * s) * ms);
                        wr = modR.read ((7.0f - p.modDepth * 3.5f * s) * ms);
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

            // 7) tasma
            if (p.tape > 0.001f)
            {
                l = tapeL.lp (std::tanh (l * tapeK) * tapeN);
                r = tapeR.lp (std::tanh (r * tapeK) * tapeN);
            }

            // 8) wyjscie + ochrona uszu
            l = dcL.hp (l) * outG; r = dcR.hp (r) * outG;
            if (! std::isfinite (l) || ! std::isfinite (r)) { reset(); l = r = 0; }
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
};

// ---------------------------------------------------------------- presety
struct Preset { const char* name; const char* category; const char* hint; FxParams p; };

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

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> v = {
        { "Szkło z bloku", "Gitara", "Czysty tranzystor z chorusem i krótkim echem. Punkt wyjścia do zimnej fali.",
          mk (0, .15f, -.1f, 0, .3f, 0, 1, .6f, .5f, .6f, 2, 350, .25f, .2f, .5f, .2f, 1, .4f, .2f, .2f, .15f, -0.4f) },
        { "Atmosfera Hannetta", "Gitara", "Sucha gitara rozsunięta podwojeniem, płyta i odległe echo (Joy Division).",
          mk (2, .25f, 0, -.2f, .1f, 0, 0, .5f, .5f, 0, 0, 380, .35f, .15f, .4f, .18f, 2, .6f, .35f, .6f, .25f, -0.3f) },
        { "Las o północy", "Gitara", "Flanger w zwolnionym tempie i ćwierćnutowe echo (The Cure, „Seventeen Seconds”).",
          mk (0, .1f, 0, 0, .2f, 0, 2, .15f, .7f, .55f, 4, 400, .3f, .1f, .5f, .22f, 2, .5f, .25f, .1f, .1f, -0.1f) },
        { "Zimny dzwon", "Gitara", "Jasny, dzwoniący AC30 i taśmowe echo z falowaniem.",
          mk (1, .35f, 0, 0, .25f, 0, 0, .5f, .5f, 0, 3, 350, .4f, .35f, .5f, .25f, 1, .5f, .2f, 0, .2f, -8.3f) },
        { "Kasparian", "Gitara", "Gęsty chorus i echo na kropkowaną ósemkę – melodyjne solówki w stylu Kino.",
          mk (0, .1f, 0, 0, .25f, .2f, 1, .9f, .6f, .7f, 3, 350, .35f, .15f, .55f, .28f, 2, .55f, .3f, .3f, .1f, -2.1f) },
        { "Doomer", "Gitara", "Szeroki, falujący chorus, katedra i taśma (Molchat Doma).",
          mk (0, .2f, 0, 0, .2f, 0, 1, .4f, .8f, .8f, 4, 400, .3f, .25f, .45f, .2f, 3, .4f, .22f, .2f, .3f, -1.7f) },
        { "Brud z PRL", "Gitara", "Rozkręcony piec bez upiększeń, mały pokój (Siekiera, Dezerter).",
          mk (3, .7f, 0, .3f, .1f, 0, 0, .5f, .5f, 0, 2, 300, 0, 0, .5f, 0, 1, .3f, .15f, 0, .3f, -20.6f) },
        { "Funk z fabryki", "Gitara", "Sucho, ostro, ściśnięte – rytmiczne szarpanie (Gang of Four).",
          mk (0, .3f, -.2f, .2f, .4f, .5f, 0, .5f, .5f, 0, 2, 300, 0, 0, .5f, 0, 1, .2f, .1f, 0, .1f, -6.8f) },
        { "Bas melodyczny", "Bas", "Wysoko grany bas z lekkim przesterem i chorusem – prowadzi melodię (Peter Hook).",
          mk (4, .45f, -.2f, .3f, .4f, .4f, 1, .5f, .4f, .4f, 2, 300, 0, 0, .5f, 0, 1, .3f, .1f, 0, .15f, -6.3f) },
        { "Bas z chorusem", "Bas", "Okrągły bas z szerokim chorusem i odrobiną płyty (The Cure, Motorama).",
          mk (4, .2f, .1f, 0, .2f, .3f, 1, .7f, .6f, .6f, 2, 300, 0, 0, .5f, 0, 2, .4f, .15f, 0, .15f, -3.5f) },
        { "Bas DI na taśmę", "Bas", "Bas prosto w stół i na taśmę – ciasny i równy.",
          mk (5, .3f, .2f, 0, 0, .5f, 0, .5f, .5f, 0, 2, 300, 0, 0, .5f, 0, 0, .3f, 0, 0, .5f, -7.8f) },
        { "Smyczki Solina", "Syntezator", "Ensemble jak w ARP Solina / Omni – płaszcz smyczków na „Closer”.",
          mk (5, .05f, 0, 0, 0, 0, 3, .7f, .7f, .9f, 2, 300, 0, 0, .5f, 0, 2, .7f, .35f, .2f, .1f, 3.1f) },
        { "Polivoks przez echo", "Syntezator", "Ostry syntezator w taśmowe echo z falowaniem i katedrą.",
          mk (5, .4f, 0, .2f, 0, 0, 0, .5f, .5f, 0, 3, 350, .55f, .5f, .45f, .35f, 3, .5f, .25f, 0, .3f, -4.6f) },
        { "Ściana pogłosu", "Syntezator", "Wszystko w przestrzeń: ensemble, długie echo i katedra.",
          mk (5, 0, 0, 0, 0, 0, 3, .3f, .5f, .5f, 4, 400, .5f, .2f, .4f, .3f, 3, .9f, .5f, .2f, .15f, 1.3f) },
        { "Bębny w piwnicy", "Bębny", "Ściśnięty automat w małym pokoju i na taśmie.",
          mk (5, .25f, 0, 0, 0, .5f, 0, .5f, .5f, 0, 2, 300, 0, 0, .5f, 0, 1, .5f, .3f, 0, .35f, -3.3f) },
        { "Hannett na bębnach", "Bębny", "Szerokie, „cyfrowe” bębny: podwojenie, krótkie odbicie i płyta.",
          mk (5, .1f, 0, 0, 0, .3f, 0, .5f, .5f, 0, 0, 60, .2f, 0, .5f, .15f, 2, .4f, .25f, .5f, .2f, -3.4f) },
        { "Głos z megafonu", "Wokal", "Wokal przez mały piec – wąsko, z pazurem i krótkim echem.",
          mk (1, .3f, -.6f, .2f, -.2f, .3f, 0, .5f, .5f, 0, 2, 300, .2f, 0, .5f, .15f, 1, .3f, .15f, 0, .1f, -9.3f) },
        { "Baryton w katedrze", "Wokal", "Niski głos w długim pogłosie z lekkim podwojeniem (Ian Curtis, Kino).",
          mk (5, .1f, 0, 0, .1f, .4f, 0, .5f, .5f, 0, 4, 400, .3f, .1f, .5f, .15f, 3, .6f, .3f, .2f, .1f, -4.7f) },
        { "Czysto", "Inne", "Wszystkie efekty wyłączone – sama konsoleta.",
          mk (5, 0, 0, 0, 0, 0, 0, .5f, .5f, 0, 2, 300, 0, 0, .5f, 0, 0, .4f, 0, 0, 0, 2.6f) },
    };
    return v;
}
} // namespace blokfx
