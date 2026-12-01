// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Block / parameter definitions. One table drives the DSP engine, the host parameters,
// patches and the panel display, so everything stays consistent.
#pragma once

#include <juce_core/juce_core.h>
#include <vector>
#include <array>

namespace onyx
{
//==============================================================================
// Effect blocks (each has ON, TYPE and up to kMaxSlots knob parameters)
enum Block : int
{
    bComp, bOd1, bOd2, bPfx, bAmp1, bAmp2, bNs, bEq1, bEq2, bFx1, bFx2, bFx3, bDly1, bDly2, bRev, bFv,
    kNumBlocks,
    bPatch = kNumBlocks,      // pseudo block: patch level, tempo, CTL assigns (shown as a page)
    kNumPages
};

constexpr int kMaxSlots = 16;

// Chain nodes: AMP1 + AMP2 share one node (parallel divider/mixer), every other block is its own node
enum Node : int
{
    nComp, nOd1, nOd2, nPfx, nAmp, nNs, nEq1, nEq2, nFx1, nFx2, nFx3, nDly1, nDly2, nRev, nFv,
    kNumNodes
};

using ChainOrder = std::array<uint8_t, kNumNodes>;

ChainOrder defaultChainOrder();
juce::String chainToString (const ChainOrder&);
ChainOrder chainFromString (const juce::String&);   // falls back to default for malformed text
uint64_t packChain (const ChainOrder&);
ChainOrder unpackChain (uint64_t);
const char* nodeName (int node);
/** first block of a node (AMP node -> AMP1) */
int nodeFirstBlock (int node);
int blockNode (int block);

//==============================================================================
enum class Unit { Percent, Plain, Tone, Db, Hz, Ms, Sec, Choice, Semis, Cents, Pan, Bpm, OnOff };

struct ParamSpec
{
    const char* name;
    Unit unit;
    float min, max, def;
    float mid = 0.0f;                         // value shown at the knob centre (0 = linear)
    std::vector<const char*> choices {};

    float toValue (float norm) const noexcept;
    float toNorm (float value) const noexcept;
    float defaultNorm() const noexcept { return toNorm (def); }
    juce::String format (float value) const;
    bool isChoice() const noexcept { return unit == Unit::Choice || unit == Unit::OnOff; }
    int numChoices() const noexcept { return unit == Unit::OnOff ? 2 : (int) choices.size(); }
};

struct BlockInfo
{
    const char* id;          // parameter-ID prefix
    const char* label;       // short name for tiles / LEDs
    const char* longName;
    juce::uint32 colour;     // ARGB tile colour when on
    std::vector<const char*> types;
    bool perTypeParams;      // FX blocks: knob set depends on the type
};

const BlockInfo& blockInfo (int block);
/** nullptr when the slot is unused for that block/type */
const ParamSpec* paramSpec (int block, int type, int slot);
int numParams (int block, int type);
/** largest number of slots any type of this block uses (= host parameters created) */
int maxParams (int block);
/** blocks with a single type have no TYPE host parameter */
bool hasTypeParam (int block);

// Parameter IDs
juce::String onId (int block);
juce::String typeId (int block);
juce::String slotId (int block, int slot);

//==============================================================================
// Global parameters (not stored in patches)
namespace gid
{
    inline constexpr const char* input     = "g_input";
    inline constexpr const char* output    = "g_output";
    inline constexpr const char* hostSync  = "g_hostsync";
    inline constexpr const char* tuner     = "g_tuner";
    inline constexpr const char* tunerMute = "g_tunermute";
}

// Patch-page slots (block bPatch)
enum PatchSlot { psLevel, psBpm, psCtl1, psCtl2, psCtl3, psAmpMix, kNumPatchSlots };

// CTL assign choices: 0 = OFF, 1..kNumBlocks = toggle that block, then special functions
enum CtlTarget { ctlOff = 0, ctlTap = kNumBlocks + 1, ctlTuner, ctlAmpSelect, kNumCtlTargets };

// Value lists shared with the DSP
extern const std::vector<const char*> kDelaySyncNames;
float syncDivisionBeats (int syncIndex);       // 0 = off (returns 0)

// FX types (bFx1..bFx3)
enum FxType { fxChorus, fxDimension, fxFlanger, fxPhaser, fxTremolo, fxVibrato, fxRotary, fxUniV,
              fxTouchWah, fxOctave, fxPitch, fxSlowGear, fxRingMod, fxSlicer, kNumFxTypes };

} // namespace onyx
