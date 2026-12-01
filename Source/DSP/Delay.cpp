// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Delay.h"
#include "../Engine/BlockDefs.h"

namespace onyx::dsp
{
enum { dDigital, dAnalog, dTape, dPingPong, dModulate, dReverse };

void StereoDelay::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& d : dl) d.prepare ((int) (sr * 2.6));
    timeS.setTime (0.12f, (float) sr);
    fbS.setTime (0.03f, (float) sr);
    levelS.setTime (0.03f, (float) sr);
    inGain.setTime (0.01f, (float) sr);
    wow.phase = 0.1f; flutter.phase = 0.6f;
    lastHc = lastLc = -1; lastType = -1;
    reset();
}

void StereoDelay::reset()
{
    for (auto& d : dl) d.reset();
    for (int c = 0; c < 2; ++c) { hc[c].reset(); lc[c].reset(); bbd[c].reset(); }
    timeS.reset (prm.timeMs * 0.001f * (float) sr);
    tailEnergy = 0; rev = 0;
}

void StereoDelay::setParams (const DelayParams& p, float bpm)
{
    prm = p;
    float ms = p.timeMs;
    const float beats = syncDivisionBeats (p.sync);
    if (beats > 0.0f) ms = beats * 60000.0f / std::max (20.0f, bpm);
    ms = clampf (ms, 1.0f, 2500.0f);
    timeS.target = ms * 0.001f * (float) sr;
    if (lastType != p.type) { timeS.reset (timeS.target); lastType = p.type; }

    float hcHz = p.highCut;
    if (p.type == dAnalog) hcHz = std::min (hcHz, 3200.0f);
    if (p.type == dTape)   hcHz = std::min (hcHz, 5500.0f);
    if (differs (hcHz, lastHc) || differs (p.lowCut, lastLc))
    {
        lastHc = hcHz; lastLc = p.lowCut;
        for (int c = 0; c < 2; ++c)
        {
            hc[c].lowPass (sr, hcHz, 0.6);
            lc[c].highPass (sr, std::max (20.0f, p.lowCut), 0.6);
            bbd[c].lowPass (sr, hcHz * 1.4f, 0.8);
        }
    }
    fbS.target = std::min (p.feedback, 1.0f) * (p.type == dAnalog || p.type == dTape ? 1.02f : 0.98f);
    levelS.target = p.level;
    lfo.setRate (p.modRate, (float) sr);
    wow.setRate (0.55f, (float) sr);
    flutter.setRate (6.3f, (float) sr);
}

void StereoDelay::process (float* L, float* R, int n)
{
    inGain.target = inputOn ? 1.0f : 0.0f;
    const int t = prm.type;
    const float modAmt = prm.modDepth * 0.001f * (float) sr * (t == dModulate ? 4.0f : 2.0f);
    float energy = 0;
    for (int i = 0; i < n; ++i)
    {
        const float d = timeS.next();
        const float fbk = fbS.next(), lvl = levelS.next(), ig = inGain.next();
        const float inL = L[i] * ig, inR = R[i] * ig;

        float mod = 0;
        if (modAmt > 0.0f || t == dModulate) mod += modAmt * (0.5f + 0.5f * Lfo::sine (lfo.advance()));
        if (t == dTape)
            mod += 0.0016f * d * (0.5f + 0.5f * Lfo::sine (wow.advance())) + 0.00025f * d * Lfo::sine (flutter.advance()) + 0.0008f * d;
        if (t == dAnalog) mod += 0.0006f * d * (0.5f + 0.5f * Lfo::sine (wow.advance()));

        float wl, wr;
        if (t == dReverse)
        {
            // two reversed read heads (offset by half a segment) crossfaded with triangular windows
            rev += 1.0f;
            if (rev >= d) rev -= d;
            const float r2 = rev + 0.5f * d >= d ? rev - 0.5f * d : rev + 0.5f * d;
            const float w1 = 1.0f - std::abs (2.0f * rev / d - 1.0f), w2 = 1.0f - std::abs (2.0f * r2 / d - 1.0f);
            wl = dl[0].readLinear (2.0f * rev + 1.0f) * w1 + dl[0].readLinear (2.0f * r2 + 1.0f) * w2;
            wr = dl[1].readLinear (2.0f * rev + 1.0f) * w1 + dl[1].readLinear (2.0f * r2 + 1.0f) * w2;
        }
        else
        {
            wl = dl[0].read (d + mod);
            wr = dl[1].read (t == dPingPong ? d + mod : d * 1.0f + mod * 0.9f);
        }

        // feedback path filtering / colouration
        float fl = lc[0].process (hc[0].process (wl));
        float fr = lc[1].process (hc[1].process (wr));
        if (t == dAnalog) { fl = fastTanh (bbd[0].process (fl) * 1.2f) * 0.84f; fr = fastTanh (bbd[1].process (fr) * 1.2f) * 0.84f; }
        if (t == dTape)   { fl = fastTanh (fl * 1.1f) * 0.92f; fr = fastTanh (fr * 1.1f) * 0.92f; }

        if (t == dPingPong)
        {
            dl[0].push (0.5f * (inL + inR) + fr * fbk);
            dl[1].push (fl * fbk);
        }
        else if (t == dReverse)
        {
            dl[0].push (inL + fl * fbk * 0.8f);
            dl[1].push (inR + fr * fbk * 0.8f);
        }
        else
        {
            dl[0].push (inL + fl * fbk);
            dl[1].push (inR + fr * fbk);
        }

        const float outL = (t == dReverse ? wl : fl), outR = (t == dReverse ? wr : fr);
        energy += outL * outL + outR * outR;
        L[i] += outL * lvl;
        R[i] += outR * lvl;
    }
    tailEnergy = energy / (float) std::max (1, n);
}

} // namespace onyx::dsp
