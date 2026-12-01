// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "AmpModel.h"
#include <complex>

namespace onyx::dsp
{
//==============================================================================
// ToneStack
void ToneStack::analog (double t, double m, double l, double* B, double* A) const
{
    const double R1 = comp.R1, R2 = comp.R2, R3 = comp.R3, R4 = comp.R4, C1 = comp.C1, C2 = comp.C2, C3 = comp.C3;
    B[0] = 0.0;
    B[1] = t * C1 * R1 + m * C3 * R3 + l * (C1 * R2 + C2 * R2) + (C1 * R3 + C2 * R3);
    B[2] = t * (C1 * C2 * R1 * R4 + C1 * C3 * R1 * R4) - m * m * (C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3)
         + m * (C1 * C3 * R1 * R3 + C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3)
         + l * (C1 * C2 * R1 * R2 + C1 * C2 * R2 * R4 + C1 * C3 * R2 * R4)
         + l * m * (C1 * C3 * R2 * R3 + C2 * C3 * R2 * R3)
         + (C1 * C2 * R1 * R3 + C1 * C2 * R3 * R4 + C1 * C3 * R3 * R4);
    B[3] = l * m * (C1 * C2 * C3 * R1 * R2 * R3 + C1 * C2 * C3 * R2 * R3 * R4)
         - m * m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4)
         + m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4)
         + t * C1 * C2 * C3 * R1 * R3 * R4 - t * m * C1 * C2 * C3 * R1 * R3 * R4
         + t * l * C1 * C2 * C3 * R1 * R2 * R4;
    A[0] = 1.0;
    A[1] = (C1 * R1 + C1 * R3 + C2 * R3 + C2 * R4 + C3 * R4) + m * C3 * R3 + l * (C1 * R2 + C2 * R2);
    A[2] = m * (C1 * C3 * R1 * R3 - C2 * C3 * R3 * R4 + C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3)
         + l * m * (C1 * C3 * R2 * R3 + C2 * C3 * R2 * R3) - m * m * (C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3)
         + l * (C1 * C2 * R2 * R4 + C1 * C2 * R1 * R2 + C1 * C3 * R2 * R4 + C2 * C3 * R2 * R4)
         + (C1 * C2 * R1 * R4 + C1 * C3 * R1 * R4 + C1 * C2 * R3 * R4 + C1 * C2 * R1 * R3 + C1 * C3 * R3 * R4 + C2 * C3 * R3 * R4);
    A[3] = l * m * (C1 * C2 * C3 * R1 * R2 * R3 + C1 * C2 * C3 * R2 * R3 * R4)
         - m * m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4)
         + m * (C1 * C2 * C3 * R3 * R3 * R4 + C1 * C2 * C3 * R1 * R3 * R3 - C1 * C2 * C3 * R1 * R3 * R4)
         + l * C1 * C2 * C3 * R1 * R2 * R4 + C1 * C2 * C3 * R1 * R3 * R4;
}

static void tapers (double treble, double middle, double bass, double& t, double& m, double& l)
{
    t = juce::jlimit (0.0, 1.0, treble);
    m = std::exp ((juce::jlimit (0.0, 1.0, middle) - 1.0) * 3.4);
    l = std::exp ((juce::jlimit (0.0, 1.0, bass) - 1.0) * 3.4);
}

double ToneStack::magnitudeAt (double f, double treble, double middle, double bass) const
{
    double t, m, l; tapers (treble, middle, bass, t, m, l);
    double B[4], A[4];
    analog (t, m, l, B, A);
    const std::complex<double> s (0.0, 2.0 * M_PI * f);
    const auto num = B[1] * s + B[2] * s * s + B[3] * s * s * s;
    const auto den = A[0] + A[1] * s + A[2] * s * s + A[3] * s * s * s;
    return std::abs (num / den) * makeup;
}

void ToneStack::set (double treble, double middle, double bass)
{
    if (! differs (treble, lastT) && ! differs (middle, lastM) && ! differs (bass, lastL)) return;
    lastT = treble; lastM = middle; lastL = bass;
    double t, m, l; tapers (treble, middle, bass, t, m, l);
    double Bs[4], As[4];
    analog (t, m, l, Bs, As);
    const double c = 2.0 * fs, c2 = c * c, c3 = c2 * c;
    const double b1 = Bs[1] * c, b2 = Bs[2] * c2, b3 = Bs[3] * c3;
    const double a1 = As[1] * c, a2 = As[2] * c2, a3 = As[3] * c3;
    const double B0 = -b1 - b2 - b3, B1 = -b1 + b2 + 3 * b3, B2 = b1 + b2 - 3 * b3, B3 = b1 - b2 + b3;
    const double A0 = -1 - a1 - a2 - a3, A1 = -3 - a1 + a2 + 3 * a3, A2 = -3 + a1 + a2 - 3 * a3, A3 = -1 + a1 - a2 + a3;
    b[0] = B0 / A0; b[1] = B1 / A0; b[2] = B2 / A0; b[3] = B3 / A0;
    a[0] = 1.0; a[1] = A1 / A0; a[2] = A2 / A0; a[3] = A3 / A0;
}

//==============================================================================
struct StageCfg { float gainDb, bias, hpHz, lpHz, cathHz, cathLoDb, shift; };

struct AmpChannel::ModelDef
{
    int stages;
    StageCfg st[5];
    int stack;            // 0 fender, 1 marshall, 2 vox, 3 modern, 4 mark, 5 solid-state EQ
    int stackAfter;       // stage index the tone stack follows
    float potMinDb, potMaxDb;
    float tightHz;
    float brightHz, brightDb;
    float pwrDriveDb, pwrRangeDb, pwrKnee, pwrBias, pwrSag;
    float presHz, resHz, resDb;
    float outTrimDb;
    int cab;
};

static const AmpChannel::ModelDef* models()
{
    using M = AmpChannel::ModelDef;
    static const M defs[AmpChannel::kNumModels] = {
        // CRYSTAL CLEAN (solid state)
        M { 0, {}, 5, -1, -12, 14, 50, 2500, 6, 0, 12, 5.0f, 0.0f, 0.05f, 4500, 100, 0.5f, 3.0f, 1 },
        // TWEED BASS
        M { 3, { { 2, 0.10f, 30, 12000, 300, -6, 0.20f }, { 18, 0.25f, 25, 9000, 200, -4, 0.30f }, { 0, 0.30f, 20, 10000, 100, 0, 0.10f } },
            0, 2, -30, 6, 40, 1800, 4, 2, 18, 2.0f, 0.15f, 0.60f, 3500, 110, 2.0f, -2.5f, 3 },
        // BLACK PANEL
        M { 2, { { 0, 0.05f, 25, 14000, 400, -6, 0.15f }, { 22, 0.10f, 30, 11000, 300, -4, 0.20f } },
            0, 0, -36, 0, 30, 2000, 6, 2, 18, 2.8f, 0.18f, 0.35f, 4000, 100, 1.5f, -5.0f, 1 },
        // BRIT COMBO
        M { 3, { { 2, 0.10f, 40, 13000, 500, -4, 0.20f }, { 20, 0.20f, 60, 10000, 400, -3, 0.25f }, { 6, 0.20f, 40, 9000, 200, 0, 0.15f } },
            2, 1, -30, 3, 50, 2500, 5, 2, 20, 1.8f, 0.35f, 0.50f, 4500, 120, 1.0f, -9.0f, 2 },
        // PLEXI 59
        M { 3, { { 4, 0.10f, 30, 12000, 600, -5, 0.25f }, { 20, 0.25f, 50, 9000, 300, -3, 0.30f }, { 0, 0.40f, 20, 10000, 100, 0, 0.20f } },
            1, 2, -30, 6, 45, 2000, 6, 3, 22, 2.2f, 0.12f, 0.45f, 3800, 100, 2.0f, -4.0f, 4 },
        // BRIT 800
        M { 4, { { 4, 0.10f, 60, 12000, 700, -5, 0.25f }, { 22, 0.20f, 120, 8000, 400, -3, 0.35f }, { 14, 0.60f, 40, 7000, 300, -2, 0.30f },
                 { 0, 0.30f, 20, 9000, 100, 0, 0.10f } },
            1, 3, -32, 6, 70, 2200, 4, 2, 20, 2.4f, 0.12f, 0.35f, 3800, 100, 2.0f, -12.0f, 5 },
        // BOUTIQUE OD
        M { 4, { { 2, 0.10f, 30, 12000, 400, -5, 0.20f }, { 20, 0.15f, 40, 9000, 300, -3, 0.25f }, { 16, 0.20f, 40, 7500, 250, -3, 0.25f },
                 { 0, 0.20f, 30, 9000, 150, 0, 0.15f } },
            3, 0, -34, 6, 40, 1800, 4, 2, 18, 3.0f, 0.18f, 0.30f, 3500, 90, 1.5f, -9.5f, 7 },
        // MARK LEAD
        M { 5, { { 4, 0.10f, 30, 12000, 400, -4, 0.20f }, { 22, 0.20f, 80, 8000, 400, -3, 0.30f }, { 18, 0.30f, 120, 7000, 350, -3, 0.35f },
                 { 14, 0.40f, 60, 6500, 300, -2, 0.30f }, { 0, 0.30f, 30, 9000, 100, 0, 0.10f } },
            4, 0, -36, 6, 90, 2500, 3, 2, 18, 2.8f, 0.16f, 0.25f, 4000, 90, 2.0f, -11.5f, 7 },
        // HI-GAIN 51
        M { 5, { { 6, 0.10f, 40, 12000, 500, -5, 0.25f }, { 24, 0.25f, 150, 8000, 600, -4, 0.35f }, { 20, 0.50f, 100, 7000, 400, -3, 0.35f },
                 { 16, 0.50f, 60, 6500, 300, -2, 0.35f }, { 0, 0.30f, 30, 9000, 100, 0, 0.10f } },
            3, 4, -40, 6, 110, 2500, 3, 2, 18, 2.6f, 0.14f, 0.30f, 4200, 90, 3.0f, -15.3f, 6 },
        // RECTO MODERN
        M { 5, { { 6, 0.10f, 35, 12000, 450, -5, 0.25f }, { 24, 0.25f, 90, 8000, 500, -4, 0.35f }, { 20, 0.50f, 80, 7000, 400, -3, 0.35f },
                 { 16, 0.50f, 50, 6500, 300, -2, 0.35f }, { 0, 0.30f, 25, 9000, 100, 0, 0.10f } },
            3, 4, -40, 6, 80, 2500, 3, 2, 18, 2.4f, 0.14f, 0.50f, 4000, 80, 4.0f, -14.8f, 6 },
        // ULTRA METAL
        M { 5, { { 6, 0.10f, 60, 12000, 700, -5, 0.25f }, { 26, 0.25f, 250, 8000, 800, -4, 0.35f }, { 22, 0.50f, 150, 7000, 500, -3, 0.35f },
                 { 18, 0.50f, 80, 6500, 300, -2, 0.35f }, { 0, 0.30f, 30, 9000, 100, 0, 0.10f } },
            3, 4, -44, 6, 160, 2500, 3, 2, 18, 2.6f, 0.14f, 0.15f, 4500, 85, 3.0f, -16.2f, 6 },
    };
    return defs;
}

int AmpChannel::defaultCabFor (int m) { return models()[juce::jlimit (0, kNumModels - 1, m)].cab; }

//==============================================================================
void AmpChannel::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    const int osStages = oversamplingStagesFor (sr);
    os = std::make_unique<juce::dsp::Oversampling<float>> (1, (size_t) osStages, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    os->initProcessing ((size_t) maxBlock);
    fsOs = sr * (double) (1 << osStages);
    stack.prepare (fsOs);
    power.prepare (fsOs);
    potGain.setTime (0.02f, (float) fsOs);
    outGain.setTime (0.02f, (float) sr);
    tmp.assign ((size_t) maxBlock, 0.0f);
    cab.prepare (sr, maxBlock);
    model = -1;
    configureModel (prm.type);
    reset();
}

void AmpChannel::reset()
{
    if (os) os->reset();
    for (auto& s : stages) s.reset();
    stack.reset();
    ssBass.reset(); ssMid.reset(); ssTreble.reset(); tight.reset(); brightShelf.reset(); outEq.reset();
    power.reset();
    cab.reset();
}

float AmpChannel::latencySamples() const { return os ? os->getLatencyInSamples() : 0.0f; }

void AmpChannel::configureModel (int m)
{
    m = juce::jlimit (0, kNumModels - 1, m);
    model = m;
    const auto& d = models()[m];
    numStages = d.stages;
    stackAfter = d.stackAfter;
    solidState = d.stack == 5;
    for (int i = 0; i < d.stages; ++i)
    {
        const auto& s = d.st[i];
        stages[i].configure (fsOs, s.gainDb, s.bias, s.hpHz, s.lpHz, s.cathHz, s.cathLoDb, s.shift);
    }
    switch (d.stack)
    {
        case 0: stack.setComponents (ToneStack::fender()); break;
        case 1: stack.setComponents (ToneStack::marshall()); break;
        case 2: stack.setComponents (ToneStack::vox()); break;
        case 3: stack.setComponents (ToneStack::modern()); break;
        case 4: stack.setComponents (ToneStack::mark()); break;
        default: break;
    }
    stack.set (-1, -1, -1);   // invalidate cache
    tight.highPass (fsOs, d.tightHz, 0.7);
    power.knee = d.pwrKnee;
    power.bias = d.pwrBias;
    lastBright = lastGain = lastPres = lastMaster = -1;
    for (auto& s : stages) s.reset();
    stack.reset();
}

void AmpChannel::setParams (const AmpParams& p)
{
    const bool modelChanged = p.type != model;
    prm = p;
    if (modelChanged) configureModel (p.type);
    updateFilters();
}

void AmpChannel::updateFilters()
{
    const auto& d = models()[model];
    if (solidState)
    {
        ssBass.lowShelf (fsOs, 120, 0.7, (prm.bass - 0.5f) * 24.0f);
        ssMid.peak (fsOs, 700, 0.7, (prm.middle - 0.5f) * 20.0f);
        ssTreble.highShelf (fsOs, 3200, 0.7, (prm.treble - 0.5f) * 24.0f);
    }
    else
        stack.set (prm.treble, prm.middle, prm.bass);

    const float brightKey = prm.bright ? prm.gain : -1.0f;
    if (differs (brightKey, lastBright))
    {
        lastBright = brightKey;
        if (prm.bright) brightShelf.highShelf (fsOs, d.brightHz, 0.7, d.brightDb * (1.0f - 0.7f * prm.gain));
        else            brightShelf.setBypass();
    }
    if (differs (prm.presence, lastPres) || differs (prm.master, lastMaster))
    {
        lastPres = prm.presence; lastMaster = prm.master;
        power.presence.highShelf (fsOs, d.presHz, 0.7, juce::jmap (prm.presence, -5.0f, 8.0f));
        power.resonance.peak (fsOs, d.resHz, 1.0, d.resDb * (0.6f + 0.8f * prm.master));
        const float driveDb = d.pwrDriveDb + (prm.master - 0.5f) * d.pwrRangeDb;
        power.drive = dbToGain (driveDb);
        power.makeup = 1.0f / std::pow (power.drive, 0.75f);
    }
    power.sagAmt = d.pwrSag * prm.sag * 2.0f;

    const float potDb = juce::jmap (prm.gain, d.potMinDb, d.potMaxDb);
    potGain.target = dbToGain (potDb);
    // mild loudness compensation of the gain pot keeps patches usable across the range
    outGain.target = dbToGain (prm.levelDb + d.outTrimDb - 0.25f * potDb);
}

void AmpChannel::process (float* data, int n)
{
    float* ch[] = { data };
    juce::dsp::AudioBlock<float> blk (ch, 1, (size_t) n);
    auto up = os->processSamplesUp (blk);
    float* x = up.getChannelPointer (0);
    const int N = (int) up.getNumSamples();

    for (int i = 0; i < N; ++i)
    {
        float v = tight.process (x[i]);
        v = brightShelf.process (v);
        if (solidState)
        {
            v *= potGain.next();
            v = ssTreble.process (ssMid.process (ssBass.process (v)));
            v = softClipN (v, 4.0f);            // op-amp rails
        }
        else
        {
            for (int s = 0; s < numStages; ++s)
            {
                v = stages[s].process (v);
                if (s == 0) v *= potGain.next();
                if (s == stackAfter) v = stack.process (v);
            }
            v *= 0.5f;                          // phase splitter drive
        }
        x[i] = power.process (v);
    }

    os->processSamplesDown (blk);
    cab.process (data, n);
    for (int i = 0; i < n; ++i)
        data[i] *= outGain.next();
}

} // namespace onyx::dsp
