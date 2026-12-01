// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "DspCommon.h"

namespace onyx::dsp
{
struct EqParams
{
    float lowCut = 20, lowGain = 0, lmFreq = 400, lmQ = 1, lmGain = 0, hmFreq = 2000, hmQ = 1, hmGain = 0,
          highGain = 0, highCut = 20000, levelDb = 0;
    bool operator== (const EqParams& o) const
    {
        const float a[] = { lowCut, lowGain, lmFreq, lmQ, lmGain, hmFreq, hmQ, hmGain, highGain, highCut, levelDb };
        const float b[] = { o.lowCut, o.lowGain, o.lmFreq, o.lmQ, o.lmGain, o.hmFreq, o.hmQ, o.hmGain, o.highGain, o.highCut, o.levelDb };
        for (int i = 0; i < 11; ++i) if (differs (a[i], b[i])) return false;
        return true;
    }
};

/** 4-band parametric EQ with low / high cut */
class ParametricEq
{
public:
    void prepare (double sampleRate) { sr = sampleRate; level.setTime (0.02f, (float) sr); dirty = true; reset(); }
    void reset() { for (auto& c : f) for (auto& b : c) b.reset(); }
    void setParams (const EqParams& p)
    {
        if (! dirty && p == prm) return;
        prm = p; dirty = false;
        lowCutOn = p.lowCut > 20.5f;
        highCutOn = p.highCut < 19900.0f;
        for (auto& c : f)
        {
            c[0].highPass (sr, p.lowCut, 0.707);
            c[1].lowShelf (sr, 100.0, 0.7, p.lowGain);
            c[2].peak (sr, p.lmFreq, p.lmQ, p.lmGain);
            c[3].peak (sr, p.hmFreq, p.hmQ, p.hmGain);
            c[4].highShelf (sr, 8000.0, 0.7, p.highGain);
            c[5].lowPass (sr, p.highCut, 0.707);
        }
        level.target = dbToGain (p.levelDb);
    }
    void process (float* L, float* R, int n, bool stereo)
    {
        float* io[2] = { L, R };
        const Smoother l0 = level;
        for (int ch = 0; ch < (stereo ? 2 : 1); ++ch)
        {
            level = l0;
            auto& c = f[ch];
            float* x = io[ch];
            for (int i = 0; i < n; ++i)
            {
                float v = x[i];
                if (lowCutOn) v = c[0].process (v);
                v = c[3].process (c[2].process (c[1].process (v)));
                v = c[4].process (v);
                if (highCutOn) v = c[5].process (v);
                x[i] = v * level.next();
            }
        }
    }

private:
    double sr = 48000.0;
    EqParams prm;
    bool dirty = true, lowCutOn = false, highCutOn = false;
    Biquad f[2][6];
    Smoother level;
};

} // namespace onyx::dsp
