// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Algorithmic reverb: early reflections + input diffusion + 8-line modulated feedback delay
// network (Householder mixing, per-line frequency-dependent decay). Spring type uses a
// dispersive allpass loop instead.
#pragma once

#include "DspCommon.h"

namespace onyx::dsp
{
struct ReverbParams
{
    int type = 1;
    float time = 2.2f, preDelayMs = 20, level = 0.3f, lowCut = 60, highCut = 7000, density = 0.7f, mod = 0.3f;
};

class Reverb
{
public:
    void prepare (double sampleRate);
    void reset();
    void setParams (const ReverbParams& p);
    void setInputEnabled (bool on) { inputOn = on; }
    bool isRinging() const { return tailEnergy > 1.0e-8f; }
    void process (float* L, float* R, int n);

private:
    static constexpr int kLines = 8;
    void configure();
    double sr = 48000.0;
    ReverbParams prm;
    int configuredType = -1;
    float lastTime = -1, lastHc = -1, lastLc = -1, lastDensity = -1;

    DelayLine pre, lines[kLines], diff[4];
    float lineLen[kLines] {}, lineGain[kLines] {}, diffLen[4] {};
    OnePole damp[kLines];
    Lfo mods[kLines];
    Biquad outLc[2], outHc[2];
    float size = 1.0f, diffGain = 0.7f, erGain = 0.0f;
    // spring
    float sprState[2][16] {};
    DelayLine sprLine[2];
    OnePole sprLp[2], sprHp[2];
    float sprFb[2] {};
    Smoother levelS, inGain;
    float tailEnergy = 0;
    bool inputOn = true;
};

} // namespace onyx::dsp
