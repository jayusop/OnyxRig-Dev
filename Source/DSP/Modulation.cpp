// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Modulation.h"
#include "../Engine/BlockDefs.h"

namespace onyx::dsp
{
//==============================================================================
// Wah
void Wah::prepare (double sampleRate)
{
    sr = sampleRate;
    pos.setTime (0.012f, (float) sr);
    level.setTime (0.02f, (float) sr);
    direct.setTime (0.02f, (float) sr);
    for (auto& h : inHp) h.highPass (sr, 70.0);
    reset();
}

void Wah::reset() { for (auto& s : svf) s.reset(); for (auto& h : inHp) h.reset(); pos.reset (pos.target); }

void Wah::setParams (const WahParams& p)
{
    prm = p;
    switch (p.type)
    {
        case 0:  fLo = 350; fHi = 2200; qLo = 3.0f; qHi = 7.5f; lpMix = 0.25f; break;   // vintage
        case 1:  fLo = 300; fHi = 2600; qLo = 4.0f; qHi = 10.f; lpMix = 0.15f; break;   // modern
        case 2:  fLo = 450; fHi = 3300; qLo = 3.5f; qHi = 8.0f; lpMix = 0.05f; break;   // bright
        default: fLo = 250; fHi = 1800; qLo = 2.5f; qHi = 6.0f; lpMix = 0.45f; break;   // fat
    }
    pos.target = p.pedalMin + (p.pedalMax - p.pedalMin) * p.pedal;
    level.target = dbToGain (p.levelDb);
    direct.target = p.direct;
}

void Wah::process (float* L, float* R, int n, bool stereo)
{
    const float q = lerp (qLo, qHi, prm.resonance);
    float* io[2] = { L, R };
    const Smoother p0 = pos, l0 = level, d0 = direct;
    for (int c = 0; c < (stereo ? 2 : 1); ++c)
    {
        pos = p0; level = l0; direct = d0;
        float* x = io[c];
        for (int i = 0; i < n; ++i)
        {
            if ((i & 7) == 0) svf[c].set ((float) sr, expMap (pos.next(), fLo, fHi), q);
            else pos.next();
            const float in = x[i];
            svf[c].process (inHp[c].process (in));
            float y = svf[c].bp * 3.6f + svf[c].lp * lpMix;
            y = fastTanh (y * 0.7f) * 1.4286f;                      // inductor saturation
            const float d = direct.next();
            x[i] = (y * (1.0f - d) + in * d) * level.next();
        }
    }
}

//==============================================================================
// FX unit
void FxUnit::prepare (double sampleRate, int)
{
    sr = sampleRate;
    for (auto& d : dl) d.prepare ((int) (sr * 0.7));
    for (auto& s : sm) s.setTime (0.03f, (float) sr);
    type = -1;
    reset();
}

void FxUnit::reset()
{
    for (auto& d : dl) d.reset();
    for (auto& c : ap) for (auto& a : c) a.reset();
    for (auto& c : apState) for (auto& a : c) a = 0;
    for (auto& c : aux) for (auto& b : c) b.reset();
    for (auto& b : wetTone) b.reset();
    for (auto& s : svf) s.reset();
    fb[0] = fb[1] = 0; env = env2 = gainState = rampState = 0;
    hornPhase = drumPhase = 0; pitchPhase = 0; ff1 = ff2 = wasPos = false; sliceTime = 0;
    lfo.phase = 0; lfo2.phase = 0.25f;
}

void FxUnit::setParams (int newType, const float* values, float tempo)
{
    for (int i = 0; i < kMaxParams; ++i) v[i] = values[i];
    bpm = tempo;
    if (newType != type)
    {
        type = newType;
        reset();
        // per-type static filters
        for (int c = 0; c < 2; ++c)
        {
            switch (type)
            {
                case fxRotary:
                    aux[c][0].lowPass (sr, 800, 0.707); aux[c][1].lowPass (sr, 800, 0.707);     // drum (LR4)
                    aux[c][2].highPass (sr, 800, 0.707); aux[c][3].highPass (sr, 800, 0.707);   // horn
                    break;
                case fxOctave:
                    aux[c][0].lowPass (sr, 320, 0.8); aux[c][1].lowPass (sr, 320, 0.8);         // tracking filter
                    aux[c][2].highPass (sr, 60, 0.7);                                           // +1 oct DC removal
                    break;
                default: break;
            }
        }
        sm[0].reset (-1); sm[1].reset (-1);
    }
    // tone filters that depend on parameters
    for (int c = 0; c < 2; ++c)
    {
        switch (type)
        {
            case fxChorus:    wetTone[c].highShelf (sr, 2500, 0.7, v[4] / 50.0f * 9.0f); aux[c][0].lowPass (sr, 9000, 0.7); break;
            case fxDimension: wetTone[c].highShelf (sr, 2500, 0.7, v[2] / 50.0f * 9.0f); aux[c][0].lowPass (sr, 8000, 0.7); break;
            case fxOctave:    wetTone[c].lowPass (sr, expMap (0.5f + v[4] / 100.0f, 400.0f, 6000.0f), 0.7); break;
            case fxPitch:     wetTone[c].lowPass (sr, 12000, 0.7); break;
            default: break;
        }
    }
}

void FxUnit::process (float* L, float* R, int n)
{
    switch (type)
    {
        case fxChorus:    processChorus (L, R, n); break;
        case fxDimension: processDimension (L, R, n); break;
        case fxFlanger:   processFlanger (L, R, n); break;
        case fxPhaser:    processPhaser (L, R, n); break;
        case fxTremolo:   processTremolo (L, R, n); break;
        case fxVibrato:   processVibrato (L, R, n); break;
        case fxRotary:    processRotary (L, R, n); break;
        case fxUniV:      processUniV (L, R, n); break;
        case fxTouchWah:  processTouchWah (L, R, n); break;
        case fxOctave:    processOctave (L, R, n); break;
        case fxPitch:     processPitch (L, R, n); break;
        case fxSlowGear:  processSlowGear (L, R, n); break;
        case fxRingMod:   processRingMod (L, R, n); break;
        case fxSlicer:    processSlicer (L, R, n); break;
        default: break;
    }
}

// ---- CHORUS: two voices per side, BBD-style darkened wet path ---------------------------
void FxUnit::processChorus (float* L, float* R, int n)
{
    const float rate = v[0], depthMs = v[1] / 100.0f * 7.0f, pre = v[2], mix = v[3] / 100.0f, width = v[5] / 100.0f;
    lfo.setRate (rate, (float) sr);
    const float fsMs = (float) sr * 0.001f;
    const float norm = 1.0f / (1.0f + 0.35f * mix);
    for (int i = 0; i < n; ++i)
    {
        const float p = lfo.advance();
        const float inL = L[i], inR = R[i];
        dl[0].push (inL); dl[1].push (inR);
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            const float off = (float) c * 0.25f * width;
            const float m1 = 0.5f + 0.5f * Lfo::sine (p + off);
            const float m2 = 0.5f + 0.5f * Lfo::sine (p + off + 0.5f);
            const float w = 0.5f * (dl[c].read ((pre + depthMs * m1) * fsMs) + dl[c].read ((pre + 1.3f + depthMs * m2) * fsMs));
            out[c] = wetTone[c].process (aux[c][0].process (w));
        }
        // width also blends the wet signals across the sides
        const float wl = lerp (0.5f * (out[0] + out[1]), out[0], width);
        const float wr = lerp (0.5f * (out[0] + out[1]), out[1], width);
        L[i] = (inL + wl * mix) * norm;
        R[i] = (inR + wr * mix) * norm;
    }
}

// ---- DIMENSION: anti-phase pair with cross-mixing ------------------------------------
void FxUnit::processDimension (float* L, float* R, int n)
{
    static const float rates[4] = { 0.25f, 0.25f, 0.5f, 0.5f };
    static const float depths[4] = { 0.8f, 1.4f, 1.6f, 2.6f };
    const int mode = juce::jlimit (0, 3, (int) v[0]);
    const float mix = v[1] / 100.0f;
    lfo.setRate (rates[mode], (float) sr);
    const float fsMs = (float) sr * 0.001f;
    for (int i = 0; i < n; ++i)
    {
        const float p = lfo.advance();
        const float t = Lfo::tri (p);
        const float in = 0.5f * (L[i] + R[i]);
        dl[0].push (in);
        const float a = dl[0].read ((5.0f + depths[mode] * t) * fsMs);
        const float b = dl[0].read ((5.0f - depths[mode] * t) * fsMs);
        const float wa = wetTone[0].process (aux[0][0].process (a));
        const float wb = wetTone[1].process (aux[1][0].process (b));
        L[i] = L[i] + mix * (wa - 0.35f * wb) * 0.7f;
        R[i] = R[i] + mix * (wb - 0.35f * wa) * 0.7f;
    }
}

// ---- FLANGER --------------------------------------------------------------------------
void FxUnit::processFlanger (float* L, float* R, int n)
{
    const float depth = v[1] / 100.0f, manual = v[2] / 100.0f, res = v[3] / 100.0f * 0.92f, mix = v[4] / 100.0f, width = v[5] / 100.0f;
    lfo.setRate (v[0], (float) sr);
    const float fsMs = (float) sr * 0.001f;
    for (int i = 0; i < n; ++i)
    {
        const float p = lfo.advance();
        float* io[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            const float tri = Lfo::tri (p + (float) c * 0.5f * width);
            const float pos = clampf (manual + depth * 0.5f * tri, 0.0f, 1.0f);
            const float dMs = 0.15f + 7.0f * pos * pos;
            const float in = io[c][i];
            const float w = dl[c].read (dMs * fsMs);
            dl[c].push (in + fastTanh (w * res));
            io[c][i] = (in + w * mix) / (1.0f + 0.5f * mix);
        }
    }
}

// ---- PHASER ---------------------------------------------------------------------------
void FxUnit::processPhaser (float* L, float* R, int n)
{
    const int mode = juce::jlimit (0, 3, (int) v[0]);
    const int stages = mode == 0 ? 4 : (mode == 1 ? 8 : (mode == 2 ? 12 : 6));
    const float depth = v[2] / 100.0f, manual = v[3] / 100.0f, res = v[4] / 100.0f * 0.85f, step = v[5] / 100.0f, mix = v[6] / 100.0f;
    lfo.setRate (v[1], (float) sr);
    const float stereoOff = mode == 3 ? 0.5f : 0.15f;
    for (int i = 0; i < n; ++i)
    {
        float p = lfo.advance();
        if (step > 0.0f)
        {
            const float steps = 2.0f + (1.0f - step) * 30.0f;
            p = std::floor (p * steps) / steps;
        }
        float* io[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            float m = 0.5f + 0.5f * Lfo::sine (p + (float) c * stereoOff);
            if (step > 0.0f) { sm[c].setTime (0.003f, (float) sr); sm[c].target = m; m = sm[c].next(); }
            const float pos = clampf (manual + depth * (m - 0.5f), 0.0f, 1.0f);
            const float f = expMap (pos, 180.0f, 5000.0f);
            const float t = std::tan (kPi * f / (float) sr);
            const float a = (t - 1.0f) / (t + 1.0f);
            const float in = io[c][i];
            float y = in + fb[c] * res;
            for (int s = 0; s < stages; ++s)
            {
                // first-order allpass: y = a*x + z; z = x - a*y
                const float out = a * y + apState[c][s];
                apState[c][s] = y - a * out;
                y = out;
            }
            fb[c] = y;
            io[c][i] = (in + y * mix) / (1.0f + mix);
        }
    }
}

// ---- TREMOLO --------------------------------------------------------------------------
void FxUnit::processTremolo (float* L, float* R, int n)
{
    const float depth = v[1] / 100.0f, wave = v[2] / 100.0f;
    const bool pan = v[3] >= 0.5f;
    lfo.setRate (v[0], (float) sr);
    sm[2].setTime (0.0015f, (float) sr);
    for (int i = 0; i < n; ++i)
    {
        const float p = lfo.advance();
        const float s = Lfo::sine (p);
        const float sq = s >= 0.0f ? 1.0f : -1.0f;
        sm[2].target = lerp (s, sq, wave);
        const float m = 0.5f + 0.5f * sm[2].next();
        if (pan)
        {
            const float gl = 1.0f - depth * m, gr = 1.0f - depth * (1.0f - m);
            L[i] *= gl; R[i] *= gr;
        }
        else
        {
            const float g = 1.0f - depth * m;
            L[i] *= g; R[i] *= g;
        }
    }
}

// ---- VIBRATO --------------------------------------------------------------------------
void FxUnit::processVibrato (float* L, float* R, int n)
{
    const float depthMs = v[1] / 100.0f * 3.5f;
    const float rise = v[2] / 100.0f * 3.0f;
    lfo.setRate (v[0], (float) sr);
    const float fsMs = (float) sr * 0.001f;
    const float rampInc = rise > 0.01f ? 1.0f / (rise * (float) sr) : 1.0f;
    for (int i = 0; i < n; ++i)
    {
        rampState = std::min (1.0f, rampState + rampInc);
        const float p = lfo.advance();
        const float d = 1.0f + depthMs * rampState * (0.5f + 0.5f * Lfo::sine (p));
        dl[0].push (L[i]); dl[1].push (R[i]);
        L[i] = dl[0].read (d * fsMs + 2.0f);
        R[i] = dl[1].read (d * fsMs + 2.0f);
    }
}

// ---- ROTARY SPEAKER -------------------------------------------------------------------
void FxUnit::processRotary (float* L, float* R, int n)
{
    const bool fast = v[0] >= 0.5f;
    const float slowHz = v[1], fastHz = v[2], rise = v[3] / 100.0f, drive = v[4] / 100.0f, bal = v[5] / 50.0f;
    const float hornTarget = fast ? fastHz : slowHz;
    const float drumTarget = fast ? fastHz * 0.9f : slowHz * 0.85f;
    const float hornCoef = tauCoef (0.25f + 1.6f * rise, (float) sr);
    const float drumCoef = tauCoef (0.8f + 4.5f * rise, (float) sr);
    const float fsMs = (float) sr * 0.001f;
    const float hornLevel = std::min (1.0f, 1.0f + bal), drumLevel = std::min (1.0f, 1.0f - bal);
    for (int i = 0; i < n; ++i)
    {
        hornSpeed += (hornTarget - hornSpeed) * hornCoef;
        drumSpeed += (drumTarget - drumSpeed) * drumCoef;
        hornPhase += hornSpeed / (float) sr; if (hornPhase >= 1.0f) hornPhase -= 1.0f;
        drumPhase += drumSpeed / (float) sr; if (drumPhase >= 1.0f) drumPhase -= 1.0f;

        float in = 0.5f * (L[i] + R[i]);
        if (drive > 0.0f) in = fastTanh (in * (1.0f + drive * 6.0f)) / (1.0f + drive * 2.0f);
        const float lo = aux[0][1].process (aux[0][0].process (in));
        const float hi = aux[0][3].process (aux[0][2].process (in));
        dl[0].push (hi);
        dl[1].push (lo);
        const float hs = Lfo::sine (hornPhase), hc = Lfo::sine (hornPhase + 0.25f);
        const float ds = Lfo::sine (drumPhase), dc = Lfo::sine (drumPhase + 0.25f);
        // two virtual mics at 90 degrees: Doppler (delay) + amplitude + directivity
        const float hornL = dl[0].read ((1.2f + 0.35f * hs) * fsMs) * (0.75f + 0.25f * hc);
        const float hornR = dl[0].read ((1.2f + 0.35f * hc) * fsMs) * (0.75f - 0.25f * hs);
        const float drumL = dl[1].read ((1.0f + 0.12f * ds) * fsMs) * (0.85f + 0.15f * dc);
        const float drumR = dl[1].read ((1.0f + 0.12f * dc) * fsMs) * (0.85f - 0.15f * ds);
        L[i] = hornL * hornLevel + drumL * drumLevel;
        R[i] = hornR * hornLevel + drumR * drumLevel;
    }
}

// ---- UNI-V: 4 staggered allpass stages swept by a lamp-shaped LFO ------------------------
void FxUnit::processUniV (float* L, float* R, int n)
{
    static const float spread[4] = { 1.0f, 2.2f, 4.7f, 10.0f };   // staggered capacitor values
    const float depth = v[1] / 100.0f, intensity = v[3] / 100.0f;
    const bool vib = v[2] >= 0.5f;
    lfo.setRate (v[0], (float) sr);
    for (int i = 0; i < n; ++i)
    {
        const float p = lfo.advance();
        float s = 0.5f + 0.5f * Lfo::sine (p);
        s = s * s * (3.0f - 2.0f * s);           // lamp/LDR response: slow at extremes
        const float base = expMap (0.25f + 0.6f * depth * s, 60.0f, 900.0f);
        float* io[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            const float in = io[c][i];
            float y = in + fb[c] * 0.25f * intensity;
            for (int k = 0; k < 4; ++k)
            {
                const float f = std::min (base * spread[k], 0.45f * (float) sr);
                const float t = std::tan (kPi * f / (float) sr);
                const float a = (t - 1.0f) / (t + 1.0f);
                const float out = a * y + apState[c][k];
                apState[c][k] = y - a * out;
                y = out;
            }
            fb[c] = y;
            io[c][i] = vib ? y : 0.5f * (in + y) * 1.2f;
        }
    }
}

// ---- TOUCH WAH ------------------------------------------------------------------------
void FxUnit::processTouchWah (float* L, float* R, int n)
{
    const bool down = v[0] >= 0.5f;
    const float sens = v[1] / 100.0f, freq = v[2] / 100.0f, peak = v[3] / 100.0f, decay = v[4] / 100.0f, mix = v[5] / 100.0f;
    const float atk = tauCoef (0.002f, (float) sr), rel = tauCoef (0.03f + decay * 0.6f, (float) sr);
    const float q = 1.0f + peak * 11.0f;
    for (int i = 0; i < n; ++i)
    {
        const float a = std::abs (0.5f * (L[i] + R[i]));
        env += (a - env) * (a > env ? atk : rel);
        const float e = clampf (env * (2.0f + sens * 40.0f), 0.0f, 1.0f);
        const float pos = clampf (down ? freq + (1.0f - freq) * (1.0f - e) : freq + (1.0f - freq) * e, 0.0f, 1.0f);
        if ((i & 7) == 0)
            for (auto& s : svf) s.set ((float) sr, expMap (pos, 220.0f, 3200.0f), q);
        float* io[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            const float in = io[c][i];
            svf[c].process (in);
            // band-pass normalised to unity at the centre (bp / q), then a modest resonance lift
            const float w = svf[c].bp * (1.4f + 1.2f * peak) / q + svf[c].lp * 0.15f;
            io[c][i] = in * (1.0f - mix) + w * mix;
        }
    }
}

// ---- OCTAVE (analog-style flip-flop divider) --------------------------------------------
void FxUnit::processOctave (float* L, float* R, int n)
{
    const float o1 = v[0] / 100.0f, o2 = v[1] / 100.0f, up = v[2] / 100.0f, dir = v[3] / 100.0f;
    const float atk = tauCoef (0.003f, (float) sr), rel = tauCoef (0.06f, (float) sr);
    for (int i = 0; i < n; ++i)
    {
        const float in = 0.5f * (L[i] + R[i]);
        const float tr = aux[0][1].process (aux[0][0].process (in));
        const float a = std::abs (in);
        env += (a - env) * (a > env ? atk : rel);
        // Schmitt trigger on the tracking filter output, relative to the envelope
        const float hyst = env * 0.08f + 1.0e-5f;
        if (! wasPos && tr > hyst)  { wasPos = true; ff1 = ! ff1; if (ff1) ff2 = ! ff2; }
        else if (wasPos && tr < -hyst) wasPos = false;
        const float s1 = ff1 ? 1.0f : -1.0f, s2 = ff2 ? 1.0f : -1.0f;
        const float sub1 = tr * s1 * 1.8f;
        const float sub2 = tr * s2 * 1.8f;
        const float upper = aux[0][2].process (std::abs (in) * 1.6f);
        const float wet = wetTone[0].process (sub1 * o1 + sub2 * o2 + upper * up);
        L[i] = L[i] * dir + wet;
        R[i] = R[i] * dir + wet;
    }
}

// ---- PITCH SHIFTER (dual crossfaded read heads) -----------------------------------------
void FxUnit::processPitch (float* L, float* R, int n)
{
    const float ratio = std::pow (2.0f, (v[0] + v[1] / 100.0f) / 12.0f);
    const float mix = v[2] / 100.0f, dir = v[3] / 100.0f, pre = v[4] * 0.001f * (float) sr;
    const float window = (ratio < 1.0f ? 0.070f : 0.045f) * (float) sr;
    const float inc = (1.0f - ratio) / window;
    for (int i = 0; i < n; ++i)
    {
        pitchPhase += inc;
        pitchPhase -= std::floor (pitchPhase);
        const float p2 = pitchPhase + 0.5f - std::floor (pitchPhase + 0.5f);
        const float w1 = std::sin (kPi * pitchPhase), w2 = std::sin (kPi * p2);
        float* io[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            const float in = io[c][i];
            dl[c].push (in);
            const float y = dl[c].read (pre + 2.0f + pitchPhase * window) * w1 * w1
                          + dl[c].read (pre + 2.0f + p2 * window) * w2 * w2;
            io[c][i] = in * dir + wetTone[c].process (y) * mix;
        }
    }
}

// ---- SLOW GEAR (auto swell) -----------------------------------------------------------
void FxUnit::processSlowGear (float* L, float* R, int n)
{
    const float th = dbToGain (-20.0f - v[0] * 0.45f);
    const float riseInc = 1.0f / std::max (1.0f, v[1] * 0.001f * (float) sr);
    const float lvl = dbToGain (v[2]);
    const float atk = tauCoef (0.001f, (float) sr), rel = tauCoef (0.05f, (float) sr);
    for (int i = 0; i < n; ++i)
    {
        const float a = std::max (std::abs (L[i]), std::abs (R[i]));
        env += (a - env) * (a > env ? atk : rel);
        // slow reference envelope: a new note is a jump well above it
        env2 += (env - env2) * tauCoef (0.15f, (float) sr);
        if (env > th && env > env2 * 2.0f + th * 0.5f && gainState > 0.5f) rampState = 0.0f;   // retrigger
        if (env < th * 0.5f) rampState = 0.0f;
        rampState = std::min (1.0f, rampState + riseInc);
        gainState = rampState;
        const float g = rampState * rampState * lvl;
        L[i] *= g; R[i] *= g;
    }
}

// ---- RING MOD -------------------------------------------------------------------------
void FxUnit::processRingMod (float* L, float* R, int n)
{
    lfo.setRate (v[0], (float) sr);
    const float wet = v[1] / 100.0f, dir = v[2] / 100.0f;
    for (int i = 0; i < n; ++i)
    {
        const float s = Lfo::sine (lfo.advance());
        L[i] = L[i] * dir + L[i] * s * wet;
        R[i] = R[i] * dir + R[i] * s * wet;
    }
}

// ---- SLICER ---------------------------------------------------------------------------
void FxUnit::processSlicer (float* L, float* R, int n)
{
    static const uint16_t patterns[8] = { 0xAAAA, 0xEEEE, 0xB6B6, 0xF0F0, 0xCCCC, 0xDB6D, 0x9249, 0xE4E4 };
    static const float stepBeats[5] = { 1.0f, 0.5f, 0.25f, 1.0f / 3.0f, 1.0f / 6.0f };
    const int pat = juce::jlimit (0, 7, (int) v[0]);
    const int rateIdx = juce::jlimit (0, 4, (int) v[1]);
    const float depth = v[2] / 100.0f;
    const float smooth = tauCoef (0.0008f + v[3] / 100.0f * 0.02f, (float) sr);
    const float stepLen = stepBeats[rateIdx] * 60.0f / std::max (20.0f, bpm) * (float) sr;
    for (int i = 0; i < n; ++i)
    {
        sliceTime += 1.0f;
        if (sliceTime >= stepLen * 16.0f) sliceTime -= stepLen * 16.0f;
        const int step = (int) (sliceTime / stepLen) & 15;
        const float inStep = sliceTime - std::floor (sliceTime / stepLen) * stepLen;
        const bool onBit = ((patterns[pat] >> (15 - step)) & 1) != 0 && inStep < stepLen * 0.85f;
        const float target = onBit ? 1.0f : 1.0f - depth;
        gainState += (target - gainState) * smooth;
        L[i] *= gainState; R[i] *= gainState;
    }
}

} // namespace onyx::dsp
