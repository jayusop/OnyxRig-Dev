// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Speaker cabinet: zero-latency partitioned convolution. Built-in cabinets are synthesised
// as minimum-phase impulse responses from speaker / enclosure / microphone models
// (resonance, cone break-up, mic proximity, position and distance, room); user IRs (WAV/AIFF)
// can be loaded instead.
#pragma once

#include "DspCommon.h"
#include <juce_dsp/juce_dsp.h>
#include <atomic>

namespace onyx::dsp
{
struct CabSettings
{
    enum { kNumBuiltIn = 8, kUserIr = 8, kOff = 9 };
    int cab = 5, mic = 0;
    float pos = 0.3f, dist = 0.1f, room = 0.15f;
};

class Cabinet
{
public:
    Cabinet();
    void prepare (double sampleRate, int maxBlock);
    void reset();

    /** audio thread: cheap, lock-free */
    void request (const CabSettings& s) noexcept;
    /** message thread: (re)builds and loads the IR when the settings changed. Returns true if it loaded one. */
    bool service();
    /** message thread */
    void setUserIr (const juce::File& f);
    juce::File getUserIr() const;

    void process (float* data, int n) noexcept;

    /** builds a built-in cabinet IR (also used by the tools) */
    static juce::AudioBuffer<float> buildIr (const CabSettings& s, double sampleRate);

private:
    double sr = 48000.0;
    int maxBlockSize = 512;
    juce::dsp::Convolution conv { juce::dsp::Convolution::NonUniform { 256 } };
    std::atomic<int> reqCab { 5 }, reqMic { 0 }, reqPos { 30 }, reqDist { 10 }, reqRoom { 15 };
    std::atomic<uint32_t> reqVersion { 1 };
    uint32_t builtVersion = 0;
    std::atomic<bool> active { false }, prepared { false };
    juce::File userIr;
    juce::File loadedUserIr;
    mutable juce::SpinLock userLock;
    std::atomic<bool> userChanged { false };
    float fade = 0.0f;
};

} // namespace onyx::dsp
