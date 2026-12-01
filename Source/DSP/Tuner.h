// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Chromatic tuner: the audio thread writes a decimated copy of the input into a ring buffer;
// the UI thread runs the YIN pitch estimator on the latest window.
#pragma once

#include "DspCommon.h"
#include <atomic>

namespace onyx::dsp
{
class Tuner
{
public:
    struct Reading { bool valid = false; float hz = 0, cents = 0; int note = 0; /* MIDI */ float level = 0; };

    void prepare (double sampleRate);
    /** audio thread */
    void push (const float* x, int n) noexcept;
    /** UI thread */
    Reading analyse (float referenceA4 = 440.0f);
    static const char* noteName (int midi);

private:
    static constexpr int kRing = 8192, kWindow = 2048;
    double sr = 48000.0, dsr = 12000.0;
    int decim = 4, phase = 0;
    Biquad aa1, aa2;
    std::vector<float> ring = std::vector<float> (kRing, 0.0f);
    std::atomic<int> writePos { 0 };
    std::vector<float> win = std::vector<float> (kWindow), diff = std::vector<float> (kWindow / 2);
    float smoothedCents = 0;
    int lastNote = -1;
};
} // namespace onyx::dsp
