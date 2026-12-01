// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Reverb.h"

namespace onyx::dsp
{
enum { rRoom, rHall, rPlate, rSpring, rModulate };

static const float kLineMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 61.7f, 71.9f, 79.3f };
static const float kDiffMs[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
struct Tap { float ms, gl, gr; };
static const Tap kEr[8] = { { 4.3f, 0.84f, 0.42f }, { 7.9f, 0.38f, 0.79f }, { 11.3f, 0.66f, -0.30f }, { 15.1f, -0.35f, 0.62f },
                            { 19.7f, 0.50f, 0.28f }, { 24.2f, 0.21f, -0.47f }, { 30.8f, -0.37f, 0.30f }, { 37.6f, 0.26f, 0.22f } };

void Reverb::prepare (double sampleRate)
{
    sr = sampleRate;
    pre.prepare ((int) (sr * 0.40));
    for (auto& l : lines) l.prepare ((int) (sr * 0.16));
    for (auto& d : diff) d.prepare ((int) (sr * 0.03));
    for (auto& s : sprLine) s.prepare ((int) (sr * 0.06));
    for (int i = 0; i < kLines; ++i) { mods[i].phase = (float) i / kLines; mods[i].setRate (0.31f + 0.13f * (float) i, (float) sr); }
    levelS.setTime (0.03f, (float) sr);
    inGain.setTime (0.01f, (float) sr);
    configuredType = -1;
    configure();
    reset();
}

void Reverb::reset()
{
    pre.reset();
    for (auto& l : lines) l.reset();
    for (auto& d : diff) d.reset();
    for (auto& s : sprLine) s.reset();
    for (auto& d : damp) d.reset();
    for (int c = 0; c < 2; ++c) { outLc[c].reset(); outHc[c].reset(); sprLp[c].reset(); sprHp[c].reset(); sprFb[c] = 0; }
    for (auto& c : sprState) for (auto& s : c) s = 0;
    tailEnergy = 0;
}

void Reverb::setParams (const ReverbParams& p)
{
    prm = p;
    configure();
    levelS.target = p.level;
}

void Reverb::configure()
{
    const bool typeChanged = prm.type != configuredType;
    if (typeChanged)
    {
        configuredType = prm.type;
        switch (prm.type)
        {
            case rRoom:     size = 0.42f; erGain = 0.55f; break;
            case rHall:     size = 1.15f; erGain = 0.30f; break;
            case rPlate:    size = 0.70f; erGain = 0.00f; break;
            case rSpring:   size = 0.50f; erGain = 0.00f; break;
            default:        size = 1.00f; erGain = 0.12f; break;
        }
        for (int i = 0; i < kLines; ++i) lineLen[i] = kLineMs[i] * size * 0.001f * (float) sr;
        for (int i = 0; i < 4; ++i) diffLen[i] = kDiffMs[i] * (0.5f + 0.5f * size) * 0.001f * (float) sr;
        lastTime = lastHc = lastLc = lastDensity = -1;
    }
    if (differs (prm.time, lastTime) || differs (prm.highCut, lastHc))
    {
        lastTime = prm.time; lastHc = prm.highCut;
        for (int i = 0; i < kLines; ++i)
        {
            lineGain[i] = std::pow (10.0f, -3.0f * lineLen[i] / (prm.time * (float) sr));
            // in-loop damping: higher frequencies decay faster (plate stays bright)
            const float dampHz = prm.type == rPlate ? prm.highCut * 2.0f : prm.highCut * 1.3f;
            damp[i].lowPass (sr, std::min (dampHz, 18000.0f));
        }
        for (int c = 0; c < 2; ++c)
        {
            sprLp[c].lowPass (sr, std::min (prm.highCut, 4500.0f));
            sprHp[c].highPass (sr, 120.0);
            sprFb[c] = 0;
        }
    }
    if (differs (prm.highCut, lastHc) || differs (prm.lowCut, lastLc) || typeChanged)
    {
        lastLc = prm.lowCut;
        for (int c = 0; c < 2; ++c)
        {
            outLc[c].highPass (sr, std::max (20.0f, prm.lowCut), 0.7);
            outHc[c].lowPass (sr, prm.highCut, 0.7);
        }
    }
    diffGain = 0.45f + 0.30f * prm.density;
}

void Reverb::process (float* L, float* R, int n)
{
    inGain.target = inputOn ? 1.0f : 0.0f;
    const int preSamples = std::max (1, (int) (prm.preDelayMs * 0.001f * (float) sr));
    const float modDepth = prm.mod * (prm.type == rModulate ? 0.0025f : 0.0008f) * (float) sr;
    float energy = 0;

    for (int i = 0; i < n; ++i)
    {
        const float ig = inGain.next(), lvl = levelS.next();
        const float in = 0.5f * (L[i] + R[i]) * ig;
        pre.push (in);
        const float x = pre.tap (preSamples);
        float wl = 0, wr = 0;

        if (prm.type == rSpring)
        {
            // dispersive spring: chirping allpass chain inside a feedback loop
            const float sprLen[2] = { 0.0331f, 0.0419f };
            const float g = std::pow (10.0f, -3.0f * sprLen[0] / std::max (0.2f, prm.time));
            float out[2];
            for (int c = 0; c < 2; ++c)
            {
                float y = x + sprFb[c] * g;
                for (int s = 0; s < 16; ++s)
                {
                    const float a = 0.62f;
                    const float o = a * y + sprState[c][s];
                    sprState[c][s] = y - a * o;
                    y = o;
                }
                sprLine[c].push (y);
                const float d = sprLine[c].read (sprLen[c] * (float) sr);
                sprFb[c] = fastTanh (sprHp[c].process (sprLp[c].process (d)));
                out[c] = y;
            }
            wl = out[0] * 0.6f; wr = out[1] * 0.6f;
        }
        else
        {
            // early reflections
            float el = 0, er = 0;
            if (erGain > 0.0f)
                for (auto& t : kEr)
                {
                    const float v = pre.tap (preSamples + (int) (t.ms * size * 0.001f * (float) sr));
                    el += v * t.gl; er += v * t.gr;
                }
            // input diffusion (series allpasses)
            float dfs = x;
            for (int k = 0; k < 4; ++k)
            {
                const float delayed = diff[k].tap ((int) diffLen[k]);
                const float v = dfs + diffGain * delayed;
                dfs = delayed - diffGain * v;
                diff[k].push (v);
            }
            // FDN
            float y[kLines];
            float sum = 0;
            for (int k = 0; k < kLines; ++k)
            {
                const float m = modDepth > 0.0f ? modDepth * (0.5f + 0.5f * Lfo::sine (mods[k].advance())) : 0.0f;
                y[k] = damp[k].process (lines[k].read (lineLen[k] - m)) * lineGain[k];
                sum += y[k];
            }
            const float hh = sum * (2.0f / kLines);
            for (int k = 0; k < kLines; ++k)
                lines[k].push (y[k] - hh + dfs * ((k & 1) ? -0.5f : 0.5f));
            wl = (y[0] - y[1] + y[2] - y[3] + y[4] - y[5] + y[6] - y[7]) * 0.35f + el * erGain * 0.5f;
            wr = (y[0] + y[1] - y[2] - y[3] + y[4] + y[5] - y[6] - y[7]) * 0.35f + er * erGain * 0.5f;
        }

        wl = outHc[0].process (outLc[0].process (wl));
        wr = outHc[1].process (outLc[1].process (wr));
        energy += wl * wl + wr * wr;
        L[i] += wl * lvl;
        R[i] += wr * lvl;
    }
    tailEnergy = energy / (float) std::max (1, n);
}

} // namespace onyx::dsp
