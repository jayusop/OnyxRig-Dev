// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Pedal wah and the multi-type FX unit (chorus, dimension, flanger, phaser, tremolo, vibrato,
// rotary, uni-v, touch wah, octave, pitch shift, slow gear, ring mod, slicer).
#pragma once

#include "DspCommon.h"

namespace onyx::dsp
{
struct WahParams
{
    int type = 0;
    float pedal = 0.5f, pedalMin = 0.0f, pedalMax = 1.0f, resonance = 0.5f, levelDb = 0.0f, direct = 0.0f;
};

class Wah
{
public:
    void prepare (double sampleRate);
    void reset();
    void setParams (const WahParams& p);
    void process (float* L, float* R, int n, bool stereo);

private:
    double sr = 48000.0;
    WahParams prm;
    Svf svf[2];
    OnePole inHp[2];
    Smoother pos, level, direct;
    float fLo = 350, fHi = 2200, qLo = 3, qHi = 8, lpMix = 0.25f;
};

//==============================================================================
class FxUnit
{
public:
    static constexpr int kMaxParams = 8;
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParams (int type, const float* values, float bpm);
    void process (float* L, float* R, int n);       // always stereo out (L and R valid)

private:
    void processChorus (float* L, float* R, int n);
    void processDimension (float* L, float* R, int n);
    void processFlanger (float* L, float* R, int n);
    void processPhaser (float* L, float* R, int n);
    void processTremolo (float* L, float* R, int n);
    void processVibrato (float* L, float* R, int n);
    void processRotary (float* L, float* R, int n);
    void processUniV (float* L, float* R, int n);
    void processTouchWah (float* L, float* R, int n);
    void processOctave (float* L, float* R, int n);
    void processPitch (float* L, float* R, int n);
    void processSlowGear (float* L, float* R, int n);
    void processRingMod (float* L, float* R, int n);
    void processSlicer (float* L, float* R, int n);

    double sr = 48000.0;
    int type = -1;
    float v[kMaxParams] {};
    float bpm = 120.0f;

    DelayLine dl[2];
    Lfo lfo, lfo2;
    Smoother sm[4];               // generic per-sample smoothers (delay times, depth...)
    Biquad wetTone[2], aux[2][4];
    OnePole ap[2][12];
    float apState[2][12] {};
    float fb[2] {};
    float env = 0, env2 = 0, gainState = 0, rampState = 0;
    float hornPhase = 0, drumPhase = 0, hornSpeed = 0, drumSpeed = 0;
    float pitchPhase = 0;
    bool ff1 = false, ff2 = false, wasPos = false;
    float sliceTime = 0;
    Svf svf[2];
    Rng rng;
};

} // namespace onyx::dsp
