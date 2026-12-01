// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The signal chain: reads the host parameters, runs every block in the user-defined order,
// crossfades blocks on/off and on type changes, keeps delay/reverb tails ringing.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "BlockDefs.h"
#include "../DSP/AmpModel.h"
#include "../DSP/Drive.h"
#include "../DSP/Dynamics.h"
#include "../DSP/EQ.h"
#include "../DSP/Modulation.h"
#include "../DSP/Delay.h"
#include "../DSP/Reverb.h"
#include "../DSP/Tuner.h"

namespace onyx
{
class RigEngine
{
public:
    void attach (juce::AudioProcessorValueTreeState& state);
    void prepare (double sampleRate, int maxBlock);
    void reset();
    /** buffer: channel 0 = guitar input; output written to all channels */
    void process (juce::AudioBuffer<float>& buffer, double hostBpm);
    /** message thread: rebuild cabinet IRs when needed */
    void serviceMessageThread();

    void setChain (const ChainOrder& o) { chain.store (packChain (o)); }
    ChainOrder getChain() const          { return unpackChain (chain.load()); }

    dsp::Cabinet& cabinet (int amp) { return amps[amp & 1].cabinet(); }
    dsp::Tuner tuner;

    std::atomic<float> inPeak { 0 }, outPeak { 0 }, compGr { 0 };
    std::atomic<float> currentBpm { 120 };
    std::atomic<bool> blockActive[kNumBlocks] {};

private:
    static constexpr int kSub = 32;
    struct Fade
    {
        float g = 0.0f;
        int type = -1;
        bool needsReset = false;
        /** returns (g0, g1) for this sub-block; handles fade-out -> type switch -> fade-in */
        void step (bool on, int reqType, float inc, float& g0, float& g1);
    };

    float slotValue (int block, int type, int slot) const;
    void fetchValues (int block, int type, float* out) const;
    void runNode (int node, float* L, float* R, int n, bool& stereo, const float* key, float bpm);
    void runAmpNode (float* L, float* R, int n, bool& stereo);
    template <typename Fn> void runFaded (int block, float* L, float* R, int n, bool& stereo, bool makesStereo, Fn&& fn);

    juce::AudioProcessorValueTreeState* apvts = nullptr;
    std::atomic<float>* onP[kNumBlocks] {};
    std::atomic<float>* typeP[kNumBlocks] {};
    std::atomic<float>* slotP[kNumPages][kMaxSlots] {};
    std::atomic<float>* gInput = nullptr, *gOutput = nullptr, *gHostSync = nullptr, *gTuner = nullptr, *gTunerMute = nullptr;

    double sr = 48000.0;
    int maxBlockSize = 512;
    std::atomic<uint64_t> chain { packChain (defaultChainOrder()) };
    Fade fades[kNumBlocks];

    dsp::Compressor comp;
    dsp::Drive od[2];
    dsp::Wah wah;
    dsp::AmpChannel amps[2];
    dsp::NoiseSuppressor ns;
    dsp::ParametricEq eq[2];
    dsp::FxUnit fx[3];
    dsp::StereoDelay dly[2];
    dsp::Reverb rev;
    dsp::Smoother fvGain, inGain, outGain, muteGain;

    juce::AudioBuffer<float> work, dry, ampBuf;
    std::vector<float> keyBuf;
};

} // namespace onyx
