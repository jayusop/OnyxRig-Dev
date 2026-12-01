// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Dynamics.h"

namespace onyx::dsp
{
void Compressor::prepare (double sampleRate)
{
    sr = sampleRate;
    mixS.setTime (0.02f, (float) sr);
    levelS.setTime (0.02f, (float) sr);
    reset();
}

void Compressor::reset()
{
    env = 0; envDb = -120; slow = 0; grDb = 0;
    for (auto& t : tone) t.reset();
}

void Compressor::setParams (const CompParams& p)
{
    prm = p;
    const float s = p.sustain;
    switch (p.type)
    {
        case 0:  thresh = -8 - 34 * s; ratio = 2 + 6 * s;  knee = 6;  peakDetect = false; break;   // studio VCA
        case 1:  thresh = -6 - 30 * s; ratio = 2 + 3 * s;  knee = 14; peakDetect = false; break;   // optical
        case 2:  thresh = -14 - 34 * s; ratio = 8 + 12 * s; knee = 8; peakDetect = true;  break;   // sustainer (pedal)
        default: thresh = -2 - 26 * s; ratio = 30;          knee = 3;  peakDetect = true;  break;   // limiter
    }
    const float atkMs = p.type == 3 ? expMap (p.attack, 0.1f, 5.0f) : expMap (p.attack, 0.5f, 60.0f);
    const float relMs = expMap (p.release, 30.0f, 900.0f);
    atk = tauCoef (atkMs * 0.001f, (float) sr);
    rel = tauCoef (relMs * 0.001f, (float) sr);
    relSlow = tauCoef (relMs * 0.004f, (float) sr);
    makeup = dbToGain (-(thresh * (1.0f - 1.0f / ratio)) * 0.7f);
    if (differs (p.tone, lastTone))
    {
        lastTone = p.tone;
        for (auto& t : tone) t.highShelf (sr, 2500.0, 0.7, p.tone * 10.0f);
    }
    mixS.target = p.mix;
    levelS.target = dbToGain (p.levelDb) * makeup;
}

void Compressor::process (float* L, float* R, int n, bool stereo)
{
    float maxGr = 0;
    for (int i = 0; i < n; ++i)
    {
        const float l = L[i], r = stereo ? R[i] : l;
        const float lvl = std::max (std::abs (l), std::abs (r));
        const float det = peakDetect ? lvl : lvl * lvl;
        const float c = det > env ? atk : rel;
        env += (det - env) * c;
        float lvlDb = peakDetect ? gainToDb (env) : 10.0f * std::log10 (std::max (env, 1.0e-12f));

        // static curve with soft knee
        const float over = lvlDb - thresh;
        float gr = 0;
        if (2 * over < -knee)      gr = 0;
        else if (2 * over > knee)  gr = over * (1.0f - 1.0f / ratio);
        else                       gr = (1.0f - 1.0f / ratio) * (over + knee / 2) * (over + knee / 2) / (2 * knee);

        if (prm.type == 1)
        {
            // optical cell: fast part + slow memory (release lengthens after heavy compression)
            slow += (gr - slow) * (gr > slow ? atk * 0.3f : relSlow);
            gr = std::max (gr, 0.6f * slow);
        }
        maxGr = std::max (maxGr, gr);
        const float g = dbToGain (-gr);
        const float m = mixS.next(), lv = levelS.next();
        L[i] = (l * (1.0f - m) + tone[0].process (l * g) * lv * m);
        if (stereo) R[i] = (r * (1.0f - m) + tone[1].process (r * g) * lv * m);
    }
    grDb = maxGr;
}

//==============================================================================
void NoiseSuppressor::prepare (double sampleRate)
{
    sr = sampleRate;
    envAtk = tauCoef (0.0005f, (float) sr);
    envRel = tauCoef (0.010f, (float) sr);
    gAtk = tauCoef (0.0008f, (float) sr);
    reset();
}

void NoiseSuppressor::reset() { env = 0; gain = 1; hold = 0; open = false; }

void NoiseSuppressor::setParams (const GateParams& p)
{
    prm = p;
    gRel = tauCoef (p.releaseMs * 0.001f, (float) sr);
}

void NoiseSuppressor::process (float* L, float* R, int n, bool stereo, const float* key)
{
    const float thOpen = dbToGain (prm.thresholdDb);
    const float thClose = dbToGain (prm.thresholdDb - 6.0f);       // hysteresis
    const float floorGain = dbToGain (-90.0f * prm.depth);
    const int holdSamples = (int) (0.012 * sr);
    for (int i = 0; i < n; ++i)
    {
        const float k = std::abs (key ? key[i] : L[i]);
        env += (k - env) * (k > env ? envAtk : envRel);
        float target;
        if (prm.type == 0)
        {
            if (env > thOpen) { open = true; hold = (float) holdSamples; }
            else if (env < thClose) { if (hold > 0) hold -= 1; else open = false; }
            target = open ? 1.0f : floorGain;
        }
        else
        {
            // smooth downward expander, 1:4 below the threshold
            const float ratio = env > 1e-9f ? env / thOpen : 0.0f;
            target = ratio >= 1.0f ? 1.0f : std::max (floorGain, ratio * ratio * ratio);
        }
        gain += (target - gain) * (target > gain ? gAtk : gRel);
        L[i] *= gain;
        if (stereo) R[i] *= gain;
    }
}

} // namespace onyx::dsp
