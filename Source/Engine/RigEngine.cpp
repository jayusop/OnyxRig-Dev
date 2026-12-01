// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "RigEngine.h"

namespace onyx
{
void RigEngine::attach (juce::AudioProcessorValueTreeState& state)
{
    apvts = &state;
    for (int b = 0; b < kNumPages; ++b)
    {
        if (b < kNumBlocks)
        {
            onP[b] = state.getRawParameterValue (onId (b));
            typeP[b] = hasTypeParam (b) ? state.getRawParameterValue (typeId (b)) : nullptr;
        }
        for (int s = 0; s < maxParams (b); ++s)
            slotP[b][s] = state.getRawParameterValue (slotId (b, s));
    }
    gInput = state.getRawParameterValue (gid::input);
    gOutput = state.getRawParameterValue (gid::output);
    gHostSync = state.getRawParameterValue (gid::hostSync);
    gTuner = state.getRawParameterValue (gid::tuner);
    gTunerMute = state.getRawParameterValue (gid::tunerMute);
}

void RigEngine::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxBlockSize = std::max (maxBlock, kSub);
    work.setSize (2, kSub);
    dry.setSize (2, kSub);
    ampBuf.setSize (2, kSub);
    keyBuf.assign ((size_t) kSub, 0.0f);

    comp.prepare (sr);
    for (auto& o : od) o.prepare (sr, kSub);
    wah.prepare (sr);
    for (auto& a : amps) a.prepare (sr, kSub);
    ns.prepare (sr);
    for (auto& e : eq) e.prepare (sr);
    for (auto& f : fx) f.prepare (sr, kSub);
    for (auto& d : dly) d.prepare (sr);
    rev.prepare (sr);
    tuner.prepare (sr);
    for (auto* s : { &fvGain, &inGain, &outGain, &muteGain }) s->setTime (0.02f, (float) sr);
    muteGain.reset (1.0f);
    for (auto& f : fades) { f.g = 0; f.type = -1; f.needsReset = false; }
    serviceMessageThread();
}

void RigEngine::reset()
{
    comp.reset();
    for (auto& o : od) o.reset();
    wah.reset();
    for (auto& a : amps) a.reset();
    ns.reset();
    for (auto& e : eq) e.reset();
    for (auto& f : fx) f.reset();
    for (auto& d : dly) d.reset();
    rev.reset();
}

void RigEngine::serviceMessageThread()
{
    for (auto& a : amps) a.cabinet().service();
}

//==============================================================================
float RigEngine::slotValue (int block, int type, int slot) const
{
    const auto* spec = paramSpec (block, type, slot);
    if (spec == nullptr || slotP[block][slot] == nullptr) return 0.0f;
    return spec->toValue (slotP[block][slot]->load (std::memory_order_relaxed));
}

void RigEngine::fetchValues (int block, int type, float* out) const
{
    for (int s = 0; s < kMaxSlots; ++s)
        out[s] = slotValue (block, type, s);
}

void RigEngine::Fade::step (bool on, int reqType, float inc, float& g0, float& g1)
{
    g0 = g;
    if (type < 0) { type = reqType; needsReset = true; }
    if (reqType != type)
    {
        if (g > 0.0f) g = std::max (0.0f, g - inc);         // fade out, then switch
        if (g <= 0.0f) { type = reqType; needsReset = true; }
    }
    else
        g = on ? std::min (1.0f, g + inc) : std::max (0.0f, g - inc);
    g1 = g;
}

template <typename Fn>
void RigEngine::runFaded (int block, float* L, float* R, int n, bool& stereo, bool makesStereo, Fn&& fn)
{
    const bool on = onP[block]->load (std::memory_order_relaxed) >= 0.5f;
    const int reqType = typeP[block] ? (int) typeP[block]->load (std::memory_order_relaxed) : 0;
    float g0, g1;
    fades[block].step (on, reqType, (float) n / (0.012f * (float) sr), g0, g1);
    blockActive[block].store (g1 > 0.0f, std::memory_order_relaxed);
    if (g0 <= 0.0f && g1 <= 0.0f) return;

    if (makesStereo && ! stereo)
    {
        std::copy (L, L + n, R);
        stereo = true;
    }
    const int type = fades[block].type;
    if (g0 >= 1.0f && g1 >= 1.0f)
    {
        fn (type, L, R, n, stereo);
        return;
    }
    float* d[2] = { dry.getWritePointer (0), dry.getWritePointer (1) };
    std::copy (L, L + n, d[0]);
    if (stereo) std::copy (R, R + n, d[1]);
    fn (type, L, R, n, stereo);
    for (int i = 0; i < n; ++i)
    {
        const float g = g0 + (g1 - g0) * ((float) (i + 1) / (float) n);
        L[i] = d[0][i] + (L[i] - d[0][i]) * g;
        if (stereo) R[i] = d[1][i] + (R[i] - d[1][i]) * g;
    }
}

void RigEngine::runAmpNode (float* L, float* R, int n, bool& stereo)
{
    float g0[2], g1[2];
    bool any = false;
    for (int a = 0; a < 2; ++a)
    {
        const int b = bAmp1 + a;
        const bool on = onP[b]->load (std::memory_order_relaxed) >= 0.5f;
        fades[b].step (on, (int) typeP[b]->load (std::memory_order_relaxed), (float) n / (0.015f * (float) sr), g0[a], g1[a]);
        blockActive[b].store (g1[a] > 0.0f, std::memory_order_relaxed);
        any = any || g0[a] > 0.0f || g1[a] > 0.0f;
    }
    if (! any) return;

    const float bal = slotValue (bPatch, 0, psAmpMix) / 100.0f;        // -1 (AMP1) .. +1 (AMP2)
    const float balGain[2] = { std::min (1.0f, 1.0f - bal), std::min (1.0f, 1.0f + bal) };

    float* mono = ampBuf.getWritePointer (0);
    float* outL = work.getWritePointer (0);
    float* outR = work.getWritePointer (1);
    std::fill (outL, outL + n, 0.0f);
    std::fill (outR, outR + n, 0.0f);

    for (int a = 0; a < 2; ++a)
    {
        if (g0[a] <= 0.0f && g1[a] <= 0.0f) continue;
        const int b = bAmp1 + a;
        const int type = fades[b].type;
        float v[kMaxSlots];
        fetchValues (b, type, v);
        dsp::AmpParams p;
        p.type = type;
        p.gain = v[0] / 100.0f; p.bass = v[1] / 100.0f; p.middle = v[2] / 100.0f; p.treble = v[3] / 100.0f;
        p.presence = v[4] / 100.0f; p.master = v[5] / 100.0f; p.levelDb = v[6]; p.bright = v[7] >= 0.5f; p.sag = v[8] / 100.0f;
        if (fades[b].needsReset) { amps[a].reset(); fades[b].needsReset = false; }
        amps[a].setParams (p);
        dsp::CabSettings cs;
        cs.cab = (int) v[9]; cs.mic = (int) v[10]; cs.pos = v[11] / 100.0f; cs.dist = v[12] / 100.0f; cs.room = v[13] / 100.0f;
        amps[a].setCab (cs);

        for (int i = 0; i < n; ++i) mono[i] = stereo ? 0.5f * (L[i] + R[i]) : L[i];
        amps[a].process (mono, n);

        const float pan = v[14] / 100.0f;
        const float pl = std::min (1.0f, 1.0f - pan), pr = std::min (1.0f, 1.0f + pan);
        const float both = (g1[0] > 0.0f && g1[1] > 0.0f) ? 0.7071f : 1.0f;
        for (int i = 0; i < n; ++i)
        {
            const float g = (g0[a] + (g1[a] - g0[a]) * ((float) (i + 1) / (float) n)) * balGain[a] * both;
            outL[i] += mono[i] * g * pl;
            outR[i] += mono[i] * g * pr;
        }
    }
    // dry signal only while both amps are fading (e.g. turning the only amp off)
    for (int i = 0; i < n; ++i)
    {
        const float t = (float) (i + 1) / (float) n;
        const float ga = g0[0] + (g1[0] - g0[0]) * t, gb = g0[1] + (g1[1] - g0[1]) * t;
        const float dw = juce::jlimit (0.0f, 1.0f, 1.0f - ga - gb);
        const float dl = L[i], dr = stereo ? R[i] : L[i];
        L[i] = outL[i] + dl * dw;
        R[i] = outR[i] + dr * dw;
    }
    stereo = true;
}

void RigEngine::runNode (int node, float* L, float* R, int n, bool& stereo, const float* key, float bpm)
{
    float v[kMaxSlots];
    switch (node)
    {
        case nComp:
            runFaded (bComp, L, R, n, stereo, false, [&] (int type, float* l, float* r, int len, bool st)
            {
                fetchValues (bComp, type, v);
                if (fades[bComp].needsReset) { comp.reset(); fades[bComp].needsReset = false; }
                dsp::CompParams p { type, v[0] / 100.0f, v[1] / 100.0f, v[2] / 100.0f, v[3] / 50.0f, v[4], v[5] / 100.0f };
                comp.setParams (p);
                comp.process (l, r, len, st);
                compGr.store (comp.gainReductionDb(), std::memory_order_relaxed);
            });
            break;

        case nOd1: case nOd2:
        {
            const int idx = node == nOd1 ? 0 : 1;
            const int b = idx == 0 ? bOd1 : bOd2;
            runFaded (b, L, R, n, stereo, false, [&] (int type, float* l, float* r, int len, bool st)
            {
                fetchValues (b, type, v);
                if (fades[b].needsReset) { od[idx].reset(); fades[b].needsReset = false; }
                dsp::DriveParams p { type, v[0] / 100.0f, v[1] / 50.0f, v[2], v[3], v[4] / 100.0f };
                od[idx].setParams (p);
                od[idx].process (l, r, len, st);
            });
            break;
        }

        case nPfx:
            runFaded (bPfx, L, R, n, stereo, false, [&] (int type, float* l, float* r, int len, bool st)
            {
                fetchValues (bPfx, type, v);
                if (fades[bPfx].needsReset) { wah.reset(); fades[bPfx].needsReset = false; }
                dsp::WahParams p { type, v[0] / 100.0f, v[1] / 100.0f, v[2] / 100.0f, v[3] / 100.0f, v[4], v[5] / 100.0f };
                wah.setParams (p);
                wah.process (l, r, len, st);
            });
            break;

        case nAmp:
            runAmpNode (L, R, n, stereo);
            break;

        case nNs:
            runFaded (bNs, L, R, n, stereo, false, [&] (int type, float* l, float* r, int len, bool st)
            {
                fetchValues (bNs, type, v);
                if (fades[bNs].needsReset) { ns.reset(); fades[bNs].needsReset = false; }
                dsp::GateParams p { type, v[0], v[1], v[2] / 100.0f };
                ns.setParams (p);
                ns.process (l, r, len, st, key);
            });
            break;

        case nEq1: case nEq2:
        {
            const int idx = node == nEq1 ? 0 : 1;
            const int b = idx == 0 ? bEq1 : bEq2;
            runFaded (b, L, R, n, stereo, false, [&] (int type, float* l, float* r, int len, bool st)
            {
                fetchValues (b, type, v);
                if (fades[b].needsReset) { eq[idx].reset(); fades[b].needsReset = false; }
                dsp::EqParams p { v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10] };
                eq[idx].setParams (p);
                eq[idx].process (l, r, len, st);
            });
            break;
        }

        case nFx1: case nFx2: case nFx3:
        {
            const int idx = node - nFx1;
            const int b = bFx1 + idx;
            runFaded (b, L, R, n, stereo, true, [&] (int type, float* l, float* r, int len, bool)
            {
                fetchValues (b, type, v);
                if (fades[b].needsReset) { fx[idx].reset(); fades[b].needsReset = false; }
                fx[idx].setParams (type, v, bpm);
                fx[idx].process (l, r, len);
            });
            break;
        }

        case nDly1: case nDly2: case nRev:
        {
            const int b = node == nDly1 ? bDly1 : (node == nDly2 ? bDly2 : bRev);
            const bool on = onP[b]->load (std::memory_order_relaxed) >= 0.5f;
            const bool ringing = b == bRev ? rev.isRinging() : dly[b == bDly1 ? 0 : 1].isRinging();
            const int reqType = typeP[b] ? (int) typeP[b]->load (std::memory_order_relaxed) : 0;
            auto& f = fades[b];
            // on/off: gate the input and let the tail ring out; type change: crossfade
            float g0, g1;
            f.step (true, reqType, (float) n / (0.03f * (float) sr), g0, g1);
            blockActive[b].store (on, std::memory_order_relaxed);
            if (! on && ! ringing) { f.g = 0.0f; f.needsReset = true; break; }
            if (f.needsReset)
            {
                if (b == bRev) rev.reset(); else dly[b == bDly1 ? 0 : 1].reset();
                f.needsReset = false;
            }
            if (! stereo) { std::copy (L, L + n, R); stereo = true; }
            fetchValues (b, f.type, v);
            float* d[2] = { dry.getWritePointer (0), dry.getWritePointer (1) };
            std::copy (L, L + n, d[0]); std::copy (R, R + n, d[1]);
            if (b == bRev)
            {
                dsp::ReverbParams p { f.type, v[0], v[1], v[2] / 100.0f, v[3], v[4], v[5] / 100.0f, v[6] / 100.0f };
                rev.setParams (p);
                rev.setInputEnabled (on);
                rev.process (L, R, n);
            }
            else
            {
                auto& dd = dly[b == bDly1 ? 0 : 1];
                dsp::DelayParams p { f.type, (int) v[1], v[0], v[2] / 100.0f, v[3] / 100.0f, v[4], v[5], v[6], v[7] / 100.0f };
                dd.setParams (p, bpm);
                dd.setInputEnabled (on);
                dd.process (L, R, n);
            }
            if (g0 < 1.0f || g1 < 1.0f)
                for (int i = 0; i < n; ++i)
                {
                    const float g = g0 + (g1 - g0) * ((float) (i + 1) / (float) n);
                    L[i] = d[0][i] + (L[i] - d[0][i]) * g;
                    R[i] = d[1][i] + (R[i] - d[1][i]) * g;
                }
            break;
        }

        case nFv:
        {
            const bool on = onP[bFv]->load (std::memory_order_relaxed) >= 0.5f;
            blockActive[bFv].store (on, std::memory_order_relaxed);
            float target = 1.0f;
            if (on)
            {
                fetchValues (bFv, 0, v);
                const float pos = (v[1] + (v[2] - v[1]) * v[0] / 100.0f) / 100.0f;
                const int curve = (int) v[3];
                target = curve == 0 ? pos * pos * pos : (curve == 1 ? pos * pos : std::sqrt (pos));
            }
            fvGain.target = target;
            for (int i = 0; i < n; ++i)
            {
                const float g = fvGain.next();
                L[i] *= g;
                if (stereo) R[i] *= g;
            }
            break;
        }
        default: break;
    }
}

//==============================================================================
void RigEngine::process (juce::AudioBuffer<float>& buffer, double hostBpm)
{
    const int total = buffer.getNumSamples();
    const int nch = buffer.getNumChannels();
    if (nch == 0) return;

    float bpm = slotValue (bPatch, 0, psBpm);
    if (gHostSync->load() >= 0.5f && hostBpm > 20.0) bpm = (float) hostBpm;
    currentBpm.store (bpm, std::memory_order_relaxed);

    inGain.target = dsp::dbToGain (gInput->load());
    outGain.target = dsp::dbToGain (gOutput->load() + slotValue (bPatch, 0, psLevel));
    const bool tunerOn = gTuner->load() >= 0.5f;
    muteGain.target = (tunerOn && gTunerMute->load() >= 0.5f) ? 0.0f : 1.0f;
    const auto order = getChain();

    float* outCh[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    float inPk = inPeak.load (std::memory_order_relaxed) * 0.9f, outPk = outPeak.load (std::memory_order_relaxed) * 0.9f;

    for (int start = 0; start < total; start += kSub)
    {
        const int n = std::min (kSub, total - start);
        // (the work buffer is the amp node's scratch mix bus, so the signal lives on the stack)
        float sigL[kSub], sigR[kSub];
        for (int i = 0; i < n; ++i)
        {
            const float x = outCh[0][start + i] * inGain.next();
            sigL[i] = x;
            keyBuf[(size_t) i] = x;
            inPk = std::max (inPk, std::abs (x));
        }
        if (tunerOn) tuner.push (sigL, n);

        bool stereo = false;
        for (auto node : order)
            runNode (node, sigL, sigR, n, stereo, keyBuf.data(), bpm);
        if (! stereo) std::copy (sigL, sigL + n, sigR);

        for (int i = 0; i < n; ++i)
        {
            const float g = outGain.next() * muteGain.next();
            float l = sigL[i] * g, r = sigR[i] * g;
            if (! std::isfinite (l) || ! std::isfinite (r)) { l = r = 0.0f; reset(); }
            l = juce::jlimit (-4.0f, 4.0f, l); r = juce::jlimit (-4.0f, 4.0f, r);
            outCh[0][start + i] = l;
            if (nch > 1) outCh[1][start + i] = r;
            outPk = std::max (outPk, std::max (std::abs (l), std::abs (r)));
        }
    }
    for (int c = 2; c < nch; ++c) buffer.clear (c, 0, total);
    inPeak.store (inPk, std::memory_order_relaxed);
    outPeak.store (outPk, std::memory_order_relaxed);
}

} // namespace onyx
