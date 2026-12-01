// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Tuner.h"

namespace onyx::dsp
{
void Tuner::prepare (double sampleRate)
{
    sr = sampleRate;
    decim = std::max (1, (int) std::round (sr / 12000.0));
    dsr = sr / decim;
    aa1.lowPass (sr, dsr * 0.42, 0.54);
    aa2.lowPass (sr, dsr * 0.42, 1.31);
    phase = 0;
}

void Tuner::push (const float* x, int n) noexcept
{
    int w = writePos.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        const float v = aa2.process (aa1.process (x[i]));
        if (++phase >= decim)
        {
            phase = 0;
            ring[(size_t) w] = v;
            w = (w + 1) & (kRing - 1);
        }
    }
    writePos.store (w, std::memory_order_release);
}

const char* Tuner::noteName (int midi)
{
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names[((midi % 12) + 12) % 12];
}

Tuner::Reading Tuner::analyse (float a4)
{
    Reading r;
    const int w = writePos.load (std::memory_order_acquire);
    float peak = 0;
    for (int i = 0; i < kWindow; ++i)
    {
        win[(size_t) i] = ring[(size_t) ((w - kWindow + i) & (kRing - 1))];
        peak = std::max (peak, std::abs (win[(size_t) i]));
    }
    r.level = peak;
    if (peak < 0.003f) return r;

    // YIN: cumulative mean normalised difference function
    const int maxTau = kWindow / 2;
    const int minTau = std::max (2, (int) (dsr / 1400.0));
    diff[0] = 1.0f;
    float running = 0;
    for (int tau = 1; tau < maxTau; ++tau)
    {
        float s = 0;
        for (int j = 0; j < maxTau; ++j)
        {
            const float d = win[(size_t) j] - win[(size_t) (j + tau)];
            s += d * d;
        }
        running += s;
        diff[(size_t) tau] = running > 0 ? s * (float) tau / running : 1.0f;
    }
    int best = -1;
    for (int tau = minTau; tau < maxTau - 1; ++tau)
    {
        if (diff[(size_t) tau] < 0.15f)
        {
            while (tau + 1 < maxTau - 1 && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
            best = tau;
            break;
        }
    }
    if (best < 0) return r;
    // parabolic interpolation
    const float y0 = diff[(size_t) best - 1], y1 = diff[(size_t) best], y2 = diff[(size_t) best + 1];
    const float denom = y0 - 2 * y1 + y2;
    const float t = (float) best + (std::abs (denom) > 1e-9f ? 0.5f * (y0 - y2) / denom : 0.0f);
    const float hz = (float) dsr / t;
    if (hz < 25.0f || hz > 1400.0f) return r;
    const float midi = 69.0f + 12.0f * std::log2 (hz / a4);
    r.note = (int) std::round (midi);
    const float cents = (midi - (float) r.note) * 100.0f;
    // light smoothing for a steady needle; snap on a new note or a large jump
    if (r.note != lastNote || std::abs (cents - smoothedCents) > 6.0f) smoothedCents = cents;
    else smoothedCents += (cents - smoothedCents) * 0.5f;
    lastNote = r.note;
    r.cents = smoothedCents;
    r.hz = hz;
    r.valid = true;
    return r;
}
} // namespace onyx::dsp
