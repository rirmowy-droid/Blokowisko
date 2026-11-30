// Blokowisko - podstawowe klocki DSP (bez zaleznosci od JUCE)
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace blok
{
constexpr float kPi = 3.14159265358979f;

inline float clampf (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    explicit Rng (uint32_t seed = 0x9E3779B9u) : s (seed ? seed : 1u) {}
    inline float next() // -1..1
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) ((int32_t) s) * (1.0f / 2147483648.0f);
    }
};

// Filtr TPT SVF (Zavalishin / Cytomic)
struct Svf
{
    float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    float lp = 0, bp = 0, hp = 0;
    void set (float fc, float q, float fs)
    {
        fc = clampf (fc, 10.0f, fs * 0.45f);
        g = std::tan (kPi * fc / fs);
        k = 1.0f / std::max (q, 0.05f);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() { ic1 = ic2 = 0; }
    inline void tick (float x)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

struct OnePole
{
    float a = 0, z = 0;
    void setLP (float fc, float fs) { a = std::exp (-2.0f * kPi * clampf (fc, 5.0f, fs * 0.49f) / fs); }
    inline float lp (float x) { z = x + a * (z - x); return z; }
    inline float hp (float x) { return x - lp (x); }
};

// Linia opozniajaca z interpolacja liniowa
struct DelayLine
{
    std::vector<float> buf;
    int w = 0;
    void init (int maxSamples) { buf.assign ((size_t) std::max (maxSamples, 4), 0.0f); w = 0; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    inline void push (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
    inline float read (float delaySamples) const
    {
        const int n = (int) buf.size();
        delaySamples = clampf (delaySamples, 1.0f, (float) (n - 2));
        float rp = (float) w - delaySamples;
        while (rp < 0) rp += (float) n;
        const int i0 = (int) rp;
        const int i1 = (i0 + 1) % n;
        const float f = rp - (float) i0;
        return buf[(size_t) i0] + f * (buf[(size_t) i1] - buf[(size_t) i0]);
    }
};

inline float softClip (float x) { return std::tanh (x); }
} // namespace blok
