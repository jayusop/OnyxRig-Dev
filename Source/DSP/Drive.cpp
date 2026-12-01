// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Drive.h"

namespace onyx::dsp
{
namespace
{
enum Clip { cSoft, cDiodeFb, cHard, cAsym, cSiFuzz, cGeFuzz, cMuff, cOcta, cMetal };
enum ToneMode { tTilt, tLpSweep, tBlend };
}

struct Drive::Def
{
    float preHpHz, preHpQ, midHz, midQ, midDb, gainMinDb, gainMaxDb;
    int clip;
    float postLpHz;
    int toneMode;
    float toneHz;
    float outTrimDb;
    bool cleanSum;    // add the clean (unclipped) signal back, like a diode-feedback op-amp stage
    bool gbw;         // op-amp gain-bandwidth limit (LP inside the clipper falls as gain rises)
};

static const Drive::Def& driveDef (int t)
{
    static const Drive::Def defs[Drive::kNumTypes] = {
        { 30, 0.7f, 1000, 0.7f, 0.0f, 0, 20, cSoft, 18000, tTilt, 2500, -3.7f, false, false },          // BOOST
        { 650, 0.6f, 2500, 0.8f, 3.0f, 6, 30, cGeFuzz, 9000, tTilt, 3000, -14.0f, false, false },        // TREBLE BOOST
        { 120, 0.7f, 800, 0.7f, 3.0f, 6, 40, cAsym, 8000, tTilt, 2200, -17.4f, false, false },          // BLUES OD
        { 720, 0.7f, 900, 0.8f, 0.0f, 12, 44, cDiodeFb, 7000, tLpSweep, 3000, -14.3f, true, false },    // GREEN OD
        { 90, 0.7f, 1000, 0.7f, 2.0f, 6, 36, cAsym, 10000, tTilt, 2800, -13.9f, true, false },          // TRANSPARENT
        { 100, 0.7f, 1200, 0.8f, 3.0f, 12, 42, cAsym, 7000, tTilt, 2200, -18.4f, false, false },        // CRUNCH
        { 160, 0.7f, 600, 0.7f, -2.0f, 18, 50, cHard, 7000, tBlend, 1000, -15.0f, false, false },       // CLASSIC DIST
        { 60, 0.7f, 1000, 0.7f, 0.0f, 18, 60, cHard, 12000, tLpSweep, 4000, -19.0f, false, true },      // OP-AMP DIST
        { 100, 0.7f, 1500, 1.0f, 6.0f, 24, 58, cMetal, 6500, tTilt, 2000, -20.4f, false, false },       // HEAVY METAL
        { 40, 0.7f, 1000, 0.7f, 0.0f, 12, 46, cGeFuzz, 6000, tTilt, 2000, -17.5f, false, false },       // VINTAGE FUZZ
        { 80, 0.7f, 1000, 0.7f, 0.0f, 20, 55, cMuff, 9000, tBlend, 1000, -16.7f, false, false },        // MUFF FUZZ
        { 100, 0.7f, 1200, 0.7f, 2.0f, 18, 50, cOcta, 5000, tTilt, 2000, -1.7f, false, false },        // OCTA FUZZ
    };
    return defs[juce::jlimit (0, Drive::kNumTypes - 1, t)];
}

void Drive::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    const int stages = oversamplingStagesFor (sr);
    os = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) stages, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    os->initProcessing ((size_t) maxBlock);
    fsOs = sr * (double) (1 << stages);
    gain.setTime (0.02f, (float) fsOs);
    level.setTime (0.02f, (float) sr);
    directMix.setTime (0.02f, (float) sr);
    for (int c = 0; c < 2; ++c)
    {
        ch[c].dry.prepare (64);
        tmp[c].assign ((size_t) maxBlock, 0.0f);
    }
    configuredType = -1;
    configure();
    reset();
}

void Drive::reset()
{
    if (os) os->reset();
    for (auto& c : ch) c.reset();
}

void Drive::setParams (const DriveParams& p)
{
    prm = p;
    configure();
}

void Drive::configure()
{
    const auto& d = driveDef (prm.type);
    const bool typeChanged = prm.type != configuredType;
    if (typeChanged)
    {
        configuredType = prm.type;
        for (auto& c : ch)
        {
            c.preHp.highPass (sr, d.preHpHz, d.preHpQ);
            if (std::abs (d.midDb) > 0.01f) c.preMid.peak (sr, d.midHz, d.midQ, d.midDb); else c.preMid.setBypass();
            c.postLp.lowPass (sr, d.postLpHz, 0.7);
            c.interLp.lowPass (fsOs, d.clip == cMuff ? 3500.0 : (d.clip == cMetal ? 5000.0 : 12000.0), 0.7);
            c.octLp.lowPass (fsOs, 8000.0);
            c.dc.prepare (sr);
        }
        lastTone = lastDrive = -9; lastBottom = -99;
    }

    if (differs (prm.drive, lastDrive))
    {
        lastDrive = prm.drive;
        const float gDb = juce::jmap (prm.drive, d.gainMinDb, d.gainMaxDb);
        gain.target = dbToGain (gDb);
        if (d.gbw)
        {
            const double fc = juce::jlimit (1500.0, 40000.0, 1.0e6 / dbToGain (gDb * 0.85f));
            for (auto& c : ch) c.gbwLp.lowPass (fsOs, fc, 0.7);
        }
    }
    if (differs (prm.tone, lastTone))
    {
        lastTone = prm.tone;
        for (auto& c : ch)
        {
            switch (d.toneMode)
            {
                case tTilt:
                    c.toneA.highShelf (sr, d.toneHz, 0.7, prm.tone * 10.0f);
                    c.toneB.lowShelf (sr, d.toneHz * 0.25, 0.7, -prm.tone * 4.0f);
                    break;
                case tLpSweep:
                    c.toneA.lowPass (sr, expMap (0.5f + 0.5f * prm.tone, d.toneHz * 0.25f, d.toneHz * 3.0f), 0.65);
                    c.toneB.highShelf (sr, d.toneHz, 0.7, prm.tone * 3.0f);
                    break;
                default: // blend of LP and HP paths (scooped middle at the centre)
                    c.toneA.lowPass (sr, 450.0, 0.6);
                    c.toneB.highPass (sr, d.toneHz, 0.6);
                    break;
            }
        }
        toneBlend = 0.5f + 0.5f * prm.tone;
    }
    if (differs (prm.bottomDb, lastBottom))
    {
        lastBottom = prm.bottomDb;
        for (auto& c : ch) c.bottom.lowShelf (sr, 120.0, 0.7, prm.bottomDb);
    }
    level.target = dbToGain (prm.levelDb + d.outTrimDb);
    directMix.target = prm.direct;
}

void Drive::process (float* L, float* R, int n, bool stereo)
{
    const auto& d = driveDef (prm.type);
    const int nc = stereo ? 2 : 1;
    float* io[2] = { L, R };

    // keep the dry signal (for DIRECT MIX), aligned with the oversampling latency
    const int lat = juce::roundToInt (latencySamples());
    for (int c = 0; c < nc; ++c)
        for (int i = 0; i < n; ++i)
        {
            ch[c].dry.push (io[c][i]);
            tmp[c][(size_t) i] = ch[c].dry.tap (lat + 1);
        }

    // pre-emphasis at the base rate
    for (int c = 0; c < nc; ++c)
        for (int i = 0; i < n; ++i)
            io[c][i] = ch[c].preMid.process (ch[c].preHp.process (io[c][i]));

    juce::dsp::AudioBlock<float> blk (io, (size_t) nc, (size_t) n);
    auto up = os->processSamplesUp (blk);
    const int N = (int) up.getNumSamples();
    const float envA = tauCoef (0.002f, (float) fsOs), envR = tauCoef (0.08f, (float) fsOs);

    // gain smoothing is shared by both channels; take a copy of the smoother state per channel
    const Smoother g0 = gain;
    for (int c = 0; c < nc; ++c)
    {
        gain = g0;
        auto& s = ch[c];
        float* x = up.getChannelPointer ((size_t) c);
        for (int i = 0; i < N; ++i)
        {
            const float g = gain.next();
            const float in = x[i];
            float v = in * g;
            if (d.gbw) v = s.gbwLp.process (v);
            float y;
            switch (d.clip)
            {
                case cSoft:    y = fastTanh (v * 0.5f) * 2.0f; break;
                case cDiodeFb: y = in + 0.6f * softClipN (v / 0.6f, 2.5f); break;
                case cHard:    y = softClipN (v, 6.0f) * 0.9f; break;
                case cAsym:    y = v >= 0 ? softClipN (v, 3.0f) : 0.75f * softClipN (v / 0.75f, 2.2f); break;
                case cGeFuzz:
                case cSiFuzz:
                {
                    // transistor fuzz: bias drifts with signal level (gating "sputter" on decay)
                    const float a = std::abs (v);
                    s.env += (a - s.env) * (a > s.env ? envA : envR);
                    const float bias = 0.25f - 0.18f * std::min (1.0f, s.env);
                    const float u = v + bias;
                    y = (u >= 0 ? softClipN (u, 2.0f) : 0.6f * softClipN (u / 0.6f, 4.0f)) - (bias >= 0 ? softClipN (bias, 2.0f) : 0.0f);
                    break;
                }
                case cMuff:
                {
                    float u = fastTanh (v * 0.7f);
                    u = s.interLp.process (u) * 8.0f;
                    y = fastTanh (u);
                    break;
                }
                case cOcta:
                {
                    const float r = std::abs (v) * 1.4f - 0.3f * v;      // rectified upper octave plus some fundamental
                    y = softClipN (s.octLp.process (r) * 2.0f, 3.0f);
                    break;
                }
                case cMetal:
                default:
                {
                    float u = softClipN (v, 5.0f);
                    u = s.interLp.process (u) * 6.0f;
                    y = softClipN (u, 5.0f) * 0.9f;
                    break;
                }
            }
            if (d.cleanSum && d.clip != cDiodeFb) y = 0.7f * y + 0.6f * in * std::min (1.0f, 3.0f / g + 0.2f);
            x[i] = y;
        }
    }
    os->processSamplesDown (blk);

    const Smoother l0 = level, m0 = directMix;
    for (int c = 0; c < nc; ++c)
    {
        level = l0; directMix = m0;
        auto& s = ch[c];
        float* x = io[c];
        for (int i = 0; i < n; ++i)
        {
            float v = s.postLp.process (s.dc.process (x[i]));   // asymmetric clipping / rectification makes DC
            if (d.toneMode == tBlend)
                v = s.toneA.process (v) * (1.0f - toneBlend) * 1.6f + s.toneB.process (v) * toneBlend * 1.6f;
            else
                v = s.toneB.process (s.toneA.process (v));
            v = s.bottom.process (v) * level.next();
            const float m = directMix.next();
            x[i] = v * (1.0f - m) + tmp[c][(size_t) i] * m;
        }
    }
}

} // namespace onyx::dsp
