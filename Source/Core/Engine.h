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
    float hannett = 0.15f, hannettMs = 22, plate = 0.2f, tape = 0.2f, crush = 0, master = 0.8f;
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
        l.push (in + lpL.lp (yr) * 0.38f);
        r.push (in + lpR.lp (yl) * 0.38f);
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

class Engine
{
public:
    std::atomic<int> playStep { -1 };

    void prepare (float sampleRate, int /*maxBlock*/)
    {
        fs = sampleRate;
        for (auto& v : voices) v.prepare (fs);
        for (auto& v : svoices) v.prepare (fs);
        hannett.prepare (fs); plate.prepare (fs);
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

        tapeLpL.setLP (18000.0f - p.tape * 9000.0f, fs); tapeLpR.setLP (18000.0f - p.tape * 9000.0f, fs);
        const float tapeK = 1.0f + p.tape * 3.0f, tapeN = 1.0f / std::tanh (tapeK);
        const float bits = 16.0f - p.crush * 10.0f, q = std::pow (2.0f, bits - 1);
        const int hold = 1 + (int) (p.crush * 4.0f);
        const float wowRate = 0.6f / fs, wowDepth = p.tape * 0.0005f * fs;

        size_t ei = 0;
        for (int i = 0; i < n; ++i)
        {
            while (ei < evBuf.size() && evBuf[ei].offset <= i) { fire (evBuf[ei], m); ++ei; }

            float busL = 0, busR = 0, hIn = 0, pIn = 0;
            for (int l = 0; l < kNumLanes; ++l)
            {
                float s = m.usesSamples ? svoices[(size_t) l].tick() : voices[(size_t) l].tick() * norm[p.machine][l];
                if (s == 0.0f) continue;
                s *= gain[l];
                busL += s * panL[l]; busR += s * panR[l];
                hIn += s * hSend[l]; pIn += s * pSend[l];
            }
            // charakter automatu
            busL = ageL.lp (std::tanh (busL * mDriveK) * mDriveN);
            busR = ageR.lp (std::tanh (busR * mDriveK) * mDriveN);

            float hl, hr, rl, rr;
            hannett.tick (hIn, p.hannettMs, hl, hr);
            plate.tick (pIn, rl, rr);
            float L = busL + (hl * p.hannett) + rl * p.plate * 0.55f;
            float R = busR + (hr * p.hannett) + rr * p.plate * 0.55f;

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
