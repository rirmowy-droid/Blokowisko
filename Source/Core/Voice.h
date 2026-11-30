// Blokowisko - glos perkusyjny (synteza) i glos samplowy
#pragma once
#include "Dsp.h"
#include "Machines.h"
#include <memory>

namespace blok
{
struct SampleData
{
    std::vector<float> data; // mono
    double sr = 44100;
};

class DrumVoice
{
public:
    void prepare (float sampleRate) { fs = sampleRate; active = false; }

    void trigger (const VoiceDef& d, float vel, float tuneSemis, float decayMul, uint32_t seed)
    {
        def = d;
        amp = vel;
        const float tm = std::pow (2.0f, tuneSemis / 12.0f);
        tune = tm;
        dm = clampf (decayMul, 0.1f, 6.0f);
        t = 0; ph1 = ph2 = 0;
        for (auto& p : mph) p = 0;
        rng = Rng (seed * 2654435761u + 12345u);
        nf.reset(); nf2.reset(); mf.reset(); mf2.reset(); click.reset();

        auto k = [this] (float ms) { return ms > 0 ? std::exp (-4.6f / (ms * 0.001f * dm * fs)) : 0.0f; };
        kTone  = k (def.toneMs);
        kTone2 = k (def.toneMs * 0.7f);
        kNoise = k (def.noiseMs);
        kMetal = k (def.metalMs);
        kPitch = def.pitchMs > 0 ? std::exp (-1.0f / (def.pitchMs * 0.001f * fs)) : 0.0f;
        kSweep = std::exp (-1.0f / (0.12f * dm * fs));
        eTone = eTone2 = eNoise = eMetal = 1; ePitch = 1; eSweep = 1;
        eClick = 1; kClick = std::exp (-1.0f / (0.0012f * fs));

        const float nmax = std::max ({ def.toneMs, def.noiseMs, def.metalMs, 5.0f });
        lifeSamples = (int) (nmax * 0.0013f * dm * fs) + 64;

        if (def.noiseBp > 0) nf.set (def.noiseBp * tm, def.noiseQ, fs);
        else { nf.set (def.noiseHp * tm, 0.7f, fs); nf2.set (def.noiseLp, 0.7f, fs); }
        mf.set (def.metalBp * tm, 1.2f, fs);
        mf2.set (def.metalBp * tm * 0.7f, 0.7f, fs);
        click.set (2500, 0.7f, fs);

        if (def.metalScale <= 0.0f) { mfreq[0] = def.f1 * tm; mfreq[1] = def.f1 * 1.4815f * tm; nMetal = 2; }
        else
        {
            static const float base[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
            for (int i = 0; i < 6; ++i) mfreq[i] = base[i] * def.metalScale * tm;
            nMetal = 6;
        }
        driveK = 1.0f + def.drive * 5.0f;
        driveNorm = 1.0f / std::tanh (driveK);
        active = true;
    }

    void choke() { if (active) { kTone = kTone2 = kNoise = kMetal = std::exp (-4.6f / (0.006f * fs)); lifeSamples = std::min (lifeSamples, t + (int) (0.01f * fs)); } }

    bool isActive() const { return active; }

    inline float tick()
    {
        if (! active) return 0.0f;
        float out = 0;

        if (def.toneMs > 0)
        {
            const float f = def.f1 * tune * std::max (0.05f, 1.0f + def.pitchAmt * ePitch);
            ph1 += f / fs; ph1 -= std::floor (ph1);
            out += osc (ph1) * eTone;
            if (def.tone2Mix > 0)
            {
                const float f2 = def.f2 * tune * std::max (0.05f, 1.0f + def.pitchAmt * 0.5f * ePitch);
                ph2 += f2 / fs; ph2 -= std::floor (ph2);
                out += std::sin (2 * kPi * ph2) * eTone2 * def.tone2Mix;
            }
        }

        if (def.noiseMix > 0)
        {
            const float n = rng.next();
            float y;
            if (def.noiseBp > 0)
            {
                if (def.noiseSweep != 0 && (t & 15) == 0)
                    nf.set (def.noiseBp * tune * std::max (0.2f, 1.0f + def.noiseSweep * (eSweep * 2 - 1)), def.noiseQ, fs);
                nf.tick (n); y = nf.bp * 2.0f;
            }
            else
            {
                if (def.noiseSweep != 0 && (t & 15) == 0)
                    nf.set (def.noiseHp * tune * std::max (0.2f, 1.0f + def.noiseSweep * eSweep), 0.7f, fs);
                nf.tick (n); nf2.tick (nf.hp); y = nf2.lp;
            }
            float env = eNoise;
            if (def.clapBursts > 0)
            {
                const float ms = (float) t * 1000.0f / fs;
                const float gap = 9.0f;
                const float burstEnd = gap * (float) def.clapBursts;
                if (ms < burstEnd)
                {
                    const float local = std::fmod (ms, gap);
                    env = std::exp (-local / 2.2f);
                }
                else env = eNoise * 0.85f;
            }
            out += y * env * def.noiseMix;
        }

        if (def.metalMix > 0)
        {
            float m = 0;
            for (int i = 0; i < nMetal; ++i)
            {
                const float dt = mfreq[i] / fs;
                mph[i] += dt; mph[i] -= std::floor (mph[i]);
                m += squareBlep (mph[i], dt);
            }
            m *= 1.0f / (float) nMetal;
            mf.tick (m); mf2.tick (mf.bp);
            const float y = (nMetal == 2) ? mf2.lp * 3.0f : mf2.hp * 3.0f; // dzwonek: srodek, hi-hat: gora
            out += y * eMetal * def.metalMix;
        }

        if (def.clickMix > 0)
        {
            click.tick (rng.next());
            out += click.hp * eClick * def.clickMix * 2.0f;
        }

        if (def.drive > 0) out = std::tanh (out * driveK) * driveNorm;

        eTone *= kTone; eTone2 *= kTone2; eNoise *= kNoise; eMetal *= kMetal;
        ePitch *= kPitch; eSweep *= kSweep; eClick *= kClick;
        if (++t > lifeSamples) active = false;
        return out * amp * def.gain;
    }

private:
    static inline float blep (float t, float dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
    static inline float squareBlep (float ph, float dt) // prostokat bez aliasingu (PolyBLEP)
    {
        float y = ph < 0.5f ? 1.0f : -1.0f;
        y += blep (ph, dt);
        float p2 = ph + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;
        y -= blep (p2, dt);
        return y;
    }
    inline float osc (float p) const
    {
        switch (def.shape)
        {
            case 1: return 1.0f - 4.0f * std::fabs (p - 0.5f);                 // trojkat
            case 2: return std::tanh (std::sin (2 * kPi * p) * 4.0f) * 0.8f;   // zjedzony prostokat
            default: return std::sin (2 * kPi * p);
        }
    }

    VoiceDef def;
    float fs = 44100, amp = 1, tune = 1, dm = 1;
    float ph1 = 0, ph2 = 0, mph[6] {}, mfreq[6] {};
    int nMetal = 6;
    float eTone = 0, eTone2 = 0, eNoise = 0, eMetal = 0, ePitch = 0, eSweep = 0, eClick = 0;
    float kTone = 0, kTone2 = 0, kNoise = 0, kMetal = 0, kPitch = 0, kSweep = 0, kClick = 0;
    float driveK = 1, driveNorm = 1;
    int t = 0, lifeSamples = 0;
    bool active = false;
    Rng rng;
    Svf nf, nf2, mf, mf2, click;
};

class SampleVoice
{
public:
    void prepare (float sampleRate) { fs = sampleRate; active = false; }
    void trigger (const SampleData* s, float vel, float tuneSemis, float decayMul)
    {
        smp = s;
        if (smp == nullptr || smp->data.empty()) { active = false; return; }
        pos = 0;
        inc = (smp->sr / fs) * std::pow (2.0, tuneSemis / 12.0);
        amp = vel;
        // dekej: przy 1.0 sampel gra w calosci, krocej = wyciszanie
        const float dmc = clampf (decayMul, 0.1f, 6.0f);
        const double lenSec = (double) smp->data.size() / smp->sr;
        fadeK = dmc >= 0.99f ? 1.0f : std::exp (-4.6f / (float) (lenSec * dmc * fs));
        env = 1;
        active = true;
    }
    void choke() { if (active) fadeK = std::min (fadeK, std::exp (-4.6f / (0.006f * fs))); }
    bool isActive() const { return active; }
    inline float tick()
    {
        if (! active) return 0.0f;
        const size_t n = smp->data.size();
        const size_t i0 = (size_t) pos;
        if (i0 + 1 >= n || env < 1.0e-4f) { active = false; return 0.0f; }
        const float f = (float) (pos - (double) i0);
        const float y = smp->data[i0] + f * (smp->data[i0 + 1] - smp->data[i0]);
        pos += inc;
        env *= fadeK;
        return y * env * amp;
    }
private:
    const SampleData* smp = nullptr;
    double pos = 0, inc = 1;
    float fs = 44100, amp = 1, env = 1, fadeK = 1;
    bool active = false;
};
} // namespace blok
