#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace pv
{
constexpr float kPi = 3.14159265358979f;

//==============================================================================
// RBJ biquad, transposed direct form II
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }

    inline float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void copyCoefs (const Biquad& o) { b0 = o.b0; b1 = o.b1; b2 = o.b2; a1 = o.a1; a2 = o.a2; }

    void setNormalised (float B0, float B1, float B2, float A0, float A1, float A2)
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    void bandpass (double sr, float f, float q)
    {
        f = std::min (f, (float) sr * 0.45f);
        const float w = 2.0f * kPi * f / (float) sr, c = std::cos (w), alpha = std::sin (w) / (2.0f * q);
        setNormalised (alpha, 0, -alpha, 1 + alpha, -2 * c, 1 - alpha);
    }

    void lowpass (double sr, float f, float q = 0.7071f)
    {
        f = std::min (f, (float) sr * 0.45f);
        const float w = 2.0f * kPi * f / (float) sr, c = std::cos (w), alpha = std::sin (w) / (2.0f * q);
        setNormalised ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }

    void highpass (double sr, float f, float q = 0.7071f)
    {
        f = std::min (f, (float) sr * 0.45f);
        const float w = 2.0f * kPi * f / (float) sr, c = std::cos (w), alpha = std::sin (w) / (2.0f * q);
        setNormalised ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }

    void peak (double sr, float f, float q, float gainDb)
    {
        f = std::min (f, (float) sr * 0.45f);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w = 2.0f * kPi * f / (float) sr, c = std::cos (w), alpha = std::sin (w) / (2.0f * q);
        setNormalised (1 + alpha * A, -2 * c, 1 - alpha * A, 1 + alpha / A, -2 * c, 1 - alpha / A);
    }

    void highShelf (double sr, float f, float gainDb)
    {
        f = std::min (f, (float) sr * 0.45f);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w = 2.0f * kPi * f / (float) sr, c = std::cos (w), s = std::sin (w);
        const float alpha = s / 2.0f * std::sqrt (2.0f);
        const float sq = 2.0f * std::sqrt (A) * alpha;
        setNormalised (A * ((A + 1) + (A - 1) * c + sq),
                       -2 * A * ((A - 1) + (A + 1) * c),
                       A * ((A + 1) + (A - 1) * c - sq),
                       (A + 1) - (A - 1) * c + sq,
                       2 * ((A - 1) - (A + 1) * c),
                       (A + 1) - (A - 1) * c - sq);
    }

    void lowShelf (double sr, float f, float gainDb)
    {
        f = std::min (f, (float) sr * 0.45f);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w = 2.0f * kPi * f / (float) sr, c = std::cos (w), s = std::sin (w);
        const float alpha = s / 2.0f * std::sqrt (2.0f);
        const float sq = 2.0f * std::sqrt (A) * alpha;
        setNormalised (A * ((A + 1) - (A - 1) * c + sq),
                       2 * A * ((A - 1) - (A + 1) * c),
                       A * ((A + 1) - (A - 1) * c - sq),
                       (A + 1) + (A - 1) * c + sq,
                       -2 * ((A - 1) + (A + 1) * c),
                       (A + 1) + (A - 1) * c - sq);
    }
};

//==============================================================================
// Cheap white noise (xorshift)
struct Noise
{
    uint32_t state = 0x12345678u;
    void seed (uint32_t s) { state = s ? s : 0x9e3779b9u; }
    inline float next()
    {
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        return (float) (int32_t) state * (1.0f / 2147483648.0f);
    }
};

//==============================================================================
inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

inline float softClip (float x) { return std::tanh (x); }

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

inline float midiToHz (float note) { return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f); }

} // namespace pv
