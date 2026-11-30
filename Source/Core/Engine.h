// Blokowisko - silnik: glosy, sekwencer, efekty
#pragma once
#include "Voice.h"
#include "Patterns.h"
#include <atomic>

namespace blok
{
struct Params
{
    int machine = 3;
    float swing = 0;
    float lvl[kNumLanes], tune[kNumLanes], dec[kNumLanes], pan[kNumLanes];
    bool mute[kNumLanes];
    float hannett = 0.0f, hannettMs = 22, plate = 0.12f, tape = 0.1f, crush = 0, master = 0.8f;
    float gated = 0, gateMs = 250;     // bramkowany poglos (werbel, tomy, klask)
    float hedges = 0;                  // talerze przez trzy szybkie kompresory w szeregu
    float squeeze = 0, parallel = 0;   // kompresja szyny i kompresja rownolegla
    bool seqOn = true;
    Params() { for (int i = 0; i < kNumLanes; ++i) { lvl[i] = 0.8f; tune[i] = 0; dec[i] = 1; pan[i] = 0; mute[i] = false; } }
};

struct Transport { bool playing = false; double ppq = 0; double bpm = 120; };
struct Event { int offset; int lane; float vel; };

// --- krotki stereo delay w stylu AMS (Hannett) ---
class HannettDelay
{
public:
    void prepare (float sr) { fs = sr; l.init ((int) (0.2f * sr)); r.init ((int) (0.2f * sr)); lpL.setLP (6500, sr); lpR.setLP (6500, sr); }
    void clear() { l.clear(); r.clear(); }
    inline void tick (float in, float ms, float& outL, float& outR)
    {
        const float dL = ms * 0.001f * fs, dR = ms * 1.37f * 0.001f * fs;
        const float yl = l.read (dL), yr = r.read (dR);
        l.push (in + lpL.lp (yr) * 0.2f);
        r.push (in + lpR.lp (yl) * 0.2f);
        outL = yl; outR = yr;
    }
private:
    float fs = 44100;
    DelayLine l, r;
    OnePole lpL, lpR;
};

// --- ciemna plyta (FDN 4x4) ---
class Plate
{
public:
    void prepare (float sr)
    {
        fs = sr;
        static const float lens[4] = { 0.0253f, 0.0349f, 0.0424f, 0.0514f };
        for (int i = 0; i < 4; ++i) { d[i].init ((int) (lens[i] * sr) + 8); len[i] = lens[i] * sr; lp[i].setLP (5200, sr); }
        pre.init ((int) (0.05f * sr));
        hp.setLP (180, sr);
        const float rt = 1.7f;
        for (int i = 0; i < 4; ++i) g[i] = std::pow (10.0f, -3.0f * (len[i] / sr) / rt);
    }
    void clear() { for (auto& x : d) x.clear(); pre.clear(); }
    inline void tick (float in, float& oL, float& oR)
    {
        pre.push (hp.hp (in));
        const float x = pre.read (0.012f * fs);
        float y[4];
        for (int i = 0; i < 4; ++i) y[i] = lp[i].lp (d[i].read (len[i]));
        const float s = 0.5f * (y[0] + y[1] + y[2] + y[3]);
        for (int i = 0; i < 4; ++i) d[i].push ((y[i] - s) * g[i] + x * 0.5f);
        oL = y[0] + y[2] * 0.6f; oR = y[1] + y[3] * 0.6f;
    }
private:
    float fs = 44100, len[4] {}, g[4] {};
    DelayLine d[4], pre;
    OnePole lp[4], hp;
};


// --- szybki kompresor (charakter FET / 1176) ---
struct FastComp
{
    float env = 0, att = 0, rel = 0;
    void prepare (float fs, float attMs, float relMs) { att = std::exp (-1.0f / (attMs * 0.001f * fs)); rel = std::exp (-1.0f / (relMs * 0.001f * fs)); env = 0; }
    // zwraca wzmocnienie dla poziomu detekcji a
    inline float gain (float a, float thr, float ratio)
    {
        env = a > env ? att * env + (1 - att) * a : rel * env + (1 - rel) * a;
        return env > thr ? std::pow (env / thr, 1.0f / ratio - 1.0f) : 1.0f;
    }
};

// --- bramkowany poglos (lata 80.): gesty poglos uciety bramka po kazdym uderzeniu ---
class GatedVerb
{
public:
    void prepare (float sr)
    {
        fs = sr;
        static const float lens[4] = { 0.0211f, 0.0263f, 0.0317f, 0.0371f };
        for (int i = 0; i < 4; ++i) { d[i].init ((int) (lens[i] * sr) + 8); len[i] = lens[i] * sr; lp[i].setLP (8000, sr); g[i] = std::pow (10.0f, -3.0f * lens[i] / 2.5f); }
        hp.setLP (200, sr);
        close = std::exp (-1.0f / (0.008f * sr));
    }
    void clear() { for (auto& x : d) x.clear(); gate = 0; holdLeft = 0; }
    void trigger (float ms) { holdLeft = (int) (ms * 0.001f * fs); gate = 1; }
    inline void tick (float in, float& oL, float& oR)
    {
        const float x = hp.hp (in);
        float y[4];
        for (int i = 0; i < 4; ++i) y[i] = lp[i].lp (d[i].read (len[i]));
        const float s = 0.5f * (y[0] + y[1] + y[2] + y[3]);
        for (int i = 0; i < 4; ++i) d[i].push ((y[i] - s) * g[i] + x * 0.6f);
        if (holdLeft > 0) --holdLeft; else gate *= close;
        oL = (y[0] + y[2] * 0.7f) * gate; oR = (y[1] + y[3] * 0.7f) * gate;
    }
private:
    float fs = 44100, len[4] {}, g[4] {}, gate = 0, close = 0.99f;
    int holdLeft = 0;
    DelayLine d[4];
    OnePole lp[4], hp;
};

class Engine
{
public:
    std::atomic<int> playStep { -1 };

    void prepare (float sampleRate, int /*maxBlock*/)
    {
        fs = sampleRate;
        for (auto& v : voices) v.prepare (fs);
        for (auto& v : svoices) v.prepare (fs);
        hannett.prepare (fs); plate.prepare (fs); gverb.prepare (fs);
        for (auto& c : cymComp) c.prepare (fs, 0.1f, 400.0f);
        busComp.prepare (fs, 0.3f, 80.0f); parComp.prepare (fs, 0.1f, 120.0f);
        wow.init ((int) (0.02f * fs)); wow.clear(); wowL.init ((int) (0.02f * fs)); wowL.clear();
        tapeLpL.setLP (16000, fs); tapeLpR.setLP (16000, fs);
        ageL.setLP (16000, fs); ageR.setLP (16000, fs);
        dcL.setLP (12, fs); dcR.setLP (12, fs);
        computeNorms();
        evBuf.reserve (4096);
        if (pattern.name.empty()) pattern = library()[0];
    }

    Pattern pattern;  // biezacy wzor (edytowany z UI)
    Params  p;
    // sample uzytkownika: wlasciciel trzyma dane, silnik tylko wskaznik (podmiana bez blokady)
    std::array<std::atomic<const SampleData*>, kNumLanes> samples {};

    void process (float* outL, float* outR, int n, const Transport& tr, const Event* ev, int nev)
    {
        // 1) zbierz zdarzenia: MIDI + sekwencer
        evBuf.clear();
        for (int i = 0; i < nev; ++i) evBuf.push_back (ev[i]);
        if (const int a = pendingAudition.exchange (-1); a >= 0)
            evBuf.push_back ({ 0, a / 1000, (float) (a % 1000) / 999.0f });
        if (p.seqOn && tr.playing && tr.bpm > 1)
            sequence (tr, n);
        else if (! tr.playing)
            playStep.store (-1);
        std::sort (evBuf.begin(), evBuf.end(), [] (const Event& a, const Event& b) { return a.offset < b.offset; });

        const MachineDef& m = machine (p.machine);
        if (m.ageLp != lastAge) { ageL.setLP (m.ageLp, fs); ageR.setLP (m.ageLp, fs); lastAge = m.ageLp; }
        const float mDriveK = 1.0f + m.drive * 3.0f, mDriveN = 1.0f / std::tanh (mDriveK);

        float panL[kNumLanes], panR[kNumLanes], gain[kNumLanes];
        for (int l = 0; l < kNumLanes; ++l)
        {
            const float a = (clampf (p.pan[l], -1, 1) + 1) * 0.25f * kPi;
            panL[l] = std::cos (a) * 1.4142f; panR[l] = std::sin (a) * 1.4142f;
            const float lv = clampf (p.lvl[l], 0, 1.5f);
            gain[l] = p.mute[l] ? 0.0f : lv * lv;
        }
        static const float hSend[kNumLanes] = { .1f, .6f, 1, .8f, .2f, .7f, .2f, .7f, .1f, .8f };
        static const float pSend[kNumLanes] = { .15f, .5f, 1, .9f, .15f, .6f, .3f, .6f, .4f, .8f };
        static const float gSend[kNumLanes] = { .05f, .3f, 1, .9f, 0, .8f, 0, .8f, 0, .4f };

        tapeLpL.setLP (18000.0f - p.tape * 9000.0f, fs); tapeLpR.setLP (18000.0f - p.tape * 9000.0f, fs);
        const float tapeK = 1.0f + p.tape * 3.0f, tapeN = 1.0f / std::tanh (tapeK);
        const float bits = 16.0f - p.crush * 10.0f, q = std::pow (2.0f, bits - 1);
        const int hold = 1 + (int) (p.crush * 4.0f);
        const float wowRate = 0.6f / fs, wowDepth = p.tape * 0.0005f * fs;

        size_t ei = 0;
        for (int i = 0; i < n; ++i)
        {
            while (ei < evBuf.size() && evBuf[ei].offset <= i) { fire (evBuf[ei], m); ++ei; }

            float busL = 0, busR = 0, hIn = 0, pIn = 0, gIn = 0, cymL = 0, cymR = 0;
            for (int l = 0; l < kNumLanes; ++l)
            {
                float s = m.usesSamples ? svoices[(size_t) l].tick() : voices[(size_t) l].tick() * norm[p.machine][l];
                if (s == 0.0f) continue;
                s *= gain[l];
                if (l == CH || l == OH || l == CYM) { cymL += s * panL[l]; cymR += s * panR[l]; }
                else { busL += s * panL[l]; busR += s * panR[l]; }
                hIn += s * hSend[l]; pIn += s * pSend[l]; gIn += s * gSend[l];
            }
            // talerze Hedgesa: trzy szybkie kompresory w szeregu = dlugi, „syczacy” sustain
            if (p.hedges > 0.001f)
            {
                const float thr = 0.3f * (1.0f - 0.9f * p.hedges);
                const float make = 0.3f / (thr * std::pow (0.3f / thr, 1.0f / 8.0f));
                float cl = cymL, cr = cymR;
                for (auto& c : cymComp)
                {
                    const float g = c.gain (std::max (std::fabs (cl), std::fabs (cr)), thr, 8.0f) * make;
                    cl = std::tanh (cl * g); cr = std::tanh (cr * g);
                }
                cymL = cymL * (1 - p.hedges) + cl * p.hedges * 0.8f;
                cymR = cymR * (1 - p.hedges) + cr * p.hedges * 0.8f;
            }
            busL += cymL; busR += cymR;
            // charakter automatu
            busL = ageL.lp (std::tanh (busL * mDriveK) * mDriveN);
            busR = ageR.lp (std::tanh (busR * mDriveK) * mDriveN);

            // scisk szyny (4:1, szybki atak) i kompresja rownolegla (20:1 domieszana do suchego)
            if (p.squeeze > 0.001f)
            {
                const float thr = 0.5f * (1.0f - 0.85f * p.squeeze);
                const float g = busComp.gain (std::max (std::fabs (busL), std::fabs (busR)), thr, 4.0f) * (1.0f + p.squeeze * 1.2f);
                busL *= g; busR *= g;
            }
            if (p.parallel > 0.001f)
            {
                const float g = parComp.gain (std::max (std::fabs (busL), std::fabs (busR)), 0.04f, 20.0f) * 5.0f;
                busL = (busL + std::tanh (busL * g) * p.parallel * 0.7f) / (1.0f + 0.3f * p.parallel);
                busR = (busR + std::tanh (busR * g) * p.parallel * 0.7f) / (1.0f + 0.3f * p.parallel);
            }

            float hl, hr, rl, rr, gl = 0, gr = 0;
            hannett.tick (hIn, p.hannettMs, hl, hr);
            plate.tick (pIn, rl, rr);
            if (p.gated > 0.001f) gverb.tick (gIn, gl, gr);
            float L = busL + (hl * p.hannett) + rl * p.plate * 0.55f + gl * p.gated * 0.9f;
            float R = busR + (hr * p.hannett) + rr * p.plate * 0.55f + gr * p.gated * 0.9f;

            // tasma: wow + nasycenie + gora
            if (p.tape > 0.001f)
            {
                wowPh += wowRate; if (wowPh > 1) wowPh -= 1;
                const float dly = 0.004f * fs + wowDepth * std::sin (2 * kPi * wowPh);
                wowL.push (L); wow.push (R);
                L = wowL.read (dly); R = wow.read (dly);
                L = tapeLpL.lp (std::tanh (L * tapeK) * tapeN);
                R = tapeLpR.lp (std::tanh (R * tapeK) * tapeN);
            }
            // bity (sampler 12-bit w stylu RX-11 / DMX)
            if (p.crush > 0.001f)
            {
                if (holdCnt++ % hold == 0) { heldL = std::round (L * q) / q; heldR = std::round (R * q) / q; }
                L = heldL; R = heldR;
            }
            L = dcL.hp (L); R = dcR.hp (R);
            // wyjscie + miekki ogranicznik (ochrona uszu)
            L *= p.master; R *= p.master;
            outL[i] = 0.97f * std::tanh (L / 0.97f);
            outR[i] = 0.97f * std::tanh (R / 0.97f);
        }
        while (ei < evBuf.size()) { fire (evBuf[ei], m); ++ei; }
    }

    // pojedyncze uderzenie (podglad z UI)
    void audition (int lane, float vel) { pendingAudition.store (lane * 1000 + (int) (vel * 999)); }

private:
    void sequence (const Transport& tr, int n)
    {
        const double ppqPerSample = tr.bpm / (60.0 * fs);
        const double p0 = tr.ppq, p1 = tr.ppq + ppqPerSample * n;
        const int len = std::max (1, pattern.length);
        const long long k0 = (long long) std::floor (p0 * 4.0) - 1, k1 = (long long) std::floor (p1 * 4.0) + 1;
        for (long long k = k0; k <= k1; ++k)
        {
            const double tk = (double) k * 0.25 + ((k & 1) ? p.swing * 0.25 : 0.0);
            if (tk < p0 || tk >= p1) continue;
            const int off = (int) ((tk - p0) / ppqPerSample);
            const int step = (int) (((k % len) + len) % len);
            playStep.store (step);
            for (int l = 0; l < kNumLanes; ++l)
            {
                const uint8_t v = pattern.steps[(size_t) l][(size_t) step];
                if (v) evBuf.push_back ({ std::clamp (off, 0, n - 1), l, v == 2 ? 1.0f : 0.72f });
            }
        }
    }

    void fire (const Event& e, const MachineDef& m)
    {
        const int l = e.lane;
        if (l < 0 || l >= kNumLanes) return;
        if (l == CH) { voices[OH].choke(); svoices[OH].choke(); }
        if (l == SD || l == CLAP || l == TOML || l == TOMH) gverb.trigger (p.gateMs);
        if (m.usesSamples)
            svoices[(size_t) l].trigger (samples[(size_t) l].load(), e.vel, p.tune[l], p.dec[l]);
        else
            voices[(size_t) l].trigger (m.v[(size_t) l], e.vel, p.tune[l], p.dec[l], ++seed);
    }

    void computeNorms()
    {
        static const float target[kNumLanes] = { .9f, .45f, .75f, .6f, .32f, .7f, .32f, .65f, .32f, .5f };
        DrumVoice v;
        const float sr = 44100;
        v.prepare (sr);
        for (int mi = 0; mi < kNumMachines; ++mi)
        {
            const MachineDef& m = machine (mi);
            for (int l = 0; l < kNumLanes; ++l)
            {
                norm[mi][l] = 1;
                if (m.usesSamples) continue;
                v.trigger (m.v[(size_t) l], 1.0f, 0, 1, 7);
                float pk = 0;
                for (int i = 0; i < (int) sr && v.isActive(); ++i) pk = std::max (pk, std::fabs (v.tick()));
                norm[mi][l] = pk > 1e-5f ? target[l] / pk : 1.0f;
            }
        }
    }

    float fs = 44100;
    std::array<DrumVoice, kNumLanes> voices;
    std::array<SampleVoice, kNumLanes> svoices;
    float norm[kNumMachines][kNumLanes] {};
    std::vector<Event> evBuf = std::vector<Event> (0);
    HannettDelay hannett;
    Plate plate;
    GatedVerb gverb;
    std::array<FastComp, 3> cymComp;
    FastComp busComp, parComp;
    DelayLine wow, wowL;
    float wowPh = 0;
    OnePole tapeLpL, tapeLpR, ageL, ageR, dcL, dcR;
    float lastAge = -1, heldL = 0, heldR = 0;
    unsigned holdCnt = 0;
    uint32_t seed = 1;
public:
    std::atomic<int> pendingAudition { -1 };
    void reserve (int n) { evBuf.reserve ((size_t) n); }
};
} // namespace blok
