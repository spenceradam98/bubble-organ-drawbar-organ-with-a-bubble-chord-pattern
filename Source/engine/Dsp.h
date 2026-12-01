// Small scalar DSP helpers (no SIMD intrinsics, no -march flags).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace bo
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline float dbToGain (float db) { return db <= -47.9f ? 0.0f : std::pow (10.0f, db / 20.0f); }

inline uint64_t mix64 (uint64_t x)
{
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

struct Rng
{
    uint64_t s;
    explicit Rng (uint64_t seed = 1) : s (seed) {}
    uint64_t next() { s = mix64 (s); return s; }
    float uni() { return (float) ((next() >> 40) * (1.0 / 16777216.0)); }
    float bi() { return uni() * 2.0f - 1.0f; }
};

// One shared sine table (4096 points + guard) with linear interpolation.
// Phase is in cycles, any value; only the fractional part is used.
struct SineTable
{
    static constexpr int N = 4096;
    std::array<float, N + 1> t {};
    SineTable() { for (int i = 0; i <= N; ++i) t[(size_t) i] = (float) std::sin (kTwoPi * i / N); }
    float operator() (double cycles) const
    {
        const double f = cycles - std::floor (cycles);
        const double x = f * N;
        const int i = (int) x;
        const float fr = (float) (x - i);
        return t[(size_t) i] + fr * (t[(size_t) i + 1] - t[(size_t) i]);
    }
};
inline const SineTable& sine() { static const SineTable s; return s; }

// TPT state-variable filter (Simper): low-pass, band-pass and high-pass outputs.
struct Svf
{
    float g = 0, k = 1.4f, ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0;
    float lp = 0, bp = 0, hp = 0;
    void set (double fs, double hz, double q = 0.707)
    {
        hz = std::clamp (hz, 10.0, fs * 0.45);
        g = (float) std::tan (kPi * hz / fs);
        k = (float) (1.0 / q);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void reset() { ic1 = ic2 = lp = bp = hp = 0; }
    void tick (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
};

// One-pole low-pass, used for parameter smoothing and the tone control.
struct OnePole
{
    float a = 1, z = 0;
    void setTime (double fs, double seconds) { a = (float) (1.0 - std::exp (-1.0 / std::max (1.0, seconds * fs))); }
    void setHz (double fs, double hz) { a = (float) (1.0 - std::exp (-kTwoPi * std::min (hz, fs * 0.49) / fs)); }
    float tick (float x) { z += a * (x - z); return z; }
};

// Soft clip with a touch of asymmetry (even harmonics), unity gain for small signals.
inline float organDrive (float x, float drive)
{
    if (drive <= 0.0001f) return x;
    const float pre = 1.0f + drive * 7.0f;
    const float bias = 0.12f * drive;
    const float y = std::tanh (x * pre + bias) - std::tanh (bias);
    return y / std::tanh (pre) * (1.0f - 0.25f * drive);
}
} // namespace bo
