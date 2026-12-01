// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "BlockDefs.h"
#include <cmath>

namespace onyx
{
//==============================================================================
float ParamSpec::toValue (float norm) const noexcept
{
    norm = juce::jlimit (0.0f, 1.0f, norm);
    if (isChoice())
        return (float) juce::roundToInt (norm * (float) (numChoices() - 1));
    if (mid > min && mid < max)
    {
        const float skew = std::log (0.5f) / std::log ((mid - min) / (max - min));
        const float prop = norm <= 0.0f ? 0.0f : std::exp (std::log (norm) / skew);
        return min + (max - min) * prop;
    }
    return min + (max - min) * norm;
}

float ParamSpec::toNorm (float value) const noexcept
{
    if (isChoice())
    {
        const int n = numChoices();
        return n > 1 ? juce::jlimit (0.0f, 1.0f, value / (float) (n - 1)) : 0.0f;
    }
    const float prop = juce::jlimit (0.0f, 1.0f, (value - min) / (max - min));
    if (mid > min && mid < max)
    {
        const float skew = std::log (0.5f) / std::log ((mid - min) / (max - min));
        return prop <= 0.0f ? 0.0f : std::pow (prop, skew);
    }
    return prop;
}

juce::String ParamSpec::format (float v) const
{
    using juce::String;
    const bool isCut = juce::String (name).contains ("CUT");
    switch (unit)
    {
        case Unit::Percent: return String (juce::roundToInt (v));
        case Unit::Plain:   return std::abs (v) < 10.0f ? String (v, 1) : String (juce::roundToInt (v));
        case Unit::Tone:    { const int i = juce::roundToInt (v); return i > 0 ? "+" + String (i) : String (i); }
        case Unit::Db:      return (v > 0.05f ? "+" : "") + String (v, 1) + "dB";
        case Unit::Hz:
            if (isCut && (v <= min * 1.001f || v >= max * 0.999f)) return "FLAT";
            return v < 1000.0f ? String (juce::roundToInt (v)) + "Hz" : String (v / 1000.0f, v < 10000.0f ? 2 : 1) + "kHz";
        case Unit::Ms:      return v < 1000.0f ? String (juce::roundToInt (v)) + "ms" : String (v / 1000.0f, 2) + "s";
        case Unit::Sec:     return String (v, v < 10.0f ? 1 : 0) + "s";
        case Unit::Choice:  { const int i = juce::jlimit (0, numChoices() - 1, juce::roundToInt (v)); return choices.empty() ? String (i) : String (choices[(size_t) i]); }
        case Unit::OnOff:   return v >= 0.5f ? "ON" : "OFF";
        case Unit::Semis:   { const int i = juce::roundToInt (v); return (i > 0 ? "+" : "") + String (i); }
        case Unit::Cents:   { const int i = juce::roundToInt (v); return (i > 0 ? "+" : "") + String (i) + "c"; }
        case Unit::Pan:     { const int i = juce::roundToInt (v); return i == 0 ? String ("C") : (i < 0 ? "L" + String (-i) : "R" + String (i)); }
        case Unit::Bpm:     return String (v, 1);
    }
    return String (v);
}

//==============================================================================
const std::vector<const char*> kDelaySyncNames { "OFF", "1/1", "1/2.", "1/2", "1/2T", "1/4.", "1/4", "1/4T",
                                                 "1/8.", "1/8", "1/8T", "1/16.", "1/16", "1/16T", "1/32" };

float syncDivisionBeats (int i)
{
    static const float beats[] = { 0.0f, 4.0f, 3.0f, 2.0f, 4.0f / 3.0f, 1.5f, 1.0f, 2.0f / 3.0f,
                                   0.75f, 0.5f, 1.0f / 3.0f, 0.375f, 0.25f, 1.0f / 6.0f, 0.125f };
    return (i >= 0 && i < (int) (sizeof (beats) / sizeof (beats[0]))) ? beats[i] : 0.0f;
}

namespace
{
using U = Unit;

const std::vector<const char*> kAmpTypes { "CRYSTAL CLEAN", "TWEED BASS", "BLACK PANEL", "BRIT COMBO", "PLEXI 59",
                                           "BRIT 800", "BOUTIQUE OD", "MARK LEAD", "HI-GAIN 51", "RECTO MODERN", "ULTRA METAL" };
const std::vector<const char*> kCabTypes { "1x12 OPEN", "2x12 OPEN", "2x12 BLUE", "4x10 TWEED", "4x12 GREEN",
                                           "4x12 V-30", "4x12 MODERN", "1x12 CLOSED", "USER IR", "OFF (DI)" };
const std::vector<const char*> kMicTypes { "DYNAMIC", "DYN BRIGHT", "CONDENSER", "RIBBON" };

std::vector<const char*> ctlNames()
{
    std::vector<const char*> v { "OFF" };
    static const char* labels[] = { "COMP", "OD/DS1", "OD/DS2", "PEDAL FX", "AMP1", "AMP2", "NS", "EQ1", "EQ2",
                                    "FX1", "FX2", "FX3", "DELAY1", "DELAY2", "REVERB", "FV" };
    for (auto* l : labels) v.push_back (l);
    v.push_back ("TAP TEMPO"); v.push_back ("TUNER"); v.push_back ("AMP A/B");
    return v;
}

struct Tables
{
    std::array<BlockInfo, kNumPages> info;
    std::array<std::vector<ParamSpec>, kNumPages> fixed;              // non-FX blocks
    std::array<std::vector<ParamSpec>, kNumFxTypes> fx;               // FX blocks, per type

    Tables()
    {
        info[bComp] = { "comp", "COMP", "COMPRESSOR", 0xffe8c547, { "STUDIO VCA", "OPTICAL", "SUSTAINER", "LIMITER" }, false };
        info[bOd1]  = { "od1", "OD1", "OD/DS 1", 0xffff8a2e, { "BOOST", "TREBLE BOOST", "BLUES OD", "GREEN OD", "TRANSPARENT", "CRUNCH",
                                                           "CLASSIC DIST", "OP-AMP DIST", "HEAVY METAL", "VINTAGE FUZZ", "MUFF FUZZ", "OCTA FUZZ" }, false };
        info[bOd2]  = info[bOd1]; info[bOd2].id = "od2"; info[bOd2].label = "OD2"; info[bOd2].longName = "OD/DS 2"; info[bOd2].colour = 0xffff5a3c;
        info[bPfx]  = { "pfx", "WAH", "PEDAL FX", 0xffa8e34b, { "VINTAGE WAH", "MODERN WAH", "BRIGHT WAH", "FAT WAH" }, false };
        info[bAmp1] = { "amp1", "AMP1", "PREAMP/AMP 1", 0xffe8403a, kAmpTypes, false };
        info[bAmp2] = { "amp2", "AMP2", "PREAMP/AMP 2", 0xffd23a6e, kAmpTypes, false };
        info[bNs]   = { "ns", "NS", "NOISE SUPPRESSOR", 0xff90a6bd, { "STANDARD", "SMOOTH" }, false };
        info[bEq1]  = { "eq1", "EQ1", "EQUALIZER 1", 0xffd8d8d0, { "PARAMETRIC" }, false };
        info[bEq2]  = info[bEq1]; info[bEq2].id = "eq2"; info[bEq2].label = "EQ2"; info[bEq2].longName = "EQUALIZER 2"; info[bEq2].colour = 0xffbfc7cf;
        const std::vector<const char*> fxTypes { "CHORUS", "DIMENSION", "FLANGER", "PHASER", "TREMOLO", "VIBRATO", "ROTARY",
                                                 "UNI-V", "TOUCH WAH", "OCTAVE", "PITCH SHIFT", "SLOW GEAR", "RING MOD", "SLICER" };
        info[bFx1]  = { "fx1", "FX1", "FX 1", 0xff4d8dff, fxTypes, true };
        info[bFx2]  = { "fx2", "FX2", "FX 2", 0xff8a63ff, fxTypes, true };
        info[bFx3]  = { "fx3", "FX3", "FX 3", 0xff2ec7b0, fxTypes, true };
        info[bDly1] = { "dly1", "DLY1", "DELAY 1", 0xff35d07f, { "DIGITAL", "ANALOG", "TAPE", "PING-PONG", "MODULATE", "REVERSE" }, false };
        info[bDly2] = info[bDly1]; info[bDly2].id = "dly2"; info[bDly2].label = "DLY2"; info[bDly2].longName = "DELAY 2"; info[bDly2].colour = 0xff7ad94a;
        info[bRev]  = { "rev", "REV", "REVERB", 0xff3fc8f0, { "ROOM", "HALL", "PLATE", "SPRING", "MODULATE" }, false };
        info[bFv]   = { "fv", "FV", "FOOT VOLUME", 0xffb8b8b8, { "VOLUME" }, false };
        info[bPatch]= { "patch", "PATCH", "PATCH SETTINGS", 0xffffffff, { "PATCH" }, false };

        fixed[bComp] = { { "SUSTAIN", U::Percent, 0, 100, 50 }, { "ATTACK", U::Percent, 0, 100, 50 },
                         { "RELEASE", U::Percent, 0, 100, 50 }, { "TONE", U::Tone, -50, 50, 0 },
                         { "LEVEL", U::Db, -20, 20, 0 }, { "MIX", U::Percent, 0, 100, 100 } };
        fixed[bOd1]  = { { "DRIVE", U::Percent, 0, 100, 50 }, { "TONE", U::Tone, -50, 50, 0 },
                         { "LEVEL", U::Db, -24, 12, 0 }, { "BOTTOM", U::Db, -12, 12, 0 },
                         { "DIRECT MIX", U::Percent, 0, 100, 0 } };
        fixed[bOd2]  = fixed[bOd1];
        fixed[bPfx]  = { { "PEDAL", U::Percent, 0, 100, 50 }, { "PEDAL MIN", U::Percent, 0, 100, 0 },
                         { "PEDAL MAX", U::Percent, 0, 100, 100 }, { "RESONANCE", U::Percent, 0, 100, 50 },
                         { "LEVEL", U::Db, -12, 12, 0 }, { "DIRECT MIX", U::Percent, 0, 100, 0 } };
        fixed[bAmp1] = { { "GAIN", U::Percent, 0, 100, 50 }, { "BASS", U::Percent, 0, 100, 50 },
                         { "MIDDLE", U::Percent, 0, 100, 50 }, { "TREBLE", U::Percent, 0, 100, 50 },
                         { "PRESENCE", U::Percent, 0, 100, 50 }, { "MASTER", U::Percent, 0, 100, 50 },
                         { "LEVEL", U::Db, -24, 12, 0 }, { "BRIGHT", U::OnOff, 0, 1, 0 },
                         { "SAG", U::Percent, 0, 100, 40 }, { "CAB", U::Choice, 0, (float) kCabTypes.size() - 1, 5, 0, kCabTypes },
                         { "MIC", U::Choice, 0, 3, 0, 0, kMicTypes }, { "MIC POS", U::Percent, 0, 100, 30 },
                         { "MIC DIST", U::Percent, 0, 100, 10 }, { "ROOM", U::Percent, 0, 100, 15 },
                         { "PAN", U::Pan, -100, 100, 0 } };
        fixed[bAmp2] = fixed[bAmp1];
        fixed[bNs]   = { { "THRESHOLD", U::Db, -90, -20, -62, -55 }, { "RELEASE", U::Ms, 5, 1000, 80, 100 },
                         { "DEPTH", U::Percent, 0, 100, 80 } };
        fixed[bEq1]  = { { "LOW CUT", U::Hz, 20, 1000, 20, 120 }, { "LOW GAIN", U::Db, -20, 20, 0 },
                         { "LO-MID FRQ", U::Hz, 60, 8000, 400, 600 }, { "LO-MID Q", U::Plain, 0.5f, 16, 1, 2 },
                         { "LO-MID GAIN", U::Db, -20, 20, 0 }, { "HI-MID FRQ", U::Hz, 200, 12000, 2000, 1800 },
                         { "HI-MID Q", U::Plain, 0.5f, 16, 1, 2 }, { "HI-MID GAIN", U::Db, -20, 20, 0 },
                         { "HIGH GAIN", U::Db, -20, 20, 0 }, { "HIGH CUT", U::Hz, 1000, 20000, 20000, 6000 },
                         { "LEVEL", U::Db, -20, 20, 0 } };
        fixed[bEq2]  = fixed[bEq1];
        fixed[bDly1] = { { "TIME", U::Ms, 1, 2000, 400, 350 }, { "SYNC", U::Choice, 0, (float) kDelaySyncNames.size() - 1, 0, 0, kDelaySyncNames },
                         { "FEEDBACK", U::Percent, 0, 100, 30 }, { "E.LEVEL", U::Percent, 0, 100, 35 },
                         { "HIGH CUT", U::Hz, 800, 20000, 8000, 5000 }, { "LOW CUT", U::Hz, 20, 800, 20, 120 },
                         { "MOD RATE", U::Plain, 0.1f, 8, 0.8f, 1.0f }, { "MOD DEPTH", U::Percent, 0, 100, 0 } };
        fixed[bDly2] = fixed[bDly1];
        fixed[bRev]  = { { "TIME", U::Sec, 0.2f, 20, 2.2f, 2.5f }, { "PRE DELAY", U::Ms, 0, 300, 20, 40 },
                         { "E.LEVEL", U::Percent, 0, 100, 30 }, { "LOW CUT", U::Hz, 20, 800, 60, 120 },
                         { "HIGH CUT", U::Hz, 1000, 20000, 7000, 6000 }, { "DENSITY", U::Percent, 0, 100, 70 },
                         { "MOD", U::Percent, 0, 100, 30 } };
        fixed[bFv]   = { { "VOLUME", U::Percent, 0, 100, 100 }, { "MIN", U::Percent, 0, 100, 0 },
                         { "MAX", U::Percent, 0, 100, 100 }, { "CURVE", U::Choice, 0, 2, 1, 0, { "SLOW", "NORMAL", "FAST" } } };
        const auto ctl = ctlNames();
        fixed[bPatch]= { { "PATCH LEVEL", U::Db, -20, 10, 0 }, { "BPM", U::Bpm, 40, 250, 120 },
                         { "CTL1", U::Choice, 0, (float) kNumCtlTargets - 1, (float) (bOd2 + 1), 0, ctl },
                         { "CTL2", U::Choice, 0, (float) kNumCtlTargets - 1, (float) (bDly2 + 1), 0, ctl },
                         { "CTL3", U::Choice, 0, (float) kNumCtlTargets - 1, (float) ctlTap, 0, ctl },
                         { "AMP A/B BAL", U::Pan, -100, 100, 0 } };

        fx[fxChorus]    = { { "RATE", U::Plain, 0.05f, 10, 0.8f, 1.0f }, { "DEPTH", U::Percent, 0, 100, 45 },
                            { "PRE DELAY", U::Ms, 0.5f, 40, 8, 8 }, { "E.LEVEL", U::Percent, 0, 100, 50 },
                            { "TONE", U::Tone, -50, 50, 0 }, { "WIDTH", U::Percent, 0, 100, 80 } };
        fx[fxDimension] = { { "MODE", U::Choice, 0, 3, 1, 0, { "1", "2", "3", "4" } }, { "E.LEVEL", U::Percent, 0, 100, 60 },
                            { "TONE", U::Tone, -50, 50, 0 } };
        fx[fxFlanger]   = { { "RATE", U::Plain, 0.02f, 10, 0.3f, 0.5f }, { "DEPTH", U::Percent, 0, 100, 60 },
                            { "MANUAL", U::Percent, 0, 100, 40 }, { "RESONANCE", U::Percent, 0, 100, 55 },
                            { "E.LEVEL", U::Percent, 0, 100, 50 }, { "WIDTH", U::Percent, 0, 100, 50 } };
        fx[fxPhaser]    = { { "STAGES", U::Choice, 0, 3, 0, 0, { "4 STAGE", "8 STAGE", "12 STAGE", "BI-PHASE" } },
                            { "RATE", U::Plain, 0.02f, 10, 0.5f, 0.6f }, { "DEPTH", U::Percent, 0, 100, 70 },
                            { "MANUAL", U::Percent, 0, 100, 40 }, { "RESONANCE", U::Percent, 0, 100, 35 },
                            { "STEP", U::Percent, 0, 100, 0 }, { "E.LEVEL", U::Percent, 0, 100, 50 } };
        fx[fxTremolo]   = { { "RATE", U::Plain, 0.3f, 15, 4.5f, 4.0f }, { "DEPTH", U::Percent, 0, 100, 60 },
                            { "WAVE", U::Percent, 0, 100, 30 }, { "MODE", U::Choice, 0, 1, 0, 0, { "MONO", "PAN" } } };
        fx[fxVibrato]   = { { "RATE", U::Plain, 0.3f, 12, 5.0f, 4.5f }, { "DEPTH", U::Percent, 0, 100, 40 },
                            { "RISE TIME", U::Percent, 0, 100, 0 } };
        fx[fxRotary]    = { { "SPEED", U::Choice, 0, 1, 0, 0, { "SLOW", "FAST" } }, { "SLOW RATE", U::Plain, 0.2f, 3, 0.8f, 0.8f },
                            { "FAST RATE", U::Plain, 3, 12, 6.5f, 6.5f }, { "RISE TIME", U::Percent, 0, 100, 50 },
                            { "DRIVE", U::Percent, 0, 100, 20 }, { "BALANCE", U::Tone, -50, 50, 0 } };
        fx[fxUniV]      = { { "RATE", U::Plain, 0.3f, 10, 2.5f, 2.5f }, { "DEPTH", U::Percent, 0, 100, 70 },
                            { "MODE", U::Choice, 0, 1, 0, 0, { "CHORUS", "VIBRATO" } }, { "INTENSITY", U::Percent, 0, 100, 60 } };
        fx[fxTouchWah]  = { { "MODE", U::Choice, 0, 1, 0, 0, { "UP", "DOWN" } }, { "SENS", U::Percent, 0, 100, 60 },
                            { "FREQ", U::Percent, 0, 100, 35 }, { "PEAK", U::Percent, 0, 100, 55 },
                            { "DECAY", U::Percent, 0, 100, 40 }, { "E.LEVEL", U::Percent, 0, 100, 100 } };
        fx[fxOctave]    = { { "-1 OCT", U::Percent, 0, 100, 60 }, { "-2 OCT", U::Percent, 0, 100, 0 },
                            { "+1 OCT", U::Percent, 0, 100, 0 }, { "DIRECT", U::Percent, 0, 100, 80 },
                            { "TONE", U::Tone, -50, 50, 0 } };
        fx[fxPitch]     = { { "PITCH", U::Semis, -24, 24, 12 }, { "FINE", U::Cents, -50, 50, 0 },
                            { "E.LEVEL", U::Percent, 0, 100, 50 }, { "DIRECT", U::Percent, 0, 100, 100 },
                            { "PRE DELAY", U::Ms, 0, 300, 0, 50 } };
        fx[fxSlowGear]  = { { "SENS", U::Percent, 0, 100, 60 }, { "RISE TIME", U::Ms, 20, 2000, 350, 300 },
                            { "LEVEL", U::Db, -12, 12, 0 } };
        fx[fxRingMod]   = { { "FREQ", U::Hz, 20, 2000, 320, 300 }, { "E.LEVEL", U::Percent, 0, 100, 60 },
                            { "DIRECT", U::Percent, 0, 100, 50 } };
        fx[fxSlicer]    = { { "PATTERN", U::Choice, 0, 7, 0, 0, { "P1", "P2", "P3", "P4", "P5", "P6", "P7", "P8" } },
                            { "RATE", U::Choice, 0, 4, 1, 0, { "1/4", "1/8", "1/16", "1/8T", "1/16T" } },
                            { "DEPTH", U::Percent, 0, 100, 90 }, { "ATTACK", U::Percent, 0, 100, 20 } };
    }
};

const Tables& tables()
{
    static const Tables t;
    return t;
}
} // namespace

const BlockInfo& blockInfo (int block)
{
    return tables().info[(size_t) juce::jlimit (0, (int) kNumPages - 1, block)];
}

const ParamSpec* paramSpec (int block, int type, int slot)
{
    if (block < 0 || block >= kNumPages || slot < 0) return nullptr;
    const auto& t = tables();
    const std::vector<ParamSpec>* v = nullptr;
    if (t.info[(size_t) block].perTypeParams)
        v = &t.fx[(size_t) juce::jlimit (0, (int) kNumFxTypes - 1, type)];
    else
        v = &t.fixed[(size_t) block];
    return slot < (int) v->size() ? &(*v)[(size_t) slot] : nullptr;
}

int numParams (int block, int type)
{
    int n = 0;
    while (paramSpec (block, type, n) != nullptr) ++n;
    return n;
}

int maxParams (int block)
{
    if (! blockInfo (block).perTypeParams) return numParams (block, 0);
    int m = 0;
    for (int t = 0; t < kNumFxTypes; ++t) m = juce::jmax (m, numParams (block, t));
    return m;
}

bool hasTypeParam (int block) { return block < kNumBlocks && blockInfo (block).types.size() > 1; }

juce::String onId (int block)             { return juce::String (blockInfo (block).id) + "_on"; }
juce::String typeId (int block)           { return juce::String (blockInfo (block).id) + "_type"; }
juce::String slotId (int block, int slot) { return juce::String (blockInfo (block).id) + "_p" + juce::String (slot + 1); }

//==============================================================================
static const char* kNodeNames[kNumNodes] = { "COMP", "OD1", "OD2", "WAH", "AMP", "NS", "EQ1", "EQ2",
                                             "FX1", "FX2", "FX3", "DLY1", "DLY2", "REV", "FV" };

const char* nodeName (int node) { return kNodeNames[juce::jlimit (0, kNumNodes - 1, node)]; }

int nodeFirstBlock (int node)
{
    static const int map[kNumNodes] = { bComp, bOd1, bOd2, bPfx, bAmp1, bNs, bEq1, bEq2, bFx1, bFx2, bFx3, bDly1, bDly2, bRev, bFv };
    return map[juce::jlimit (0, kNumNodes - 1, node)];
}

int blockNode (int block)
{
    for (int n = 0; n < kNumNodes; ++n)
        if (nodeFirstBlock (n) == block) return n;
    return block == bAmp2 ? nAmp : -1;
}

ChainOrder defaultChainOrder()
{
    return { (uint8_t) nPfx, (uint8_t) nComp, (uint8_t) nOd1, (uint8_t) nOd2, (uint8_t) nAmp, (uint8_t) nNs,
             (uint8_t) nEq1, (uint8_t) nFx1, (uint8_t) nFx2, (uint8_t) nEq2, (uint8_t) nFx3, (uint8_t) nDly1,
             (uint8_t) nDly2, (uint8_t) nRev, (uint8_t) nFv };
}

juce::String chainToString (const ChainOrder& o)
{
    juce::StringArray s;
    for (auto n : o) s.add (nodeName (n));
    return s.joinIntoString (",");
}

static bool validChain (const ChainOrder& o)
{
    std::array<bool, kNumNodes> seen {};
    for (auto n : o)
    {
        if (n >= kNumNodes || seen[n]) return false;
        seen[n] = true;
    }
    return true;
}

ChainOrder chainFromString (const juce::String& text)
{
    auto toks = juce::StringArray::fromTokens (text, ",", "");
    if (toks.size() != kNumNodes) return defaultChainOrder();
    ChainOrder o {};
    for (int i = 0; i < kNumNodes; ++i)
    {
        int found = -1;
        for (int n = 0; n < kNumNodes; ++n)
            if (toks[i].trim() == kNodeNames[n]) found = n;
        if (found < 0) return defaultChainOrder();
        o[(size_t) i] = (uint8_t) found;
    }
    return validChain (o) ? o : defaultChainOrder();
}

uint64_t packChain (const ChainOrder& o)
{
    uint64_t v = 0;
    for (int i = 0; i < kNumNodes; ++i) v |= (uint64_t) (o[(size_t) i] & 0xf) << (4 * i);
    return v;
}

ChainOrder unpackChain (uint64_t v)
{
    ChainOrder o {};
    for (int i = 0; i < kNumNodes; ++i) o[(size_t) i] = (uint8_t) ((v >> (4 * i)) & 0xf);
    return validChain (o) ? o : defaultChainOrder();
}

} // namespace onyx
