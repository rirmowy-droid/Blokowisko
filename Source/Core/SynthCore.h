// Blokowisko Synth - polifoniczny syntezator subtraktywny z FM (bez JUCE)
#pragma once
#include "Dsp.h"
#include "FxCore.h"
#include <array>

namespace bsynth
{
using namespace blok;

struct SynthParams
{
    int waveA = 0, waveB = 0;          // 0 pila, 1 prostokat, 2 trojkat, 3 sinus
    float pw = 0.5f;
    int octB = 0;
    float detune = 8, mixB = 0.5f, sub = 0, noise = 0, fm = 0;
    int filterType = 0;                // 0 drabinka 24 dB, 1 Polivoks 12 dB, 2 SVF 12 dB
    float cutoff = 2000, reso = 0.2f, fenv = 0.3f, drive = 0.1f, keytrack = 0.5f;
    float fA = 0.005f, fD = 0.4f, fS = 0.3f, fR = 0.4f;
    float aA = 0.005f, aD = 0.3f, aS = 0.8f, aR = 0.4f;
    float lfoRate = 4, lfoPitch = 0, lfoPwm = 0, lfoCutoff = 0;
    bool mono = false;
    float glide = 0;                   // ms
    int ens = 0;                       // 0 wyl, 1 chorus, 2 ensemble
    float ensMix = 0.5f;
    int echoSync = 2;                  // 0 1/8, 1 1/8., 2 1/4, 3 1/4., 4 1/2
    float echoFb = 0.3f, echoMix = 0;
    int room = 0;                      // 0 wyl, 1 plyta, 2 katedra
    float roomMix = 0.2f, tape = 0.1f, volume = 0.7f;
    int console = 0; float consDrive = 0.3f; // stol: 0 czysto, 1 Helios, 2 Neve 1073, 3 SSL 4000E, 4 stol z PRL
    int tapeType = 0;                  // 0 2", 1 szpulowiec, 2 kaseta, 3 kopia z kopii
    int era = 0;                       // 0 bez, 1 old school, 2 modern ciemny
};

inline float echoBeats (int s) { static const float b[5] = { 0.5f, 0.75f, 1.0f, 1.5f, 2.0f }; return b[std::clamp (s, 0, 4)]; }

// ---------------------------------------------------------------- obwiednia ADSR (wykladnicza)
struct Adsr
{
    enum Stage { Off, A, D, S, R } st = Off;
    float v = 0, fs = 44100, a = 0.01f, d = 0.2f, s = 0.7f, r = 0.3f;
    void on() { st = A; }
    void off() { if (st != Off) st = R; }
    void kill() { st = Off; v = 0; }
    inline float tick()
    {
        switch (st)
        {
            case A: v += (1.2f - v) * (1.0f - std::exp (-1.0f / (std::max (a, 0.0005f) * fs))); if (v >= 1) { v = 1; st = D; } break;
            case D: v += (s - v) * (1.0f - std::exp (-1.0f / (std::max (d, 0.001f) * fs * 0.3f))); if (std::fabs (v - s) < 1e-4f) st = S; break;
            case S: v = s; break;
            case R: v += (0 - v) * (1.0f - std::exp (-1.0f / (std::max (r, 0.001f) * fs * 0.3f))); if (v < 1e-5f) { v = 0; st = Off; } break;
            default: break;
        }
        return v;
    }
};

// ---------------------------------------------------------------- glos
class Voice
{
public:
    int note = -1;
    unsigned age = 0;
    bool active() const { return amp.st != Adsr::Off; }
    bool held = false;

    void prepare (float sr) { fs = sr; amp.fs = fenvA.fs = sr; }

    void start (int n, float vel, const SynthParams& p, bool legato, float glideFrom)
    {
        note = n; velocity = vel; held = true;
        targetPitch = (float) n;
        if (! legato || p.glide <= 0.5f || glideFrom < 0) curPitch = (float) n;
        else curPitch = glideFrom;
        if (! legato) { if (! active()) { ph1 = ph2 = phs = 0; s1 = s2 = s3 = s4 = 0; svf.reset(); } amp.on(); fenvA.on(); }
        else if (amp.st == Adsr::R || amp.st == Adsr::Off) { amp.on(); fenvA.on(); }
    }
    void release() { held = false; amp.off(); fenvA.off(); }
    void kill() { amp.kill(); fenvA.kill(); note = -1; }
    float pitch() const { return curPitch; }

    inline float tick (const SynthParams& p, float lfo, float glideK)
    {
        amp.a = p.aA; amp.d = p.aD; amp.s = p.aS; amp.r = p.aR;
        fenvA.a = p.fA; fenvA.d = p.fD; fenvA.s = p.fS; fenvA.r = p.fR;
        curPitch += (targetPitch - curPitch) * glideK;
        const float ae = amp.tick(), fe = fenvA.tick();
        if (amp.st == Adsr::Off) return 0.0f;

        const float pitch = curPitch + lfo * p.lfoPitch * 0.5f;              // +-0.5 polton przy 100%
        const float fA = 440.0f * std::pow (2.0f, (pitch - 69.0f) / 12.0f);
        const float fB = fA * std::pow (2.0f, (float) p.octB + p.detune / 1200.0f);
        const float dtA = fA / fs, dtB = fB / fs;
        const float pw = clampf (p.pw + lfo * p.lfoPwm * 0.4f, 0.05f, 0.95f);

        ph2 += dtB; ph2 -= std::floor (ph2);
        const float b = osc (p.waveB, ph2, dtB, pw);
        float pa = ph1;
        if (p.fm > 0) { pa += p.fm * 1.5f * b * (0.25f + 0.75f * fe); pa -= std::floor (pa); }
        ph1 += dtA; ph1 -= std::floor (ph1);
        const float a = p.fm > 0 ? osc (p.waveA, pa, dtA, pw) : osc (p.waveA, ph1, dtA, pw);
        phs += dtA * 0.5f; phs -= std::floor (phs);
        const float subOsc = phs < 0.5f ? 1.0f : -1.0f;

        float x = a * (p.fm > 0 ? 1.0f : (1.0f - 0.5f * p.mixB)) + (p.fm > 0 ? 0.0f : b * p.mixB) + subOsc * p.sub * 0.7f + rng.next() * p.noise * 0.5f;

        // filtr
        const float kt = std::pow (2.0f, (pitch - 60.0f) / 12.0f * p.keytrack);
        float fc = p.cutoff * kt * std::pow (2.0f, (p.fenv * fe * (0.6f + 0.4f * velocity)) * 6.0f + lfo * p.lfoCutoff * 2.0f);
        fc = clampf (fc, 20.0f, fs * 0.45f);
        x = filter (p, x * (1.0f + p.drive * 3.0f), fc) / (1.0f + p.drive * 1.5f);
        return x * ae * (0.35f + 0.65f * velocity);
    }

private:
    static inline float blep (float t, float dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
    static inline float osc (int w, float ph, float dt, float pw)
    {
        switch (w)
        {
            case 0: return (2.0f * ph - 1.0f) - blep (ph, dt);
            case 1: { float y = ph < pw ? 1.0f : -1.0f; y += blep (ph, dt); float p2 = ph - pw; if (p2 < 0) p2 += 1; y -= blep (p2, dt); return y; }
            case 2: return 1.0f - 4.0f * std::fabs (ph - 0.5f);
            default: return std::sin (2 * kPi * ph);
        }
    }
    inline float filter (const SynthParams& p, float x, float fc)
    {
        if (p.filterType == 0) // drabinka 24 dB (Moog / Transcendent)
        {
            const float g = 1.0f - std::exp (-2.0f * kPi * fc / fs);
            const float k = p.reso * 3.9f;
            const float in = std::tanh (x - k * s4);
            s1 += g * (in - s1); s2 += g * (s1 - s2); s3 += g * (s2 - s3); s4 += g * (s3 - s4);
            return s4 * (1.0f + p.reso * 0.8f);
        }
        svf.set (fc, 0.5f + p.reso * (p.filterType == 1 ? 9.0f : 6.0f), fs);
        if (p.filterType == 1) // Polivoks: przesterowany, ostry
        {
            svf.tick (std::tanh (x * 1.5f));
            return std::tanh (svf.lp * 1.6f) * 0.9f;
        }
        svf.tick (x);
        return svf.lp;
    }

    float fs = 44100, velocity = 1, curPitch = 60, targetPitch = 60;
    float ph1 = 0, ph2 = 0, phs = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0;
    Adsr amp, fenvA;
    Svf svf;
    Rng rng { 77 };
};

// ---------------------------------------------------------------- silnik
class Engine
{
public:
    SynthParams p;
    static constexpr int kVoices = 8;

    void prepare (float sr)
    {
        fs = sr;
        for (auto& v : voices) { v.prepare (fs); v.kill(); }
        chL.init ((int) (0.05f * fs)); chR.init ((int) (0.05f * fs));
        echo.init ((int) (2.5f * fs));
        room.prepare (fs);
        echoLp.setLP (3500, fs); echoHp.setLP (150, fs);
        tapeL.setLP (16000, fs); tapeR.setLP (16000, fs);
        chr.prepare (fs); bbdL.lowpass (7000, 0.7f, fs); bbdR.lowpass (7000, 0.7f, fs);
        dcL.setLP (10, fs); dcR.setLP (10, fs);
        lastRoom = -1;
        monoStack.reserve (128);
        protK = 1.0f - std::exp (-1.0f / (0.3f * fs)); protRise = 1.0f / (0.5f * fs); protGain = 1; ms2 = 0;
    }

    void noteOn (int n, float vel)
    {
        if (p.mono)
        {
            monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), n), monoStack.end());
            monoStack.push_back (n);
            auto& v = voices[0];
            const bool legato = v.active() && v.held;
            v.start (n, vel, p, legato, v.active() ? v.pitch() : -1.0f);
            return;
        }
        Voice* pick = nullptr;
        for (auto& v : voices) if (v.note == n && v.active()) { pick = &v; break; }
        if (! pick) for (auto& v : voices) if (! v.active()) { pick = &v; break; }
        if (! pick) { pick = &voices[0]; for (auto& v : voices) if (v.age < pick->age) pick = &v; }
        pick->age = ++ageCounter;
        pick->start (n, vel, p, false, -1);
    }

    void noteOff (int n)
    {
        if (p.mono)
        {
            monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), n), monoStack.end());
            auto& v = voices[0];
            if (v.note != n) return;
            if (! monoStack.empty()) v.start (monoStack.back(), 0.8f, p, true, v.pitch());
            else v.release();
            return;
        }
        for (auto& v : voices) if (v.note == n && v.held) v.release();
    }

    void allOff() { monoStack.clear(); for (auto& v : voices) v.release(); }
    void panic() { monoStack.clear(); for (auto& v : voices) v.kill(); }

    // renderuje n probek (zdarzenia nut obsluguje wywolujacy miedzy kawalkami)
    void render (float* L, float* R, int n, double bpm)
    {
        if (p.room != lastRoom) { room.update (p.room == 1 ? 2 : (p.room == 2 ? 3 : 0), p.room == 2 ? 0.7f : 0.5f); lastRoom = p.room; }
        const float glideK = p.glide > 0.5f ? 1.0f - std::exp (-1.0f / (p.glide * 0.001f * fs * 0.3f)) : 1.0f;
        const float echoT = clampf ((float) (echoBeats (p.echoSync) * 60.0 / std::max (40.0, bpm)) * fs, 0.03f * fs, 2.4f * fs);
        { CharParams cp; cp.console = p.console; cp.consDrive = p.consDrive; cp.tapeType = p.tapeType; cp.tape = p.tape; cp.era = p.era; chr.update (cp); }
        const float ms = 0.001f * fs;
        const int nv = p.mono ? 1 : kVoices;

        for (int i = 0; i < n; ++i)
        {
            lfoPh += p.lfoRate / fs; if (lfoPh >= 1) lfoPh -= 1;
            const float lfo = std::sin (2 * kPi * lfoPh);
            float x = 0;
            for (int k = 0; k < nv; ++k) x += voices[(size_t) k].tick (p, lfo, glideK);
            x *= 0.35f;
            float l = x, r = x;

            // chorus / ensemble
            if (p.ens > 0 && p.ensMix > 0.001f)
            {
                chL.push (x); chR.push (x);
                ensPh += (p.ens == 1 ? 0.4f : (p.ens == 3 ? 0.6f : 0.6f)) / fs; if (ensPh >= 1) ensPh -= 1;
                float wl = 0, wr = 0;
                if (p.ens == 1 || p.ens == 3)
                {
                    // chorus Juno-60 (MN3009): tryb I ok. 0,4 Hz, tryb II ok. 0,6 Hz i glebiej; LFO trojkatne, kanaly w przeciwfazie
                    const float tri = 4.0f * std::fabs (ensPh - 0.5f) - 1.0f, dev = p.ens == 1 ? 1.4f : 2.0f;
                    wl = bbdL.tick (std::tanh (1.3f * chL.read ((3.5f + dev * tri) * ms)) / 1.3f);
                    wr = bbdR.tick (std::tanh (1.3f * chR.read ((3.5f - dev * tri) * ms)) / 1.3f);
                }
                else
                {
                    vibPh += 6.0f / fs; if (vibPh >= 1) vibPh -= 1;
                    const float v = 0.25f * std::sin (2 * kPi * vibPh);
                    for (int k = 0; k < 3; ++k)
                    {
                        const float ph = 2 * kPi * (ensPh + (float) k / 3.0f);
                        wl += chL.read ((10.0f + 3.0f * std::sin (ph) + v) * ms);
                        wr += chR.read ((10.0f + 3.0f * std::cos (ph) + v) * ms);
                    }
                    wl *= 0.4f; wr *= 0.4f;
                }
                l = x * (1 - 0.5f * p.ensMix) + wl * p.ensMix;
                r = x * (1 - 0.5f * p.ensMix) + wr * p.ensMix;
            }

            // echo tasmowe
            if (p.echoMix > 0.001f)
            {
                wowPh += 0.5f / fs; if (wowPh >= 1) wowPh -= 1;
                const float d = echoT + 0.002f * fs * std::sin (2 * kPi * wowPh) * p.tape;
                const float y = echo.read (d);
                echo.push (0.5f * (l + r) + std::tanh (echoHp.hp (echoLp.lp (y)) * p.echoFb * 1.1f));
                l += y * p.echoMix; r += echo.read (d * 1.012f) * p.echoMix;
            }

            if (p.room > 0 && p.roomMix > 0.001f)
            {
                float rl, rr; room.tick (l, r, rl, rr);
                l += rl * p.roomMix * 0.6f; r += rr * p.roomMix * 0.6f;
            }
            chr.tick (l, r); // stol, tasma i pasmo epoki
            l = dcL.hp (l) * p.volume; r = dcR.hp (r) * p.volume;
            if (! std::isfinite (l) || ! std::isfinite (r)) { panic(); chL.clear(); chR.clear(); echo.clear(); room.clear(); l = r = 0; }
            // ochrona uszu: jesli wyjscie przez ~0,3 s stoi przy pelnej skali, wycisz i zresetuj
            ms2 += (0.5f * (l * l + r * r) - ms2) * protK;
            if (ms2 > 0.64f) { panic(); chL.clear(); chR.clear(); echo.clear(); room.clear(); ms2 = 0; protGain = 0; ++protTrips; }
            protGain = std::min (1.0f, protGain + protRise);
            l *= protGain; r *= protGain;
            L[i] = 0.97f * std::tanh (l / 0.97f);
            R[i] = 0.97f * std::tanh (r / 0.97f);
        }
    }
    unsigned protTrips = 0;

private:
    float fs = 44100, lfoPh = 0, ensPh = 0, vibPh = 0, wowPh = 0, ms2 = 0, protK = 0.0001f, protRise = 0.0001f, protGain = 1;
    std::array<Voice, kVoices> voices;
    std::vector<int> monoStack;
    unsigned ageCounter = 0;
    DelayLine chL, chR, echo;
    Character chr;
    Biquad bbdL, bbdR;
    blokfx::Room room;
    int lastRoom = -1;
    OnePole echoLp, echoHp, tapeL, tapeR, dcL, dcR;
};
} // namespace bsynth
