// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "DspCommon.h"

namespace onyx::dsp
{
struct CompParams
{
    int type = 0;
    float sustain = 0.5f, attack = 0.5f, release = 0.5f, tone = 0.0f, levelDb = 0.0f, mix = 1.0f;
};

/** Feed-forward compressor with soft knee; optical type has program-dependent release */
class Compressor
{
public:
    void prepare (double sampleRate);
    void reset();
    void setParams (const CompParams& p);
    void process (float* L, float* R, int n, bool stereo);
    float gainReductionDb() const { return grDb; }

private:
    double sr = 48000.0;
    CompParams prm;
    float thresh = -20, ratio = 4, knee = 6, makeup = 1, atk = 0.01f, rel = 0.001f, relSlow = 0.0001f;
    float env = 0, envDb = -120, slow = 0, grDb = 0;
    bool peakDetect = false;
    Biquad tone[2];
    Smoother mixS, levelS;
    float lastTone = -9;
};

struct GateParams
{
    int type = 0;
    float thresholdDb = -60, releaseMs = 80, depth = 0.8f;
};

/** Noise suppressor keyed from the unprocessed guitar input (so high-gain hiss does not hold it open) */
class NoiseSuppressor
{
public:
    void prepare (double sampleRate);
    void reset();
    void setParams (const GateParams& p);
    void process (float* L, float* R, int n, bool stereo, const float* key);

private:
    double sr = 48000.0;
    GateParams prm;
    float env = 0, gain = 1, hold = 0;
    bool open = false;
    float envAtk = 0, envRel = 0, gAtk = 0, gRel = 0;
};

} // namespace onyx::dsp
