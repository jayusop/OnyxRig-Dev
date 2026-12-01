// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "DspCommon.h"

namespace onyx::dsp
{
struct DelayParams
{
    int type = 0, sync = 0;
    float timeMs = 400, feedback = 0.3f, level = 0.35f, highCut = 8000, lowCut = 20, modRate = 0.8f, modDepth = 0;
};

/** Stereo delay: digital / analog (BBD) / tape / ping-pong / modulated / reverse.
    When switched off, the input is muted but the repeats ring out (spill-over). */
class StereoDelay
{
public:
    void prepare (double sampleRate);
    void reset();
    void setParams (const DelayParams& p, float bpm);
    void setInputEnabled (bool on) { inputOn = on; }
    bool isRinging() const { return tailEnergy > 1.0e-7f; }
    void process (float* L, float* R, int n);

private:
    double sr = 48000.0;
    DelayParams prm;
    DelayLine dl[2];
    Biquad hc[2], lc[2], bbd[2];
    Smoother timeS, fbS, levelS, inGain;
    Lfo lfo, wow, flutter;
    float rev = 0;
    float tailEnergy = 0;
    bool inputOn = true;
    float lastHc = -1, lastLc = -1;
    int lastType = -1;
};

} // namespace onyx::dsp
