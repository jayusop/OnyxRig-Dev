// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Tube amp model: oversampled cascade of triode stages with grid-conduction bias shift,
// analytic passive tone stack (discretised RC network), push-pull power amp with supply sag,
// presence/resonance feedback shaping and output transformer; followed by the cabinet.
#pragma once

#include "DspCommon.h"
#include "Cabinet.h"
#include <juce_dsp/juce_dsp.h>

namespace onyx::dsp
{
/** Passive "TMB" tone stack (Fender/Marshall topology) solved analytically and discretised with the
    bilinear transform (after D. Yeh & J. O. Smith). Runs in double precision. */
class ToneStack
{
public:
    struct Components { double R1, R2, R3, R4, C1, C2, C3; };
    static Components fender()   { return { 250e3, 1e6, 25e3, 56e3, 250e-12, 20e-9, 20e-9 }; }
    static Components marshall() { return { 220e3, 1e6, 22e3, 33e3, 470e-12, 22e-9, 22e-9 }; }
    static Components vox()      { return { 1e6, 1e6, 10e3, 100e3, 50e-12, 22e-9, 22e-9 }; }
    static Components modern()   { return { 250e3, 1e6, 25e3, 47e3, 500e-12, 22e-9, 22e-9 }; }
    static Components mark()     { return { 250e3, 250e3, 10e3, 100e3, 470e-12, 47e-9, 22e-9 }; }

    void setComponents (const Components& c) { comp = c; makeup = 1.0; makeup = 1.0 / std::max (1e-4, magnitudeAt (1000.0, 0.5, 0.5, 0.5)); }
    void prepare (double sampleRate) { fs = sampleRate; reset(); }
    void reset() { z[0] = z[1] = z[2] = 0; }
    void set (double treble, double middle, double bass);
    inline float process (float xf) noexcept
    {
        const double x = xf;
        const double y = b[0] * x + z[0];
        z[0] = b[1] * x - a[1] * y + z[1];
        z[1] = b[2] * x - a[2] * y + z[2];
        z[2] = b[3] * x - a[3] * y;
        return (float) (y * makeup);
    }
    /** analog magnitude at frequency f for pot settings (0..1) */
    double magnitudeAt (double f, double t, double m, double l) const;

private:
    void analog (double t, double m, double l, double* B, double* A) const;
    Components comp = fender();
    double fs = 48000.0, makeup = 1.0;
    double b[4] { 1, 0, 0, 0 }, a[4] { 1, 0, 0, 0 }, z[3] { 0, 0, 0 };
    double lastT = -1, lastM = -1, lastL = -1;
};

//==============================================================================
/** One common-cathode triode gain stage */
struct TriodeStage
{
    float gain = 10.0f, bias = 0.0f, shiftAmt = 0.3f;
    float shift = 0.0f, shiftAtk = 0.01f, shiftRel = 0.0005f;
    float dcRef = 0.0f;
    OnePole coupling, cathode, miller;

    static inline float curve (float v) noexcept
    {
        // grid conduction (positive) saturates hard and early, cutoff (negative) softer and later
        return v >= 0.0f ? softClipN (v, 2.2f) : -1.7f * fastTanh (-v * (1.0f / 1.7f));
    }

    void configure (double fsOs, float gainDb, float biasV, float hpHz, float lpHz, float cathodeHz, float cathodeLoDb, float shiftAmount)
    {
        gain = dbToGain (gainDb); bias = biasV; shiftAmt = shiftAmount;
        coupling.highPass (fsOs, hpHz);
        miller.lowPass (fsOs, lpHz);
        cathode.lowShelf (fsOs, cathodeHz, dbToGain (cathodeLoDb));
        shiftAtk = tauCoef (0.004f, (float) fsOs);
        shiftRel = tauCoef (0.120f, (float) fsOs);
        dcRef = curve (bias);
    }
    void reset() { coupling.reset(); cathode.reset(); miller.reset(); shift = 0.0f; }

    inline float process (float x) noexcept
    {
        x = coupling.process (x);
        const float v = x * gain + bias - shift;
        // coupling-capacitor charging on grid conduction shifts the bias (blocking distortion)
        const float drive = v > 0.0f ? v * shiftAmt : 0.0f;
        shift += (drive - shift) * (drive > shift ? shiftAtk : shiftRel);
        float y = curve (v) - dcRef;
        y = cathode.process (y);
        y = miller.process (y);
        return -y;   // phase inversion of a common-cathode stage
    }
};

/** Push-pull pentode power amp with supply sag */
struct PowerAmp
{
    float drive = 1.0f, knee = 2.5f, bias = 0.15f, sagAmt = 0.4f, env = 0.0f, envAtk = 0.0f, envRel = 0.0f, makeup = 1.0f;
    Biquad resonance, presence;
    OnePole xfmrHp, xfmrLp;

    static inline float half (float u, float knee) noexcept
    {
        // tube half: soft cutoff below zero, saturation above
        return u >= 0.0f ? softClipN (u, knee) : 0.35f * (std::exp (u * (1.0f / 0.35f)) - 1.0f);
    }

    void prepare (double fsOs)
    {
        envAtk = tauCoef (0.003f, (float) fsOs);
        envRel = tauCoef (0.180f, (float) fsOs);
        xfmrHp.highPass (fsOs, 45.0);
        xfmrLp.lowPass (fsOs, 13000.0);
    }
    void reset() { env = 0; resonance.reset(); presence.reset(); xfmrHp.reset(); xfmrLp.reset(); }

    inline float process (float x) noexcept
    {
        x = resonance.process (x);
        const float h = 1.0f / (1.0f + sagAmt * env);         // supply droop under load
        const float v = x * drive * h;
        const float y = (half (v + bias, knee) - half (-v + bias, knee)) * 0.5f;
        const float a = std::abs (y);
        env += (a - env) * (a > env ? envAtk : envRel);
        float o = presence.process (y * makeup);
        o = xfmrLp.process (xfmrHp.process (o));
        return o;
    }
};

//==============================================================================
struct AmpParams
{
    int type = 0;
    float gain = 0.5f, bass = 0.5f, middle = 0.5f, treble = 0.5f, presence = 0.5f, master = 0.5f;
    float levelDb = 0.0f, sag = 0.4f;
    bool bright = false;
};

/** One amp channel: mono in -> mono out (cabinet included) */
class AmpChannel
{
public:
    static constexpr int kNumModels = 11;
    static int defaultCabFor (int model);

    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParams (const AmpParams& p);
    void setCab (const CabSettings& c) { cab.request (c); }
    void process (float* data, int n);
    float latencySamples() const;
    Cabinet& cabinet() { return cab; }
    struct ModelDef;

private:
    void configureModel (int model);
    void updateFilters();

    double sr = 48000.0, fsOs = 192000.0;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    AmpParams prm;
    int model = -1;
    int numStages = 0, stackAfter = 0;
    TriodeStage stages[5];
    ToneStack stack;
    bool solidState = false;
    Biquad ssBass, ssMid, ssTreble;
    Biquad tight, brightShelf, outEq;
    PowerAmp power;
    Smoother potGain, outGain;
    float lastBright = -1, lastGain = -1, lastPres = -1, lastMaster = -1;
    Cabinet cab;
    std::vector<float> tmp;
};

} // namespace onyx::dsp
