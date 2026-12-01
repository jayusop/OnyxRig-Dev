// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
// Shared DSP building blocks: filters, smoothers, delay lines, LFOs, waveshapers.
#pragma once

#include <cmath>
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>

namespace onyx::dsp
{
constexpr float kPi    = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

inline float dbToGain (float db) noexcept   { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g) noexcept    { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
/** float comparison that is explicit about intent (avoids -Wfloat-equal) */
inline bool differs (double a, double b) noexcept { return std::abs (a - b) > 1.0e-9; }
inline float clampf (float x, float lo, float hi) noexcept { return std::min (hi, std::max (lo, x)); }
inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }
/** maps 0..1 onto lo..hi exponentially (for frequencies / times) */
inline float expMap (float t, float lo, float hi) noexcept { return lo * std::pow (hi / lo, clampf (t, 0.0f, 1.0f)); }

/** one-pole coefficient for a time constant in seconds */
inline float tauCoef (float seconds, float sr) noexcept
{
    return seconds <= 0.0f ? 1.0f : 1.0f - std::exp (-1.0f / (seconds * sr));
}

//==============================================================================
/** linear-in-time one-pole smoother, updated once per sample or per sub-block */
struct Smoother
{
    float value = 0.0f, target = 0.0f, coef = 1.0f;
    void setTime (float seconds, float sr) noexcept   { coef = tauCoef (seconds, sr); }
    void reset (float v) noexcept                     { value = target = v; }
    float next() noexcept                             { value += (target - value) * coef; return value; }
};

//==============================================================================
/** RBJ biquad, transposed direct form II, coefficient designs included */
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0; }

    inline float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void processBlock (float* d, int n) noexcept { for (int i = 0; i < n; ++i) d[i] = process (d[i]); }

    void setNormalised (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
        a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }

    void setBypass() noexcept { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    void lowPass (double sr, double f, double q) noexcept
    {
        f = std::min (f, sr * 0.49);
        const double w = 2.0 * M_PI * f / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNormalised ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highPass (double sr, double f, double q) noexcept
    {
        f = std::min (f, sr * 0.49);
        const double w = 2.0 * M_PI * f / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNormalised ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandPass (double sr, double f, double q) noexcept   // 0 dB peak gain
    {
        f = std::min (f, sr * 0.49);
        const double w = 2.0 * M_PI * f / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNormalised (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void peak (double sr, double f, double q, double db) noexcept
    {
        f = std::min (f, sr * 0.49);
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * M_PI * f / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNormalised (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double sr, double f, double q, double db) noexcept
    {
        f = std::min (f, sr * 0.49);
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * M_PI * f / sr, c = std::cos (w), s = std::sin (w);
        const double al = s / (2.0 * q), sq = 2.0 * std::sqrt (A) * al;
        setNormalised (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                       (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void highShelf (double sr, double f, double q, double db) noexcept
    {
        f = std::min (f, sr * 0.49);
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * M_PI * f / sr, c = std::cos (w), s = std::sin (w);
        const double al = s / (2.0 * q), sq = 2.0 * std::sqrt (A) * al;
        setNormalised (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                       (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }
};

//==============================================================================
/** first-order filters (bilinear) */
struct OnePole
{
    float b0 = 1, b1 = 0, a1 = 0, z = 0;
    void reset() noexcept { z = 0; }
    inline float process (float x) noexcept { const float y = b0 * x + z; z = b1 * x - a1 * y; return y; }
    void lowPass (double sr, double f) noexcept
    {
        const double k = std::tan (M_PI * std::min (f, sr * 0.49) / sr);
        b0 = b1 = (float) (k / (1 + k)); a1 = (float) ((k - 1) / (k + 1));
    }
    void highPass (double sr, double f) noexcept
    {
        const double k = std::tan (M_PI * std::min (f, sr * 0.49) / sr);
        b0 = (float) (1 / (1 + k)); b1 = -b0; a1 = (float) ((k - 1) / (k + 1));
    }
    /** first-order shelf: gain at DC = 1, gain at Nyquist side = hiGain (corner f) */
    void highShelf (double sr, double f, double hiGain) noexcept
    {
        const double k = std::tan (M_PI * std::min (f, sr * 0.49) / sr);
        // H(s) = (g s + w) / (s + w)  ->  bilinear
        const double g = hiGain;
        const double B0 = g + k, B1 = k - g, A0 = 1 + k, A1 = k - 1;
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); a1 = (float) (A1 / A0);
    }
    void lowShelf (double sr, double f, double loGain) noexcept
    {
        const double k = std::tan (M_PI * std::min (f, sr * 0.49) / sr);
        // H(s) = (s + g w) / (s + w)
        const double g = loGain;
        const double B0 = 1 + g * k, B1 = g * k - 1, A0 = 1 + k, A1 = k - 1;
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); a1 = (float) (A1 / A0);
    }
    /** first-order allpass with coefficient a */
    void allPassCoef (float a) noexcept { b0 = a; b1 = 1.0f; a1 = a; }
};

/** DC blocker (~10 Hz) */
struct DcBlocker
{
    float x1 = 0, y1 = 0, r = 0.9995f;
    void prepare (double sr) noexcept { r = (float) std::exp (-2.0 * M_PI * 10.0 / sr); }
    void reset() noexcept { x1 = y1 = 0; }
    inline float process (float x) noexcept { const float y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
};

//==============================================================================
/** Topology-preserving state-variable filter (Zavalishin); stable under fast modulation */
struct Svf
{
    float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    float lp = 0, bp = 0, hp = 0;
    void reset() noexcept { ic1 = ic2 = 0; }
    void set (float sr, float f, float q) noexcept
    {
        g = std::tan (kPi * std::min (f, sr * 0.48f) / sr);
        k = 1.0f / std::max (q, 0.05f);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    inline void process (float x) noexcept
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

//==============================================================================
/** circular delay line with cubic (Hermite) fractional read */
struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;

    void prepare (int maxSamples)
    {
        int size = 1;
        while (size < maxSamples + 4) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1; w = 0;
    }
    void reset() noexcept { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
    int size() const noexcept { return mask + 1; }

    inline void push (float x) noexcept { buf[(size_t) w] = x; w = (w + 1) & mask; }
    /** sample written d samples ago (d >= 1 means previous pushes) */
    inline float tap (int d) const noexcept { return buf[(size_t) ((w - d) & mask)]; }

    inline float read (float d) const noexcept
    {
        d = std::max (d, 1.0f);
        const int di = (int) d;
        const float f = d - (float) di;
        const float xm1 = tap (di - 1), x0 = tap (di), x1 = tap (di + 1), x2 = tap (di + 2);
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    inline float readLinear (float d) const noexcept
    {
        d = std::max (d, 1.0f);
        const int di = (int) d; const float f = d - (float) di;
        return tap (di) + f * (tap (di + 1) - tap (di));
    }
};

//==============================================================================
struct Lfo
{
    float phase = 0, inc = 0;
    void setRate (float hz, float sr) noexcept { inc = hz / sr; }
    inline float advance() noexcept { phase += inc; if (phase >= 1.0f) phase -= 1.0f; return phase; }
    static inline float sine (float p) noexcept { return std::sin (kTwoPi * p); }
    static inline float tri (float p) noexcept  { return 4.0f * std::abs (p - std::floor (p + 0.5f)) - 1.0f; }
};

/** oversampling stages (factor 2^n) that bring the internal rate to ~350-400 kHz */
inline int oversamplingStagesFor (double sampleRate) noexcept
{
    return sampleRate <= 50000.0 ? 3 : (sampleRate <= 100000.0 ? 2 : 1);
}

/** cheap deterministic noise */
struct Rng
{
    uint32_t s = 0x12345678u;
    inline float next() noexcept { s = s * 1664525u + 1013904223u; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
};

//==============================================================================
// Waveshapers
/** smooth saturator with adjustable knee: x / (1 + |x|^n)^(1/n) */
inline float softClipN (float x, float n) noexcept
{
    return x / std::pow (1.0f + std::pow (std::abs (x), n), 1.0f / n);
}
inline float fastTanh (float x) noexcept
{
    x = clampf (x, -4.97f, 4.97f);
    const float x2 = x * x;
    const float a = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
    const float b = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f));
    return a / b;
}

} // namespace onyx::dsp
