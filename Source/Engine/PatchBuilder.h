// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Small builder used to write the factory patches readably (all values in display units).
#pragma once

#include "PatchLibrary.h"
#include "../DSP/AmpModel.h"

namespace onyx::factory
{
enum AmpT { aCrystal, aTweed, aBlack, aBrit, aPlexi, a800, aBoutique, aMark, a51, aRecto, aUltra };
enum CabT { c1x12Open, c2x12Open, c2x12Blue, c4x10Tweed, c4x12Green, c4x12V30, c4x12Modern, c1x12Closed, cUserIr, cOff };
enum MicT { mDyn, mDynBright, mCond, mRibbon };
enum OdT { oBoost, oTreble, oBlues, oGreen, oTransparent, oCrunch, oClassic, oOpAmp, oMetal, oVFuzz, oMuff, oOcta };
enum CompT { cpVca, cpOptical, cpSustainer, cpLimiter };
enum DlyT { dDigital, dAnalog, dTape, dPingPong, dMod, dReverse };
enum RevT { rRoom, rHall, rPlate, rSpring, rMod };
enum Sync { sOff, s1, s2d, s2, s2t, s4d, s4, s4t, s8d, s8, s8t, s16d, s16, s16t, s32 };

/** CTL target that toggles a block */
constexpr int T (int block) { return block + 1; }

// chain orders (node names, see BlockDefs.cpp)
inline constexpr const char* kChainStd    = "WAH,COMP,OD1,OD2,AMP,NS,EQ1,FX1,FX2,EQ2,FX3,DLY1,DLY2,REV,FV";
inline constexpr const char* kChainPreFx1 = "WAH,COMP,FX1,OD1,OD2,AMP,NS,EQ1,FX2,EQ2,FX3,DLY1,DLY2,REV,FV";   // FX1 into the drives
inline constexpr const char* kChainFxFirst= "WAH,FX1,COMP,OD1,OD2,AMP,NS,EQ1,FX2,EQ2,FX3,DLY1,DLY2,REV,FV";   // FX1 straight from the guitar
inline constexpr const char* kChainPreRev = "WAH,COMP,OD1,OD2,REV,AMP,NS,EQ1,FX1,FX2,EQ2,FX3,DLY1,DLY2,FV";   // reverb into the amp
inline constexpr const char* kChainPreDly = "WAH,COMP,OD1,DLY1,OD2,AMP,NS,EQ1,FX1,FX2,EQ2,FX3,DLY2,REV,FV";   // echo into the 2nd drive

struct PB
{
    juce::ValueTree t;
    explicit PB (const juce::String& n) : t (patch::makeInit (n)) {}

    PB& on (int b, bool v = true) { t.setProperty (juce::Identifier (onId (b)), v ? 1.0f : 0.0f, nullptr); return *this; }
    PB& off (int b) { return on (b, false); }
    PB& type (int b, int ty)
    {
        t.setProperty (juce::Identifier (typeId (b)), patch::typeToNorm (b, ty), nullptr);
        // reset the knobs to the defaults of the new type
        for (int s = 0; s < maxParams (b); ++s)
            if (auto* spec = paramSpec (b, ty, s))
                t.setProperty (juce::Identifier (slotId (b, s)), spec->defaultNorm(), nullptr);
        if (b == bAmp1 || b == bAmp2) p (b, 9, (float) dsp::AmpChannel::defaultCabFor (ty));
        return *this;
    }
    PB& p (int b, int slot, float value)
    {
        const int ty = b < kNumBlocks ? patch::normToType (b, (float) t.getProperty (juce::Identifier (typeId (b)))) : 0;
        if (auto* spec = paramSpec (b, ty, slot))
            t.setProperty (juce::Identifier (slotId (b, slot)), spec->toNorm (value), nullptr);
        return *this;
    }

    //== amps ======================================================================
    /** amp shorthand: gain, bass, middle, treble, presence, master */
    PB& amp (int b, int ty, float g, float bs, float md, float tr, float pr, float ms)
    {
        on (b).type (b, ty);
        return p (b, 0, g).p (b, 1, bs).p (b, 2, md).p (b, 3, tr).p (b, 4, pr).p (b, 5, ms);
    }
    PB& cab (int b, int cabType, int mic, float pos = 30, float room = 15)
    {
        return p (b, 9, (float) cabType).p (b, 10, (float) mic).p (b, 11, pos).p (b, 13, room);
    }
    PB& bright (int b) { return p (b, 7, 1); }
    PB& sag (int b, float v) { return p (b, 8, v); }
    PB& ampLevel (int b, float db) { return p (b, 6, db); }
    /** channel B for an A/B (CH.SELECT) switch: AMP2 configured but off, CTL toggles A<->B */
    PB& chB (int ty, float g, float bs, float md, float tr, float pr, float ms)
    {
        return amp (bAmp2, ty, g, bs, md, tr, pr, ms).off (bAmp2);
    }
    /** both amps running in parallel, panned apart */
    PB& dualPan (float spread, float balance = 0)
    {
        on (bAmp1).on (bAmp2);
        return p (bAmp1, 14, -spread).p (bAmp2, 14, spread).p (bPatch, psAmpMix, balance);
    }

    //== drives / dynamics ==========================================================
    PB& drive (int b, int ty, float drv, float tone, float lvl)
    {
        on (b).type (b, ty);
        return p (b, 0, drv).p (b, 1, tone).p (b, 2, lvl);
    }
    PB& comp (int ty, float sustain, float lvl = 0, float attack = 50, float tone = 0)
    {
        on (bComp).type (bComp, ty);
        return p (bComp, 0, sustain).p (bComp, 1, attack).p (bComp, 3, tone).p (bComp, 4, lvl);
    }
    PB& ns (float threshold, float release = 80)
    {
        on (bNs);
        return p (bNs, 0, threshold).p (bNs, 1, release);
    }
    PB& noNs() { return off (bNs); }
    PB& wah (int ty, float pedal = 50, float res = 50)
    {
        on (bPfx).type (bPfx, ty);
        return p (bPfx, 0, pedal).p (bPfx, 3, res);
    }

    //== EQ ========================================================================
    PB& eq (int b, float lowCut, float lowGain, float lmFreq, float lmGain, float hmFreq, float hmGain,
            float highGain, float highCut, float lvl = 0)
    {
        on (b);
        return p (b, 0, lowCut).p (b, 1, lowGain).p (b, 2, lmFreq).p (b, 4, lmGain).p (b, 5, hmFreq).p (b, 7, hmGain)
              .p (b, 8, highGain).p (b, 9, highCut).p (b, 10, lvl);
    }
    /** solo boost on a CTL: an EQ that lifts the mids and the level, off by default */
    PB& soloBoost (int b = bEq2, float mid = 4.0f, float lvl = 3.0f)
    {
        return eq (b, 20, 0, 900, mid, 2200, 1.5f, 0, 20000, lvl).p (b, 3, 0.8f).off (b);
    }

    //== modulation ================================================================
    PB& fx (int b, int ty) { return on (b).type (b, ty); }
    PB& chorus (int b, float rate, float depth, float lvl, float pre = 8, float tone = 0)
    {
        return fx (b, fxChorus).p (b, 0, rate).p (b, 1, depth).p (b, 2, pre).p (b, 3, lvl).p (b, 4, tone);
    }
    PB& dimension (int b, int mode, float lvl = 60) { return fx (b, fxDimension).p (b, 0, (float) mode).p (b, 1, lvl); }
    PB& flanger (int b, float rate, float depth, float manual, float res, float lvl = 50)
    {
        return fx (b, fxFlanger).p (b, 0, rate).p (b, 1, depth).p (b, 2, manual).p (b, 3, res).p (b, 4, lvl);
    }
    PB& phaser (int b, int stages, float rate, float depth, float res, float step = 0, float lvl = 50)
    {
        return fx (b, fxPhaser).p (b, 0, (float) stages).p (b, 1, rate).p (b, 2, depth).p (b, 4, res).p (b, 5, step).p (b, 6, lvl);
    }
    PB& trem (int b, float rate, float depth, float wave = 30, bool pan = false)
    {
        return fx (b, fxTremolo).p (b, 0, rate).p (b, 1, depth).p (b, 2, wave).p (b, 3, pan ? 1.0f : 0.0f);
    }
    PB& vibrato (int b, float rate, float depth, float rise = 0)
    {
        return fx (b, fxVibrato).p (b, 0, rate).p (b, 1, depth).p (b, 2, rise);
    }
    PB& rotary (int b, bool fast = false, float drive = 20, float slow = 0.8f, float fastRate = 6.5f)
    {
        return fx (b, fxRotary).p (b, 0, fast ? 1.0f : 0.0f).p (b, 1, slow).p (b, 2, fastRate).p (b, 4, drive);
    }
    PB& univ (int b, float rate, float depth, bool vibratoMode = false, float intensity = 60)
    {
        return fx (b, fxUniV).p (b, 0, rate).p (b, 1, depth).p (b, 2, vibratoMode ? 1.0f : 0.0f).p (b, 3, intensity);
    }
    PB& touchWah (int b, bool down, float sens, float freq, float peak, float decay = 40)
    {
        return fx (b, fxTouchWah).p (b, 0, down ? 1.0f : 0.0f).p (b, 1, sens).p (b, 2, freq).p (b, 3, peak).p (b, 4, decay);
    }
    PB& octave (int b, float down1, float down2, float up1, float direct, float tone = 0)
    {
        return fx (b, fxOctave).p (b, 0, down1).p (b, 1, down2).p (b, 2, up1).p (b, 3, direct).p (b, 4, tone);
    }
    PB& pitch (int b, float semis, float lvl, float direct = 100, float fine = 0, float pre = 0)
    {
        return fx (b, fxPitch).p (b, 0, semis).p (b, 1, fine).p (b, 2, lvl).p (b, 3, direct).p (b, 4, pre);
    }
    PB& slowGear (int b, float sens, float rise, float lvl = 0)
    {
        return fx (b, fxSlowGear).p (b, 0, sens).p (b, 1, rise).p (b, 2, lvl);
    }
    PB& ring (int b, float freq, float lvl, float direct)
    {
        return fx (b, fxRingMod).p (b, 0, freq).p (b, 1, lvl).p (b, 2, direct);
    }
    PB& slicer (int b, int pattern, int rate, float depth = 90, float attack = 20)
    {
        return fx (b, fxSlicer).p (b, 0, (float) pattern).p (b, 1, (float) rate).p (b, 2, depth).p (b, 3, attack);
    }

    //== time ======================================================================
    PB& delay (int b, int ty, float ms, int sync, float fb, float lvl)
    {
        on (b).type (b, ty);
        return p (b, 0, ms).p (b, 1, (float) sync).p (b, 2, fb).p (b, 3, lvl);
    }
    PB& dlyTone (int b, float highCut, float lowCut = 20) { return p (b, 4, highCut).p (b, 5, lowCut); }
    PB& dlyMod (int b, float rate, float depth) { return p (b, 6, rate).p (b, 7, depth); }
    PB& reverb (int ty, float time, float pre, float lvl)
    {
        on (bRev).type (bRev, ty);
        return p (bRev, 0, time).p (bRev, 1, pre).p (bRev, 2, lvl);
    }
    PB& revTone (float lowCut, float highCut, float density = 70, float mod = 30)
    {
        return p (bRev, 3, lowCut).p (bRev, 4, highCut).p (bRev, 5, density).p (bRev, 6, mod);
    }

    //== patch =====================================================================
    PB& ctl (int which, int target) { return p (bPatch, psCtl1 + which, (float) target); }
    PB& ctls (int c1, int c2, int c3 = ctlTuner) { return ctl (0, c1).ctl (1, c2).ctl (2, c3); }
    PB& level (float db) { return p (bPatch, psLevel, db); }
    PB& bpm (float v) { return p (bPatch, psBpm, v); }
    PB& chain (const char* order) { t.setProperty (patch::chain, juce::String (order), nullptr); return *this; }
    PB& fv() { return on (bFv); }

    operator juce::ValueTree() const { return t; }
};

/** the factory "sound list" banks that follow the original Onyx banks */
void addSoundList (std::vector<juce::ValueTree>& v);

} // namespace onyx::factory
