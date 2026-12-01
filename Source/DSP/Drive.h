// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Overdrive / distortion / fuzz pedals: pre-emphasis filters, 4x oversampled clipping stages
// (diode feedback, diode-to-ground, asymmetric, transistor fuzz with bias drift, op-amp with
// gain-bandwidth limit), post filters and tone networks.
#pragma once

#include "DspCommon.h"
#include <juce_dsp/juce_dsp.h>

namespace onyx::dsp
{
struct DriveParams
{
    int type = 2;
    float drive = 0.5f, tone = 0.0f /* -1..1 */, levelDb = 0.0f, bottomDb = 0.0f, direct = 0.0f;
};

class Drive
{
public:
    static constexpr int kNumTypes = 12;
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParams (const DriveParams& p);
    void process (float* L, float* R, int n, bool stereo);
    float latencySamples() const { return os ? os->getLatencyInSamples() : 0.0f; }

    struct Def;

private:
    struct Chan
    {
        Biquad preHp, preMid, interLp, gbwLp, postLp, toneA, toneB, bottom;
        DcBlocker dc;
        OnePole octLp;
        float bias = 0, env = 0;
        DelayLine dry;
        void reset() { preHp.reset(); preMid.reset(); interLp.reset(); gbwLp.reset(); postLp.reset(); toneA.reset(); toneB.reset();
                       bottom.reset(); octLp.reset(); dc.reset(); bias = env = 0; dry.reset(); }
    };
    void configure();
    void processChannel (Chan& c, float* x, int n, int chIndex);

    double sr = 48000.0, fsOs = 192000.0;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    DriveParams prm;
    int configuredType = -1;
    float lastTone = -9, lastDrive = -9, lastBottom = -99;
    Chan ch[2];
    Smoother gain, level, directMix;
    float toneBlend = 0.5f;
    std::vector<float> tmp[2];
};

} // namespace onyx::dsp
