// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Factory sound list: 250 patches in 50 groups of five, voiced on Onyx Rig's own blocks.
// Each entry is an original Onyx setting; names that referred to trademarks, product models
// or artists were changed.
//
// Footswitch conventions used throughout:
//   CH.SELECT  -> CTL "AMP A/B" (AMP1 = channel A, AMP2 = channel B, configured but off)
//   SOLO       -> an EQ2 mid/level boost toggled by a CTL
//   TRIGGER    -> the FX block that plays the effect is toggled by a CTL
//   CTL3       -> TUNER unless the patch needs TAP TEMPO
#include "PatchBuilder.h"

namespace onyx::factory
{
void addSoundList (std::vector<juce::ValueTree>& v)
{
    const size_t first = v.size();
    auto add = [&v] (const PB& b) { v.push_back (b.t); };
    const int ab = ctlAmpSelect, tap = ctlTap;

    // ===== 01 ====================================================================================
    add (PB ("PREMIUM DRIVE").amp (bAmp1, aBoutique, 62, 52, 62, 56, 52, 55).cab (bAmp1, c2x12Open, mDyn, 25)
         .chB (aBoutique, 30, 50, 55, 55, 50, 55)
         .drive (bOd1, oTransparent, 30, 5, 3)
         .delay (bDly1, dAnalog, 420, sOff, 25, 22).off (bDly1).reverb (rRoom, 1.4f, 12, 18).ctls (ab, T (bDly1)));
    add (PB ("DEEP SHIMMER REV").amp (bAmp1, aBlack, 45, 50, 52, 58, 52, 55).p (bAmp1, 14, -25)
         .amp (bAmp2, aBrit, 40, 48, 55, 60, 50, 55).p (bAmp2, 14, 25)
         .drive (bOd1, oBlues, 45, 0, 0).off (bOd1)
         .pitch (bFx3, 12, 28, 100, 0, 60).delay (bDly1, dMod, 520, sOff, 35, 25).dlyMod (bDly1, 0.6f, 30)
         .reverb (rMod, 9.0f, 60, 48).revTone (120, 7500, 85, 55).soloBoost().ctls (T (bOd1), T (bEq2)));
    add (PB ("POWER OF X-DRIVE").amp (bAmp1, aMark, 72, 52, 58, 60, 55, 52).cab (bAmp1, c4x12V30, mDyn, 30)
         .chB (aBlack, 32, 50, 50, 58, 52, 55).drive (bOd1, oGreen, 10, 10, 6).ns (-58)
         .delay (bDly1, dDigital, 440, s4d, 25, 20).off (bDly1).reverb (rHall, 2.0f, 25, 18).ctls (ab, T (bDly1)));
    add (PB ("MODERN LD-CL").amp (bAmp1, aUltra, 70, 50, 55, 58, 55, 50).cab (bAmp1, c4x12Modern, mDyn, 35)
         .chB (aCrystal, 40, 50, 50, 60, 55, 50).ns (-56).chorus (bFx2, 0.6f, 40, 40)
         .delay (bDly1, dDigital, 380, s8d, 30, 22).off (bDly1).reverb (rHall, 2.4f, 30, 20).ctls (ab, T (bDly1)));
    add (PB ("MULTIBAND CRUNCH").amp (bAmp1, aPlexi, 60, 48, 60, 58, 55, 60)
         .comp (cpVca, 40, 2, 60).off (bComp)
         .eq (bEq1, 70, 1.5f, 400, -2, 2500, 2.0f, 1.0f, 11000)
         .delay (bDly1, dAnalog, 360, sOff, 22, 20).off (bDly1).reverb (rRoom, 1.2f, 10, 16).ctls (T (bComp), T (bDly1)));

    // ===== 02 ====================================================================================
    add (PB ("3D CRYSTAL CHORUS").amp (bAmp1, aCrystal, 38, 52, 50, 62, 58, 50)
         .univ (bFx1, 1.8f, 60, false, 55).off (bFx1).chorus (bFx2, 0.5f, 55, 55, 10).dimension (bFx3, 2, 55).off (bFx3)
         .reverb (rHall, 2.4f, 25, 26).ctls (T (bFx1), T (bFx2)));
    add (PB ("FUZZ LEAD").amp (bAmp1, aPlexi, 40, 52, 58, 55, 52, 60).drive (bOd1, oVFuzz, 75, 5, -2)
         .delay (bDly1, dAnalog, 400, sOff, 30, 24).off (bDly1).reverb (rRoom, 1.4f, 10, 18).off (bRev).ctls (T (bRev), T (bDly1)));
    add (PB ("RECT 57 SL PN TW").amp (bAmp1, aRecto, 70, 60, 45, 55, 55, 52).cab (bAmp1, c4x12V30, mDyn, 25).ns (-56)
         .trem (bFx1, 4.0f, 80, 50, true).off (bFx1).flanger (bFx2, 0.2f, 70, 30, 60, 45).off (bFx2).slicer (bFx3, 2, 1).off (bFx3)
         .delay (bDly1, dPingPong, 375, s8d, 25, 20).off (bDly1).bpm (120).ctls (T (bFx1), T (bFx3), tap));
    add (PB ("COUNTRY TWANG").amp (bAmp1, aBlack, 28, 45, 45, 68, 60, 55).bright (bAmp1)
         .comp (cpOptical, 60, 3, 25).drive (bOd1, oBoost, 30, 10, 4).off (bOd1)
         .delay (bDly1, dAnalog, 140, sOff, 8, 26).dlyTone (bDly1, 5000).reverb (rSpring, 1.8f, 0, 22).ctls (T (bOd1), T (bDly1)));
    add (PB ("GUITAR PAD 01").amp (bAmp1, aCrystal, 35, 50, 50, 55, 50, 50)
         .slowGear (bFx1, 70, 700).chorus (bFx2, 0.3f, 60, 50, 15)
         .delay (bDly1, dMod, 600, sOff, 50, 35).dlyMod (bDly1, 0.5f, 40).delay (bDly2, dReverse, 900, sOff, 30, 18)
         .reverb (rMod, 10.0f, 50, 50).revTone (150, 6500, 90, 60).ctls (T (bDly2), T (bDly1)));

    // ===== 03 ====================================================================================
    add (PB ("ROTATOR").amp (bAmp1, aBlack, 45, 52, 55, 55, 50, 55).rotary (bFx2, false, 35)
         .reverb (rRoom, 1.3f, 10, 18).ctls (T (bFx2), T (bRev)));
    add (PB ("CLEAN & AG MIX").amp (bAmp1, aCrystal, 30, 45, 48, 60, 58, 50)
         .amp (bAmp2, aCrystal, 20, 35, 40, 70, 65, 50).cab (bAmp2, cOff, mCond).dualPan (60, 10)
         .comp (cpOptical, 45, 1).eq (bEq2, 90, -2, 250, -3, 5000, 3, 2.5f, 16000)
         .chorus (bFx1, 0.7f, 35, 40).delay (bDly1, dDigital, 380, sOff, 20, 18).off (bDly1).reverb (rHall, 2.0f, 20, 24)
         .ctls (T (bFx1), T (bDly1)));
    add (PB ("BURNING VIOLET").amp (bAmp1, a800, 65, 50, 65, 58, 55, 58).drive (bOd1, oGreen, 15, 10, 6).off (bOd1)
         .chorus (bFx1, 0.9f, 40, 40).off (bFx1).reverb (rHall, 1.8f, 20, 18).ctls (T (bOd1), T (bFx1)));
    add (PB ("PHAT GAINER").amp (bAmp1, aMark, 70, 58, 50, 58, 55, 55).p (bAmp1, 14, -30)
         .amp (bAmp2, a51, 62, 55, 50, 58, 55, 52).p (bAmp2, 14, 30).ns (-58)
         .soloBoost (bEq2, 5, 3).delay (bDly1, dDigital, 420, s4, 25, 20).off (bDly1).reverb (rRoom, 1.1f, 8, 14)
         .ctls (T (bEq2), T (bDly1)));
    add (PB ("MILD ORGAN SPACE").amp (bAmp1, aBlack, 40, 55, 55, 50, 45, 55).chB (aBrit, 60, 50, 55, 55, 50, 55)
         .octave (bFx1, 40, 0, 35, 70, -10).chorus (bFx2, 0.4f, 45, 45).rotary (bFx3, false, 40).off (bFx3)
         .delay (bDly2, dMod, 520, sOff, 40, 28).reverb (rHall, 3.5f, 35, 30).ctls (ab, T (bFx3)));

    // ===== 04 ====================================================================================
    add (PB ("DIAMOND/CRUNCH").amp (bAmp1, aBoutique, 50, 52, 58, 58, 52, 58).chB (aPlexi, 66, 50, 62, 60, 55, 60)
         .drive (bOd1, oTreble, 40, 5, 2).off (bOd1).drive (bOd2, oCrunch, 45, 0, 0).off (bOd2)
         .reverb (rRoom, 1.3f, 10, 18).ctls (ab, T (bOd2)));
    add (PB ("PEDAL POWER").amp (bAmp1, a800, 62, 50, 62, 58, 55, 55).drive (bOd1, oOpAmp, 45, 5, 0)
         .pitch (bFx1, 12, 60, 100).off (bFx1).delay (bDly1, dDigital, 400, sOff, 25, 20).off (bDly1)
         .reverb (rRoom, 1.2f, 10, 16).ctls (T (bFx1), T (bDly1)));
    add (PB ("PATTERN DELAY X").amp (bAmp1, aBlack, 42, 50, 52, 58, 52, 55)
         .delay (bDly1, dDigital, 375, s8d, 30, 30).delay (bDly2, dPingPong, 250, s8, 35, 22).off (bDly2)
         .reverb (rHall, 2.2f, 20, 20).bpm (120).ctls (T (bDly1), T (bDly2), tap));
    add (PB ("SINGLE COIL AC").amp (bAmp1, aCrystal, 25, 40, 45, 62, 60, 50).cab (bAmp1, cOff, mCond)
         .comp (cpOptical, 50, 2).drive (bOd2, oBlues, 30, 5, 0).off (bOd2)
         .eq (bEq1, 80, -3, 220, -4, 4500, 3.0f, 3.0f, 15000).eq (bEq2, 20, 0, 800, 2, 3000, 2, 0, 12000).off (bEq2)
         .delay (bDly1, dDigital, 320, sOff, 15, 15).off (bDly1).reverb (rHall, 1.8f, 15, 22).ctls (T (bOd2), T (bEq2)));
    add (PB ("CRYSTAL CLOUDS").amp (bAmp1, aCrystal, 35, 50, 50, 62, 55, 50)
         .chorus (bFx1, 0.4f, 60, 55, 12).delay (bDly1, dMod, 480, s4d, 40, 30).dlyMod (bDly1, 0.5f, 35).off (bDly1)
         .reverb (rMod, 6.0f, 40, 38).ctls (T (bFx1), T (bDly1)));

    // ===== 05 ====================================================================================
    add (PB ("TREMOLO REVERB").amp (bAmp1, aBlack, 38, 52, 50, 60, 52, 55).drive (bOd1, oBlues, 40, 0, 0).off (bOd1)
         .trem (bFx1, 5.5f, 60, 40).delay (bDly1, dTape, 360, sOff, 20, 18).off (bDly1)
         .reverb (rSpring, 2.6f, 0, 35).ctls (T (bOd1), T (bDly1)));
    add (PB ("JAZZ HOLLOW").amp (bAmp1, aBlack, 25, 60, 50, 38, 35, 55).cab (bAmp1, c1x12Open, mRibbon, 40)
         .comp (cpOptical, 30, 1).soloBoost (bEq2, 3, 2.5f)
         .delay (bDly1, dAnalog, 300, sOff, 10, 15).off (bDly1).reverb (rRoom, 1.6f, 15, 20).ctls (T (bEq2), T (bDly1)));
    add (PB ("DRY MAX-DRIVE").amp (bAmp1, aMark, 74, 50, 58, 60, 55, 52).cab (bAmp1, c4x12V30, mDyn, 25, 5)
         .drive (bOd1, oGreen, 10, 10, 6).off (bOd1).ns (-58)
         .delay (bDly1, dDigital, 420, sOff, 22, 18).off (bDly1).off (bRev).ctls (T (bOd1), T (bDly1)));
    add (PB ("BASS+GUITAR MIX").amp (bAmp1, aBrit, 50, 50, 58, 58, 52, 55).p (bAmp1, 14, -35)
         .amp (bAmp2, aTweed, 30, 65, 50, 40, 40, 55).cab (bAmp2, c4x10Tweed, mDyn).p (bAmp2, 14, 35)
         .octave (bFx1, 70, 0, 0, 80).drive (bOd1, oCrunch, 40, 0, 0).off (bOd1)
         .chorus (bFx2, 0.6f, 35, 35).off (bFx2).delay (bDly1, dDigital, 380, sOff, 22, 18).off (bDly1)
         .ctls (T (bOd1), T (bDly1)));
    add (PB ("FOOT VOL DRV CTL").amp (bAmp1, aPlexi, 40, 50, 58, 58, 52, 60).chB (aPlexi, 72, 50, 62, 60, 55, 60)
         .fv().delay (bDly1, dAnalog, 380, sOff, 25, 20).off (bDly1).reverb (rRoom, 1.3f, 10, 18).ctls (ab, T (bDly1)));

    // ===== 06 ====================================================================================
    add (PB ("SIMPLE TWEED 87").amp (bAmp1, aTweed, 58, 55, 60, 55, 50, 62).cab (bAmp1, c4x10Tweed, mDyn, 35)
         .chB (aTweed, 72, 55, 62, 58, 52, 65)
         .delay (bDly1, dAnalog, 330, sOff, 20, 18).off (bDly1).reverb (rRoom, 1.4f, 10, 18).ctls (ab, T (bDly1)));
    add (PB ("DOUBLE AMP").amp (bAmp1, aPlexi, 64, 50, 62, 58, 55, 60).p (bAmp1, 14, -60)
         .amp (bAmp2, aRecto, 55, 55, 48, 55, 55, 52).p (bAmp2, 14, 60).ns (-58)
         .drive (bOd1, oGreen, 10, 10, 5).off (bOd1).drive (bOd2, oClassic, 50, 5, 0).off (bOd2)
         .delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1).reverb (rRoom, 1.1f, 8, 14).ctls (T (bOd1), T (bDly1)));
    add (PB ("CLEAN CHO/DLY").amp (bAmp1, aCrystal, 38, 50, 50, 60, 55, 50).comp (cpOptical, 40, 1)
         .chorus (bFx1, 0.8f, 45, 50).delay (bDly1, dDigital, 400, sOff, 30, 26).reverb (rHall, 2.0f, 20, 20)
         .ctls (T (bFx1), T (bDly1)));
    add (PB ("12 STRUNG").amp (bAmp1, aCrystal, 30, 45, 50, 62, 58, 50).comp (cpOptical, 50, 2)
         .octave (bFx3, 0, 0, 45, 100, 15).chorus (bFx1, 1.2f, 25, 30, 4)
         .delay (bDly1, dDigital, 300, sOff, 15, 15).off (bDly1).reverb (rHall, 1.8f, 15, 22).ctls (T (bFx3), T (bDly1)));
    add (PB ("SHRED LEAD").amp (bAmp1, a51, 72, 52, 60, 60, 55, 52).drive (bOd1, oGreen, 5, 15, 6).ns (-56)
         .phaser (bFx1, 1, 0.5f, 60, 40).off (bFx1).delay (bDly1, dDigital, 360, s8d, 28, 22).reverb (rHall, 2.4f, 30, 18)
         .ctls (T (bFx1), T (bDly1)));

    // ===== 07 ====================================================================================
    add (PB ("CRUNCHED").amp (bAmp1, aBrit, 62, 50, 58, 60, 55, 58).drive (bOd1, oTreble, 50, 0, 2).off (bOd1)
         .delay (bDly1, dAnalog, 350, sOff, 22, 18).off (bDly1).reverb (rRoom, 1.2f, 10, 16).ctls (T (bOd1), T (bDly1)));
    add (PB ("CTL2:WARP LEAD").amp (bAmp1, a800, 68, 52, 62, 58, 55, 55).chB (aBlack, 35, 50, 52, 58, 52, 55).ns (-58)
         .pitch (bFx1, -12, 45, 60, 0, 30).off (bFx1).flanger (bFx2, 0.08f, 85, 25, 75, 55).off (bFx2)
         .delay (bDly1, dDigital, 400, sOff, 30, 20).ctls (ab, T (bFx2)));
    add (PB ("JUGGER FLAT LD").amp (bAmp1, aUltra, 74, 55, 50, 58, 55, 52).cab (bAmp1, c4x12Modern, mDynBright, 35)
         .chB (aCrystal, 35, 50, 50, 58, 55, 50).ns (-55).pitch (bFx1, 12, 70, 70).off (bFx1)
         .delay (bDly1, dDigital, 380, s8d, 28, 20).ctls (ab, T (bFx1)));
    add (PB ("BRIT ROCK 1978").amp (bAmp1, a800, 62, 52, 65, 58, 55, 58).chB (aPlexi, 52, 50, 60, 60, 55, 60)
         .phaser (bFx1, 0, 0.6f, 60, 30).off (bFx1).reverb (rRoom, 1.3f, 12, 16).ctls (ab, T (bFx1)));
    add (PB ("CLEAN COMBO").amp (bAmp1, aBlack, 35, 52, 50, 60, 55, 55).vibrato (bFx1, 5.5f, 30).off (bFx1)
         .delay (bDly1, dAnalog, 330, sOff, 18, 16).off (bDly1).reverb (rSpring, 2.0f, 0, 26).ctls (T (bFx1), T (bDly1)));

    // ===== 08 ====================================================================================
    add (PB ("DRIVEN DELUXE").amp (bAmp1, aBlack, 62, 50, 55, 58, 52, 70).sag (bAmp1, 60).cab (bAmp1, c1x12Open, mDyn, 30)
         .trem (bFx3, 4.5f, 55, 30).off (bFx3).delay (bDly1, dTape, 380, sOff, 20, 18).off (bDly1)
         .reverb (rSpring, 2.0f, 0, 24).ctls (T (bFx3), T (bDly1)));
    add (PB ("MS CLEAN").amp (bAmp1, aCrystal, 35, 50, 50, 60, 55, 50).amp (bAmp2, aBlack, 32, 52, 50, 58, 52, 55).dualPan (70)
         .delay (bDly1, dDigital, 380, sOff, 25, 22).off (bDly1).delay (bDly2, dAnalog, 510, sOff, 28, 18).off (bDly2)
         .reverb (rHall, 2.2f, 20, 22).ctls (T (bDly1), T (bDly2)));
    add (PB ("RICH ACOUSTIC").amp (bAmp1, aCrystal, 20, 40, 45, 65, 62, 50).cab (bAmp1, cOff, mCond)
         .comp (cpOptical, 45, 2).eq (bEq1, 90, -3, 220, -5, 5000, 3.5f, 3.5f, 16000)
         .chorus (bFx1, 0.6f, 30, 35).off (bFx1).delay (bDly1, dDigital, 300, sOff, 15, 14).off (bDly1)
         .reverb (rHall, 2.2f, 20, 26).ctls (T (bFx1), T (bDly1)));
    add (PB ("TWO SPEED TREM").amp (bAmp1, aBlack, 40, 52, 52, 58, 52, 55).trem (bFx1, 3.0f, 70, 40)
         .trem (bFx2, 8.0f, 70, 40).off (bFx2).delay (bDly1, dAnalog, 360, sOff, 20, 16).off (bDly1)
         .reverb (rSpring, 2.2f, 0, 28).ctls (T (bFx2), T (bDly1)));
    add (PB ("BOOSTED MAX").amp (bAmp1, a51, 66, 55, 52, 58, 55, 52).drive (bOd1, oBoost, 40, 10, 6)
         .chB (aBlack, 32, 50, 52, 58, 52, 55).ns (-58)
         .delay (bDly1, dDigital, 420, sOff, 25, 20).off (bDly1).reverb (rRoom, 1.0f, 8, 14).ctls (ab, T (bDly1)));

    // ===== 09 ====================================================================================
    add (PB ("OCTFUZZ LEAD").amp (bAmp1, aBrit, 45, 50, 58, 55, 52, 58).drive (bOd1, oOcta, 70, 5, -2)
         .delay (bDly1, dAnalog, 420, sOff, 30, 22).off (bDly1).reverb (rRoom, 1.6f, 12, 20).off (bRev).ctls (T (bRev), T (bDly1)));
    add (PB ("PSYCHEDELIC BLUES").amp (bAmp1, aPlexi, 52, 50, 60, 58, 55, 65).drive (bOd1, oVFuzz, 55, 0, -2)
         .univ (bFx1, 2.2f, 70).chain (kChainPreFx1).reverb (rRoom, 1.6f, 12, 20).off (bRev).ctls (T (bFx1), T (bRev)));
    add (PB ("BRITISH CRUNCH").amp (bAmp1, aBrit, 62, 50, 58, 60, 55, 60).trem (bFx3, 5.0f, 50, 30).off (bFx3)
         .drive (bOd1, oTreble, 45, 0, 2).off (bOd1).soloBoost (bEq2, 3, 3).reverb (rRoom, 1.3f, 10, 18)
         .ctls (T (bFx3), T (bOd1)));
    add (PB ("FUNKY RHYTHM").amp (bAmp1, aBlack, 32, 50, 58, 60, 55, 55).comp (cpVca, 60, 2, 35)
         .touchWah (bFx1, false, 65, 35, 65, 35).drive (bOd1, oBlues, 30, 5, 0).off (bOd1)
         .octave (bFx2, 0, 0, 35, 100).off (bFx2).reverb (rRoom, 0.9f, 5, 14).ctls (T (bOd1), T (bFx2)));
    add (PB ("LOW AND DIRTY").amp (bAmp1, aRecto, 58, 65, 45, 50, 45, 55).drive (bOd1, oMuff, 40, -10, -2)
         .phaser (bFx2, 1, 0.3f, 55, 45).off (bFx2).ns (-58).delay (bDly1, dAnalog, 420, sOff, 25, 18).off (bDly1)
         .ctls (T (bFx2), T (bDly1)));

    // ===== 10 ====================================================================================
    add (PB ("WAH SOLO").amp (bAmp1, a800, 66, 50, 62, 58, 55, 55).wah (0, 55, 60)
         .delay (bDly1, dDigital, 400, sOff, 28, 22).off (bDly1).reverb (rHall, 2.0f, 20, 18).off (bRev).ctls (T (bRev), T (bDly1)));
    add (PB ("FUSION LEAD").amp (bAmp1, aBoutique, 66, 50, 62, 55, 52, 55).comp (cpVca, 35, 1, 60)
         .chorus (bFx1, 0.7f, 30, 35).off (bFx1).delay (bDly1, dDigital, 420, s8d, 28, 22).reverb (rHall, 2.4f, 30, 22)
         .ctls (T (bFx1), T (bDly1)));
    add (PB ("OVERTONES").amp (bAmp1, aBlack, 45, 50, 55, 58, 52, 55).octave (bFx1, 35, 0, 40, 80)
         .delay (bDly1, dDigital, 380, sOff, 25, 20).off (bDly1).reverb (rHall, 2.0f, 20, 22).ctls (T (bFx1), T (bDly1)));
    add (PB ("MONO SYNTH LEAD").amp (bAmp1, aBrit, 55, 50, 58, 55, 52, 55).drive (bOd1, oOcta, 80, 15, -4)
         .flanger (bFx2, 0.3f, 60, 30, 70, 50).off (bFx2).pitch (bFx1, 12, 50, 100).off (bFx1).touchWah (bFx3, false, 70, 25, 70, 30)
         .delay (bDly1, dDigital, 330, sOff, 25, 18).ctls (T (bFx2), T (bFx1)));
    add (PB ("ROCKABILLY CUTZ").amp (bAmp1, aTweed, 50, 48, 55, 62, 55, 60).bright (bAmp1).cab (bAmp1, c1x12Open, mDyn)
         .drive (bOd1, oBoost, 35, 10, 4).off (bOd1)
         .delay (bDly1, dTape, 110, sOff, 10, 30).dlyTone (bDly1, 4500).reverb (rSpring, 1.6f, 0, 22).ctls (T (bOd1), T (bDly1)));

    // ===== 11 ====================================================================================
    add (PB ("CRUNCH VIB/CHO-1").amp (bAmp1, aBrit, 58, 50, 58, 58, 52, 58).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .chorus (bFx1, 0.5f, 50, 50, 12, -10).vibrato (bFx3, 6.0f, 40).off (bFx3)
         .delay (bDly1, dAnalog, 380, sOff, 20, 18).off (bDly1).ctls (ab, T (bFx3)));
    add (PB ("MAXIMUM 451 BEND").amp (bAmp1, a51, 72, 52, 55, 58, 55, 52).cab (bAmp1, c4x12V30, mCond, 35)
         .chB (aCrystal, 35, 50, 50, 58, 55, 50).ns (-56).pitch (bFx1, 12, 80, 30).off (bFx1)
         .delay (bDly1, dDigital, 400, sOff, 25, 18).ctls (ab, T (bFx1)));
    add (PB ("MELLOW JAZZ CLN").amp (bAmp1, aBlack, 22, 62, 52, 35, 30, 55).cab (bAmp1, c1x12Open, mRibbon, 45)
         .chB (aCrystal, 25, 58, 50, 40, 35, 50).comp (cpOptical, 25, 1).soloBoost (bEq2, 3, 2.5f)
         .reverb (rRoom, 1.5f, 15, 20).ctls (ab, T (bEq2)));
    add (PB ("CRYSTAL OCT FUZZ").amp (bAmp1, aCrystal, 40, 50, 55, 58, 55, 50).chB (aCrystal, 30, 50, 50, 60, 55, 50)
         .drive (bOd1, oOcta, 70, 0, -4).eq (bEq2, 80, 0, 700, 3, 3000, -2, -2, 9000).off (bEq2)
         .reverb (rRoom, 1.2f, 10, 16).ctls (ab, T (bEq2)));
    add (PB ("BRIT STACK 57").amp (bAmp1, aPlexi, 66, 50, 62, 60, 55, 60).cab (bAmp1, c4x12Green, mDyn, 25)
         .chB (aPlexi, 40, 50, 60, 58, 52, 60)
         .delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1).reverb (rRoom, 1.3f, 10, 16).ctls (ab, T (bDly1)));

    // ===== 12 ====================================================================================
    add (PB ("VINTAGE SPACE").amp (bAmp1, aBlack, 48, 50, 55, 58, 52, 62).drive (bOd1, oMuff, 45, 5, -2).off (bOd1)
         .rotary (bFx2, false, 25).off (bFx2).delay (bDly1, dTape, 440, sOff, 35, 26).delay (bDly2, dTape, 660, sOff, 25, 18).off (bDly2)
         .reverb (rHall, 2.8f, 30, 26).ctls (T (bFx2), T (bDly2)));
    add (PB ("BRIT WALL").amp (bAmp1, a800, 70, 52, 62, 58, 55, 58).p (bAmp1, 14, -45)
         .amp (bAmp2, aPlexi, 66, 50, 62, 60, 55, 60).p (bAmp2, 14, 45).ns (-58).soloBoost (bEq2, 4, 3)
         .delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1).reverb (rRoom, 1.2f, 10, 14).ctls (T (bEq2), T (bDly1)));
    add (PB ("WILD STEREO").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).chorus (bFx1, 0.9f, 60, 55, 10)
         .delay (bDly1, dPingPong, 375, s8d, 35, 30).delay (bDly2, dDigital, 500, s4, 25, 15)
         .reverb (rHall, 2.4f, 25, 22).bpm (120).ctls (tap, T (bDly1)));
    add (PB ("SPRINGY BLUES").amp (bAmp1, aTweed, 55, 55, 58, 55, 50, 62).drive (bOd1, oBlues, 45, 5, 0).off (bOd1)
         .delay (bDly1, dAnalog, 320, sOff, 18, 16).off (bDly1).reverb (rSpring, 2.8f, 0, 34).ctls (T (bOd1), T (bDly1)));
    add (PB ("VINTAGE VIBE").amp (bAmp1, aPlexi, 50, 50, 60, 58, 52, 62).univ (bFx1, 2.6f, 75).chain (kChainPreFx1)
         .drive (bOd1, oVFuzz, 55, 0, -2).off (bOd1).delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1)
         .ctls (T (bOd1), T (bDly1)));

    // ===== 13 ====================================================================================
    add (PB ("GIG READY").amp (bAmp1, aBlack, 38, 50, 52, 58, 52, 55).chB (a800, 62, 50, 62, 58, 55, 55).soloBoost (bEq2, 4, 3)
         .delay (bDly1, dDigital, 400, sOff, 25, 20).off (bDly1).reverb (rRoom, 1.4f, 12, 18).fv().ctls (ab, T (bDly1)));
    add (PB ("GREEN STEW").amp (bAmp1, aBlack, 48, 52, 55, 58, 52, 60).drive (bOd1, oGreen, 55, 5, 2)
         .phaser (bFx1, 0, 0.5f, 60, 35).off (bFx1).delay (bDly1, dAnalog, 380, sOff, 20, 18).off (bDly1)
         .reverb (rRoom, 1.3f, 10, 18).ctls (T (bFx1), T (bDly1)));
    add (PB ("EDGY DELAY").amp (bAmp1, aBrit, 52, 48, 55, 62, 55, 58).delay (bDly1, dDigital, 375, s8d, 30, 32)
         .delay (bDly2, dDigital, 500, s4, 25, 18).reverb (rRoom, 1.4f, 12, 16).bpm (125).ctls (tap, T (bDly1)));
    add (PB ("ORCHESTRAL STACK").amp (bAmp1, aBrit, 70, 50, 62, 55, 50, 62).drive (bOd1, oTreble, 60, 5, 3)
         .chorus (bFx1, 0.3f, 25, 30, 15).delay (bDly1, dDigital, 800, sOff, 20, 26).delay (bDly2, dDigital, 1600, sOff, 15, 18)
         .reverb (rHall, 2.2f, 20, 18).ctls (T (bDly1), tap));
    add (PB ("DELUXE CRUNCH").amp (bAmp1, aBlack, 58, 50, 58, 58, 52, 70).sag (bAmp1, 55).chB (aBlack, 35, 50, 52, 60, 52, 55)
         .drive (bOd1, oBlues, 35, 5, 2).off (bOd1).reverb (rSpring, 1.8f, 0, 22).ctls (ab, T (bOd1)));

    // ===== 14 ====================================================================================
    add (PB ("DEFRETTER").amp (bAmp1, aBoutique, 52, 52, 60, 52, 50, 55).chB (aCrystal, 30, 52, 50, 55, 52, 50)
         .slowGear (bFx1, 55, 180).chorus (bFx2, 0.4f, 30, 35, 12).vibrato (bFx3, 4.5f, 30, 60).off (bFx3)
         .reverb (rHall, 2.4f, 25, 24).ctls (ab, T (bFx3)));
    add (PB ("STEREO TREMOLO").amp (bAmp1, aBlack, 40, 52, 52, 58, 52, 55).trem (bFx1, 4.5f, 70, 40, true)
         .pitch (bFx3, -12, 60, 70, 0, 20).off (bFx3).reverb (rSpring, 2.2f, 0, 28).ctls (T (bFx3), T (bFx1)));
    add (PB ("FLYING WAH").amp (bAmp1, aPlexi, 62, 50, 60, 58, 55, 60).touchWah (bFx1, false, 70, 30, 70, 30)
         .delay (bDly1, dPingPong, 375, s8d, 30, 24).reverb (rRoom, 1.4f, 12, 18).bpm (120).ctls (T (bDly1), tap));
    add (PB ("JAZZ OF TODAY").amp (bAmp1, aCrystal, 28, 58, 52, 42, 40, 50).chB (aBoutique, 55, 55, 60, 50, 45, 55)
         .comp (cpOptical, 30, 1).delay (bDly1, dAnalog, 360, sOff, 18, 18).off (bDly1).reverb (rHall, 2.0f, 20, 20)
         .ctls (ab, T (bDly1)));
    add (PB ("BLUES GUITAR TX").amp (bAmp1, aBlack, 52, 52, 58, 58, 52, 65).drive (bOd1, oGreen, 40, 10, 2).off (bOd1)
         .delay (bDly1, dAnalog, 340, sOff, 18, 16).off (bDly1).reverb (rRoom, 1.5f, 12, 20).ctls (T (bOd1), T (bDly1)));

    // ===== 15 ====================================================================================
    add (PB ("SHOEGAZER").amp (bAmp1, aBlack, 50, 55, 50, 55, 50, 55).chB (aBlack, 30, 55, 50, 55, 50, 55)
         .drive (bOd1, oMuff, 65, 10, -3).flanger (bFx1, 0.12f, 50, 30, 40, 40).chorus (bFx2, 0.3f, 60, 50)
         .delay (bDly1, dReverse, 640, sOff, 35, 25).off (bDly1).reverb (rMod, 8.5f, 40, 45).ctls (ab, T (bDly1)));
    add (PB ("OVERTONE LEAD").amp (bAmp1, a800, 66, 52, 62, 58, 55, 55).chB (aCrystal, 35, 50, 50, 58, 55, 50)
         .octave (bFx1, 0, 0, 35, 100).ns (-58).delay (bDly1, dDigital, 400, sOff, 28, 22).off (bDly1)
         .reverb (rHall, 2.2f, 25, 18).ctls (ab, T (bDly1)));
    add (PB ("PRE REVERB RETRO").amp (bAmp1, aTweed, 52, 55, 58, 55, 50, 62).chB (aTweed, 30, 55, 55, 58, 50, 60)
         .reverb (rSpring, 2.4f, 0, 38).chain (kChainPreRev).trem (bFx1, 5.0f, 55, 40).off (bFx1)
         .eq (bEq2, 120, 0, 900, 3, 3000, -2, -4, 6000).off (bEq2).ctls (ab, T (bFx1)));
    add (PB ("LATE 60s > VIB").amp (bAmp1, aPlexi, 55, 50, 60, 58, 55, 65).drive (bOd1, oVFuzz, 50, 5, -2)
         .univ (bFx2, 2.4f, 70).delay (bDly1, dTape, 380, sOff, 22, 18).off (bDly1).ctls (T (bFx2), T (bDly1)));
    add (PB ("STEP PHASER").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .phaser (bFx1, 1, 2.0f, 75, 40, 70).delay (bDly1, dDigital, 375, s8d, 25, 20).off (bDly1).bpm (120)
         .ctls (ab, T (bDly1)));

    // ===== 16 ====================================================================================
    add (PB ("ORGANISH DELAY").amp (bAmp1, aBrit, 45, 55, 55, 50, 45, 55).chB (aBlack, 30, 55, 52, 52, 48, 55)
         .octave (bFx2, 45, 0, 40, 60, -15).slowGear (bFx3, 55, 120).phaser (bFx1, 0, 0.4f, 50, 30).off (bFx1)
         .delay (bDly1, dDigital, 450, sOff, 35, 28).reverb (rHall, 2.4f, 25, 24).ctls (ab, T (bFx1)));
    add (PB ("SP PAN CTL2:BPM").amp (bAmp1, aCrystal, 38, 50, 50, 60, 55, 50).trem (bFx3, 4.0f, 85, 60, true)
         .delay (bDly1, dPingPong, 375, s8d, 30, 24).reverb (rHall, 2.0f, 20, 20).bpm (110).ctls (T (bFx3), tap));
    add (PB ("DOUBLE MAX-DRIVE").amp (bAmp1, aMark, 70, 52, 58, 60, 55, 52).chB (a51, 74, 55, 52, 58, 55, 52)
         .drive (bOd1, oGreen, 10, 10, 6).ns (-58).delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1)
         .reverb (rRoom, 1.1f, 8, 14).ctls (ab, T (bDly1)));
    add (PB ("FILTERED DELAY").amp (bAmp1, aBlack, 42, 50, 52, 58, 52, 55).chB (aBrit, 60, 50, 58, 58, 52, 58)
         .delay (bDly1, dAnalog, 375, s8d, 40, 32).dlyTone (bDly1, 1800, 400).dlyMod (bDly1, 0.4f, 25)
         .reverb (rRoom, 1.4f, 12, 18).bpm (118).ctls (ab, tap));
    add (PB ("MULTIPLE EFFECTS").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).comp (cpVca, 40, 1)
         .phaser (bFx1, 0, 0.6f, 55, 30).flanger (bFx2, 0.25f, 50, 35, 50, 40).off (bFx2).chorus (bFx3, 0.8f, 40, 40).off (bFx3)
         .delay (bDly1, dDigital, 400, sOff, 28, 22).reverb (rHall, 2.0f, 20, 20).ctls (T (bFx2), T (bFx3)));

    // ===== 17 ====================================================================================
    add (PB ("CTL1:DIMINISH DL").amp (bAmp1, aBoutique, 55, 52, 60, 55, 52, 55).chB (aBlack, 32, 50, 52, 58, 52, 55)
         .pitch (bFx3, 3, 40, 100).delay (bDly1, dDigital, 400, sOff, 35, 26).off (bDly1).reverb (rHall, 2.2f, 25, 22)
         .ctls (ab, T (bDly1)));
    add (PB ("P.SHIFT DELAY").amp (bAmp1, aBlack, 45, 50, 55, 58, 52, 55).pitch (bFx1, 7, 40, 100, 0, 120)
         .delay (bDly1, dDigital, 450, sOff, 30, 24).delay (bDly2, dDigital, 300, sOff, 25, 18).off (bDly2)
         .reverb (rHall, 2.2f, 20, 20).ctls (T (bFx1), T (bDly2)));
    add (PB ("SITAR+AG STEREO").amp (bAmp1, aCrystal, 30, 40, 55, 65, 60, 50).cab (bAmp1, cOff, mCond)
         .amp (bAmp2, aCrystal, 25, 40, 50, 62, 60, 50).cab (bAmp2, cOff, mCond).dualPan (70)
         .ring (bFx1, 1600, 20, 90).eq (bEq1, 150, -4, 1200, 5, 3500, 4, 2, 14000).comp (cpOptical, 50, 2)
         .delay (bDly1, dDigital, 320, sOff, 18, 16).off (bDly1).reverb (rHall, 2.2f, 20, 24).ctls (T (bFx1), T (bDly1)));
    add (PB ("TRADITIONAL RT").amp (bAmp1, aBlack, 45, 52, 55, 55, 50, 58).chB (aBrit, 62, 50, 58, 58, 52, 58)
         .rotary (bFx2, false, 40).reverb (rRoom, 1.3f, 10, 18).ctls (ab, T (bFx2)));
    add (PB ("PROG METAL").amp (bAmp1, aUltra, 72, 55, 48, 60, 58, 50).cab (bAmp1, c4x12Modern, mDyn, 30)
         .chB (aCrystal, 35, 50, 50, 58, 55, 50).drive (bOd1, oGreen, 0, 15, 6).ns (-52)
         .eq (bEq1, 80, 0, 500, -3, 2000, 0, 0, 9500).delay (bDly1, dDigital, 380, s8d, 25, 18).off (bDly1)
         .ctls (ab, T (bDly1)));

    // ===== 18 ====================================================================================
    add (PB ("SWELLING AMBIENCE").amp (bAmp1, aBlack, 42, 50, 50, 55, 50, 52).comp (cpSustainer, 50, 1).off (bComp)
         .slowGear (bFx1, 65, 650).delay (bDly1, dMod, 500, s4d, 45, 34).dlyMod (bDly1, 0.5f, 35)
         .reverb (rMod, 7.5f, 45, 42).ctls (T (bComp), T (bDly1)));
    add (PB ("TR SPEED CHANGES").amp (bAmp1, aBlack, 40, 52, 52, 58, 52, 55).chB (aBrit, 60, 50, 58, 58, 52, 58)
         .trem (bFx2, 3.5f, 65, 40).trem (bFx1, 8.5f, 65, 40).off (bFx1).reverb (rSpring, 2.0f, 0, 26).ctls (ab, T (bFx1)));
    add (PB ("BUTTERSMOOTH LD").amp (bAmp1, aBoutique, 70, 50, 62, 50, 48, 55).cab (bAmp1, c2x12Open, mRibbon, 35)
         .drive (bOd1, oTransparent, 25, -5, 4).off (bOd1).delay (bDly1, dAnalog, 430, sOff, 30, 24)
         .reverb (rHall, 2.6f, 30, 22).ctls (T (bOd1), T (bDly1)));
    add (PB ("TEXAS TRIO LP").amp (bAmp1, aPlexi, 62, 52, 62, 55, 52, 62).drive (bOd1, oGreen, 45, -5, 2)
         .drive (bOd2, oCrunch, 40, 0, 0).off (bOd2).delay (bDly1, dAnalog, 320, sOff, 15, 15).off (bDly1)
         .reverb (rRoom, 1.2f, 10, 16).ctls (T (bOd2), T (bDly1)));
    add (PB ("SCRIPT PHASED MS").amp (bAmp1, aPlexi, 58, 50, 60, 58, 55, 62).amp (bAmp2, aBrit, 52, 50, 58, 58, 52, 58).dualPan (60)
         .phaser (bFx1, 0, 0.35f, 60, 25).chain (kChainPreFx1).delay (bDly2, dAnalog, 400, sOff, 25, 18).off (bDly2)
         .ctls (T (bFx1), T (bDly2)));

    // ===== 19 ====================================================================================
    add (PB ("COLD SHOOTING>ST").amp (bAmp1, aBlack, 52, 50, 58, 60, 55, 62).bright (bAmp1)
         .drive (bOd1, oTreble, 40, 10, 2).vibrato (bFx1, 5.0f, 35).off (bFx1)
         .delay (bDly1, dAnalog, 300, sOff, 15, 16).reverb (rSpring, 2.0f, 0, 26).ctls (T (bFx1), T (bDly1)));
    add (PB ("AC GTR'S LOVE IT").amp (bAmp1, aCrystal, 20, 40, 45, 65, 62, 50).cab (bAmp1, cOff, mCond)
         .comp (cpOptical, 45, 2).eq (bEq1, 90, -3, 220, -5, 5000, 3.5f, 3.5f, 16000)
         .chorus (bFx2, 0.5f, 35, 40).off (bFx2).delay (bDly1, dDigital, 360, sOff, 20, 18).off (bDly1)
         .reverb (rHall, 2.4f, 25, 26).ctls (T (bFx2), T (bDly1)));
    add (PB ("BRIDGE OF VIBES").amp (bAmp1, aBrit, 60, 50, 60, 55, 50, 62).chB (aBlack, 38, 50, 52, 58, 52, 55)
         .drive (bOd1, oVFuzz, 50, 0, -2).off (bOd1).univ (bFx1, 1.2f, 75, false, 65).chain (kChainPreFx1)
         .reverb (rHall, 2.6f, 25, 26).ctls (ab, T (bOd1)));
    add (PB ("DREADNOUGHT SLIDE").amp (bAmp1, aCrystal, 22, 45, 50, 60, 58, 50).cab (bAmp1, cOff, mCond)
         .comp (cpOptical, 55, 2).eq (bEq1, 80, -2, 250, -4, 3500, 3, 2.5f, 14000)
         .delay (bDly1, dAnalog, 380, sOff, 20, 18).off (bDly1).reverb (rHall, 2.4f, 20, 28).off (bRev).ctls (T (bRev), T (bDly1)));
    add (PB ("BROWN ON STEROIDS").amp (bAmp1, a51, 70, 52, 58, 58, 55, 55).cab (bAmp1, c4x12Green, mDyn, 25)
         .chB (aCrystal, 35, 50, 50, 58, 55, 50).drive (bOd1, oBoost, 30, 10, 5).flanger (bFx1, 0.15f, 50, 30, 50, 35).off (bFx1)
         .ns (-56).delay (bDly1, dDigital, 380, sOff, 20, 18).off (bDly1).reverb (rPlate, 1.8f, 15, 18).ctls (ab, T (bDly1)));

    // ===== 20 ====================================================================================
    add (PB ("ROTO VIBES").amp (bAmp1, aBrit, 52, 52, 58, 56, 52, 60).univ (bFx1, 2.0f, 70).rotary (bFx2, false, 35).off (bFx2)
         .chain (kChainPreFx1).drive (bOd1, oBlues, 40, 0, 0).reverb (rRoom, 1.4f, 12, 18).ctls (T (bFx1), T (bFx2)));
    add (PB ("HEMISPHERICAL").amp (bAmp1, aCrystal, 35, 50, 50, 60, 55, 50).chorus (bFx1, 0.25f, 65, 55, 15)
         .pitch (bFx3, 12, 20, 100, 0, 80).delay (bDly1, dMod, 560, sOff, 45, 32).dlyMod (bDly1, 0.4f, 35).off (bDly1)
         .reverb (rMod, 9.0f, 50, 46).ctls (T (bFx1), T (bDly1)));
    add (PB ("RINGMOD BASS").amp (bAmp1, aTweed, 40, 62, 52, 45, 40, 55).cab (bAmp1, c4x10Tweed, mDyn)
         .octave (bFx2, 70, 0, 0, 60).ring (bFx1, 220, 50, 60).off (bFx1).ctls (T (bFx2), T (bFx1)));
    add (PB ("FRETLESS GUITAR").amp (bAmp1, aBoutique, 55, 52, 60, 50, 48, 55).slowGear (bFx1, 55, 160)
         .chorus (bFx2, 0.35f, 40, 40, 14).vibrato (bFx3, 4.0f, 22, 70).delay (bDly1, dAnalog, 420, sOff, 25, 20)
         .reverb (rHall, 2.6f, 25, 24).ctls (T (bFx1), T (bFx2)));
    add (PB ("MEAN CLEAN").amp (bAmp1, aBlack, 42, 50, 58, 62, 58, 62).bright (bAmp1).chB (aPlexi, 62, 50, 60, 58, 55, 60)
         .comp (cpVca, 40, 2, 50).delay (bDly1, dAnalog, 340, sOff, 18, 16).off (bDly1).reverb (rSpring, 1.8f, 0, 22)
         .ctls (ab, T (bDly1)));

    // ===== 21 ====================================================================================
    add (PB ("SLICE AND DICE").amp (bAmp1, aBrit, 58, 50, 58, 58, 52, 58).slicer (bFx1, 3, 2, 95, 15)
         .delay (bDly1, dDigital, 375, s8d, 25, 20).bpm (120).ctls (T (bFx1), tap));
    add (PB ("OCTFUZZ>NECK PU").amp (bAmp1, aBlack, 48, 48, 55, 58, 55, 62).drive (bOd1, oOcta, 65, 15, -3)
         .univ (bFx3, 2.4f, 65).off (bFx3).reverb (rRoom, 1.4f, 12, 18).ctls (T (bFx3), T (bOd1)));
    add (PB ("HEAVY PARKING").amp (bAmp1, aRecto, 68, 60, 45, 55, 52, 55).ns (-55).chorus (bFx1, 0.5f, 35, 30).off (bFx1)
         .delay (bDly1, dDigital, 420, sOff, 22, 16).off (bDly1).reverb (rRoom, 1.0f, 8, 12).ctls (T (bFx1), T (bDly1)));
    add (PB ("CLEAN + PAD").amp (bAmp1, aCrystal, 35, 50, 50, 60, 55, 50).slowGear (bFx2, 65, 800).pitch (bFx3, 12, 25, 100, 0, 100)
         .delay (bDly1, dMod, 520, sOff, 45, 30).dlyMod (bDly1, 0.4f, 30).reverb (rMod, 8.0f, 45, 44).ctls (T (bFx2), T (bFx3)));
    add (PB ("MAX HI-GAIN LEAD").amp (bAmp1, a51, 76, 52, 58, 60, 55, 52).drive (bOd1, oGreen, 5, 15, 6).ns (-55)
         .chorus (bFx1, 0.6f, 30, 30).off (bFx1).delay (bDly1, dDigital, 380, s8d, 28, 22).reverb (rHall, 2.2f, 25, 18)
         .ctls (T (bFx1), T (bOd1)));

    // ===== 22 ====================================================================================
    add (PB ("DRIVE + BASS").amp (bAmp1, a800, 62, 55, 60, 58, 55, 55).octave (bFx1, 55, 0, 0, 90)
         .chorus (bFx2, 0.6f, 30, 30).off (bFx2).reverb (rRoom, 1.2f, 10, 14).ctls (T (bFx2), T (bFx1)));
    add (PB ("PRIME SHIMMER").amp (bAmp1, aBlack, 45, 50, 52, 58, 52, 55).drive (bOd1, oBlues, 45, 5, 0).off (bOd1)
         .pitch (bFx2, 12, 35, 100, 0, 80).delay (bDly1, dMod, 500, sOff, 40, 28).reverb (rMod, 8.0f, 45, 44)
         .ctls (T (bOd1), T (bFx2)));
    add (PB ("AETHER SHIMMER").amp (bAmp1, aCrystal, 38, 50, 50, 58, 55, 50).drive (bOd1, oTransparent, 30, 0, 2).off (bOd1)
         .pitch (bFx3, 12, 25, 100, 0, 120).delay (bDly1, dMod, 650, sOff, 55, 32).dlyMod (bDly1, 0.3f, 45)
         .reverb (rMod, 10.0f, 50, 48).ctls (T (bOd1), T (bDly1)));
    add (PB ("FLANGER REVERB").amp (bAmp1, aBlack, 45, 52, 52, 58, 52, 55).chB (aPlexi, 60, 50, 60, 58, 55, 60)
         .flanger (bFx1, 0.2f, 60, 35, 55, 50).chorus (bFx2, 0.6f, 40, 40).off (bFx2).reverb (rHall, 3.0f, 30, 32)
         .ctls (ab, T (bFx2)));
    add (PB ("PANNING DELAY").amp (bAmp1, aBlack, 42, 50, 52, 58, 52, 55).chB (aBrit, 60, 50, 58, 58, 52, 58)
         .delay (bDly1, dPingPong, 400, s4, 35, 30).eq (bEq2, 20, 0, 900, 3, 2500, 2, 0, 20000, 2).off (bEq2)
         .reverb (rRoom, 1.4f, 12, 18).ctls (ab, T (bEq2)));

    // ===== 23 ====================================================================================
    add (PB ("DRIVE + ORGAN").amp (bAmp1, aBrit, 62, 55, 58, 55, 50, 60).drive (bOd1, oCrunch, 40, 0, 0)
         .octave (bFx1, 50, 25, 40, 50, -20).rotary (bFx2, false, 45).ctls (T (bFx1), T (bFx2)));
    add (PB ("PRIME MAX-CRUNCH").amp (bAmp1, aPlexi, 64, 50, 62, 60, 55, 62).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .drive (bOd1, oTreble, 40, 5, 2).delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1)
         .reverb (rRoom, 1.3f, 10, 16).ctls (ab, T (bDly1)));
    add (PB ("HEAVY MAX-METAL").amp (bAmp1, aUltra, 74, 58, 45, 60, 58, 52).drive (bOd1, oGreen, 0, 15, 6).ns (-52)
         .octave (bFx1, 50, 0, 0, 90).off (bFx1).delay (bDly1, dDigital, 400, sOff, 20, 16).off (bDly1)
         .ctls (T (bFx1), T (bDly1)));
    add (PB ("+1OCT CHORUS").amp (bAmp1, aCrystal, 38, 50, 50, 60, 55, 50).chB (aBrit, 58, 50, 58, 58, 52, 58)
         .octave (bFx1, 0, 0, 40, 100).chorus (bFx2, 0.7f, 45, 50).phaser (bFx3, 0, 0.5f, 55, 30).off (bFx3)
         .reverb (rHall, 2.0f, 20, 22).ctls (ab, T (bFx3)));
    add (PB ("CLEAN + DRIVE").amp (bAmp1, aCrystal, 35, 50, 50, 60, 55, 50).amp (bAmp2, a800, 66, 52, 62, 58, 55, 55)
         .dualPan (50, -40).reverb (rRoom, 1.4f, 12, 18).delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1)
         .ctls (T (bAmp2), T (bDly1)));

    // ===== 24 ====================================================================================
    add (PB ("SUPER OCTAVE").amp (bAmp1, a800, 64, 50, 62, 58, 55, 55).drive (bOd1, oOpAmp, 40, 5, 0).off (bOd1)
         .pitch (bFx1, 12, 55, 90).delay (bDly1, dDigital, 400, sOff, 25, 20).ctls (T (bOd1), T (bFx1)));
    add (PB ("TIGHT ECHO LEAD").amp (bAmp1, aMark, 70, 48, 60, 60, 55, 52).ns (-58)
         .delay (bDly1, dDigital, 140, sOff, 15, 30).delay (bDly2, dDigital, 420, sOff, 22, 16)
         .eq (bEq2, 100, 0, 900, 3, 2500, 2, 0, 9000, 2).off (bEq2).trem (bFx1, 7.0f, 50, 30).off (bFx1)
         .ctls (T (bEq2), T (bFx1)));
    add (PB ("DIST + CLEAN REV").amp (bAmp1, aCrystal, 35, 50, 50, 60, 55, 50).amp (bAmp2, a51, 70, 55, 55, 58, 55, 52)
         .dualPan (55).delay (bDly2, dDigital, 450, sOff, 25, 20).chorus (bFx2, 0.7f, 40, 40).off (bFx2)
         .reverb (rHall, 2.4f, 25, 24).ns (-60).ctls (T (bDly2), T (bFx2)));
    add (PB ("CRYSTAL CLEAN").amp (bAmp1, aCrystal, 40, 50, 50, 62, 58, 50).bright (bAmp1).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .phaser (bFx1, 0, 0.4f, 50, 25).off (bFx1).reverb (rHall, 2.0f, 20, 22).ctls (ab, T (bFx1)));
    add (PB ("PANNING PHASE").amp (bAmp1, aBlack, 42, 50, 52, 58, 52, 55).chB (aBrit, 60, 50, 58, 58, 52, 58)
         .phaser (bFx1, 3, 0.4f, 70, 35).trem (bFx2, 1.5f, 50, 50, true).delay (bDly1, dDigital, 400, sOff, 25, 20).off (bDly1)
         .ctls (ab, T (bDly1)));

    // ===== 25 ====================================================================================
    add (PB ("DEEP PAD ECHO").amp (bAmp1, aBlack, 42, 52, 50, 55, 50, 52).drive (bOd1, oBlues, 40, 0, 0).off (bOd1)
         .slowGear (bFx1, 65, 700).delay (bDly1, dTape, 600, sOff, 55, 36).delay (bDly2, dMod, 900, sOff, 40, 22)
         .reverb (rMod, 8.0f, 40, 40).soloBoost().ctls (T (bOd1), T (bEq2)));
    add (PB ("FAST MOD PHASE").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).phaser (bFx1, 1, 4.5f, 70, 45)
         .chorus (bFx2, 1.5f, 40, 40).off (bFx2).delay (bDly1, dDigital, 380, sOff, 22, 18).off (bDly1).ctls (T (bFx2), T (bDly1)));
    add (PB ("VIBRATREMOLO").amp (bAmp1, aBlack, 40, 52, 52, 58, 52, 55).vibrato (bFx1, 5.5f, 35).trem (bFx2, 5.5f, 55, 35)
         .chorus (bFx3, 0.6f, 40, 40).off (bFx3).delay (bDly1, dAnalog, 360, sOff, 20, 18).off (bDly1)
         .reverb (rSpring, 2.0f, 0, 26).ctls (T (bDly1), T (bFx3)));
    add (PB ("LIGHT CHORUS LD").amp (bAmp1, aBoutique, 64, 50, 60, 55, 52, 55).comp (cpVca, 35, 1).off (bComp)
         .chorus (bFx2, 0.6f, 30, 32).slowGear (bFx1, 60, 300).off (bFx1).delay (bDly1, dDigital, 420, sOff, 28, 22)
         .reverb (rHall, 2.2f, 25, 20).ctls (T (bComp), T (bFx1)));
    add (PB ("RINGMOD BELL").amp (bAmp1, aCrystal, 35, 45, 50, 60, 58, 50).chB (aBrit, 55, 50, 58, 58, 52, 58)
         .ring (bFx1, 880, 55, 40).delay (bDly1, dDigital, 420, sOff, 35, 26).off (bDly1).reverb (rHall, 2.8f, 30, 30)
         .ctls (ab, T (bDly1)));

    // ===== 26 ====================================================================================
    add (PB ("FOR NYLON STRING").amp (bAmp1, aCrystal, 18, 45, 48, 58, 55, 50).cab (bAmp1, cOff, mCond)
         .comp (cpOptical, 35, 1).eq (bEq1, 70, -1, 250, -3, 4000, 2, 1.5f, 12000).chorus (bFx1, 0.5f, 25, 30).off (bFx1)
         .delay (bDly1, dDigital, 380, sOff, 18, 15).off (bDly1).reverb (rHall, 2.2f, 20, 26).ctls (T (bFx1), T (bDly1)));
    add (PB ("GROOVY FUNK").amp (bAmp1, aBlack, 30, 48, 58, 62, 58, 55).comp (cpVca, 60, 2, 30)
         .touchWah (bFx2, false, 60, 40, 60, 30).phaser (bFx1, 0, 0.8f, 55, 30).off (bFx1).chorus (bFx3, 0.8f, 35, 35).off (bFx3)
         .reverb (rRoom, 0.9f, 5, 14).ctls (T (bFx1), T (bFx3)));
    add (PB ("THINLINE JAZZ").amp (bAmp1, aBlack, 28, 58, 52, 45, 40, 55).cab (bAmp1, c1x12Open, mRibbon, 40)
         .chB (aBoutique, 52, 55, 58, 50, 45, 55).comp (cpOptical, 25, 1).chorus (bFx1, 0.4f, 30, 30).off (bFx1)
         .reverb (rRoom, 1.6f, 15, 20).ctls (ab, T (bFx1)));
    add (PB ("ACO/DRIVE MIX").amp (bAmp1, aCrystal, 20, 40, 45, 65, 60, 50).cab (bAmp1, cOff, mCond)
         .eq (bEq1, 90, -3, 220, -5, 5000, 3, 3, 16000).chB (a800, 62, 52, 62, 58, 55, 55)
         .delay (bDly1, dDigital, 380, sOff, 20, 18).off (bDly1).reverb (rHall, 2.0f, 20, 22).ctls (ab, T (bDly1)));
    add (PB ("LEAD DELAY").amp (bAmp1, a800, 68, 52, 62, 58, 55, 55).chB (aBlack, 35, 50, 52, 58, 52, 55).ns (-58)
         .delay (bDly1, dDigital, 430, s4d, 35, 28).delay (bDly2, dAnalog, 290, sOff, 25, 15)
         .reverb (rHall, 2.4f, 30, 20).ctls (ab, T (bDly2)));

    // ===== 27 ====================================================================================
    add (PB ("DELAYED CLEAN").amp (bAmp1, aCrystal, 38, 50, 50, 60, 55, 50).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .delay (bDly1, dDigital, 375, s8d, 30, 28).delay (bDly2, dAnalog, 500, s4, 25, 18).off (bDly2)
         .reverb (rHall, 2.2f, 20, 22).bpm (120).ctls (ab, T (bDly2), tap));
    add (PB ("DELAYED FLANGER").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .delay (bDly2, dAnalog, 420, sOff, 30, 24).flanger (bFx3, 0.15f, 65, 30, 60, 50).off (bFx3)
         .ctls (ab, T (bFx3)));
    add (PB ("HI-GAIN CRYSTAL").amp (bAmp1, aCrystal, 40, 50, 50, 60, 55, 50).chB (aUltra, 70, 55, 48, 60, 58, 50)
         .ns (-58).delay (bDly1, dDigital, 380, sOff, 25, 20).off (bDly1).delay (bDly2, dDigital, 520, sOff, 20, 15).off (bDly2)
         .ctls (ab, T (bDly1)));
    add (PB ("4-STEP CRUNCH").amp (bAmp1, aBrit, 45, 50, 58, 58, 52, 58).chB (aPlexi, 72, 50, 62, 60, 55, 60)
         .drive (bOd1, oBoost, 30, 5, 4).off (bOd1).eq (bEq2, 20, 0, 900, 4, 2500, 2, 0, 20000, 3).off (bEq2)
         .reverb (rRoom, 1.3f, 10, 16).ctls (ab, T (bOd1), T (bEq2)));
    add (PB ("FRETLESS BALLAD").amp (bAmp1, aBoutique, 60, 52, 60, 50, 48, 55).chB (aCrystal, 30, 52, 50, 55, 52, 50)
         .slowGear (bFx1, 55, 180).vibrato (bFx3, 4.0f, 22, 70).delay (bDly1, dAnalog, 450, sOff, 30, 24)
         .reverb (rHall, 2.8f, 30, 26).ctls (ab, T (bDly1)));

    // ===== 28 ====================================================================================
    add (PB ("FUZZY RING MOD").amp (bAmp1, aPlexi, 45, 50, 58, 58, 55, 60).chB (aBrit, 40, 50, 55, 58, 52, 58)
         .drive (bOd1, oMuff, 60, 5, -2).ring (bFx3, 440, 60, 40).off (bFx3).delay (bDly1, dAnalog, 400, sOff, 30, 22)
         .ctls (ab, T (bFx3)));
    add (PB ("SITAR FANTASY").amp (bAmp1, aCrystal, 32, 40, 55, 65, 60, 50).cab (bAmp1, cOff, mCond)
         .chB (aBrit, 55, 48, 58, 60, 55, 58).ring (bFx1, 1800, 22, 85).eq (bEq1, 150, -3, 1200, 5, 3500, 4, 2, 14000)
         .delay (bDly1, dDigital, 360, sOff, 25, 22).delay (bDly2, dDigital, 540, sOff, 20, 15).off (bDly2)
         .reverb (rHall, 2.4f, 25, 24).ctls (ab, T (bDly2)));
    add (PB ("BASS HOLD:CTL1").amp (bAmp1, aBrit, 55, 52, 58, 58, 52, 58).slowGear (bFx2, 60, 900).off (bFx2)
         .octave (bFx1, 60, 0, 0, 80).off (bFx1).chorus (bFx3, 0.6f, 35, 35).delay (bDly1, dDigital, 400, sOff, 25, 20).off (bDly1)
         .ctls (T (bFx2), T (bDly1)));
    add (PB ("PULSE WAVE").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).chB (aRecto, 66, 58, 48, 55, 55, 52)
         .slicer (bFx1, 5, 2, 95, 10).trem (bFx3, 6.0f, 60, 80, true).delay (bDly1, dDigital, 375, s8d, 25, 20)
         .bpm (124).ctls (ab, tap));
    add (PB ("STEP FUZZ").amp (bAmp1, aPlexi, 45, 50, 58, 58, 55, 60).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .drive (bOd1, oVFuzz, 70, 5, -2).slicer (bFx2, 1, 2, 90, 20).delay (bDly1, dAnalog, 375, s8d, 22, 18)
         .bpm (115).ctls (ab, tap));

    // ===== 29 ====================================================================================
    add (PB ("COMP DRIVE").amp (bAmp1, aBlack, 52, 50, 58, 58, 52, 62).chB (aPlexi, 66, 50, 62, 60, 55, 60)
         .comp (cpVca, 55, 2, 45).drive (bOd1, oGreen, 40, 5, 2).delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1)
         .ctls (ab, T (bDly1)));
    add (PB ("SLICE+EXP FILTER").amp (bAmp1, aBrit, 58, 50, 58, 58, 52, 58).drive (bOd2, oClassic, 50, 5, 0).off (bOd2)
         .drive (bOd1, oBoost, 30, 5, 3).off (bOd1).slicer (bFx2, 6, 2, 95, 15).wah (3, 45, 70)
         .delay (bDly1, dDigital, 375, s8d, 25, 20).bpm (120).ctls (T (bOd2), T (bOd1), tap));
    add (PB ("CLEAN<>LEAD VARI").amp (bAmp1, aCrystal, 38, 50, 50, 60, 55, 50).chB (a800, 68, 52, 62, 58, 55, 55)
         .drive (bOd2, oGreen, 20, 10, 5).off (bOd2).drive (bOd1, oBoost, 35, 5, 4).off (bOd1).fv()
         .delay (bDly1, dDigital, 400, sOff, 25, 20).reverb (rRoom, 1.4f, 12, 16).ctls (ab, T (bOd2), T (bOd1)));
    add (PB ("EXP OUTER SPACE").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).drive (bOd1, oMuff, 55, 5, -2).off (bOd1)
         .drive (bOd2, oOcta, 60, 10, -2).off (bOd2).ring (bFx1, 300, 45, 60).ring (bFx3, 1200, 25, 80).off (bFx3)
         .delay (bDly1, dMod, 480, s4d, 50, 32).reverb (rMod, 7.0f, 40, 40).bpm (100).ctls (T (bOd1), T (bOd2), tap));
    add (PB ("WANTED: ALIVE").amp (bAmp1, aPlexi, 66, 50, 62, 60, 55, 62).cab (bAmp1, c4x12Green, mDyn, 25)
         .chB (aBlack, 40, 50, 52, 60, 55, 55).drive (bOd1, oTreble, 45, 5, 2)
         .delay (bDly1, dAnalog, 400, sOff, 25, 20).off (bDly1).reverb (rRoom, 1.3f, 10, 16).ctls (ab, T (bDly1)));

    // ===== 30 ====================================================================================
    add (PB ("JAZZ FUNK CHORUS").amp (bAmp1, aBlack, 30, 55, 55, 52, 48, 55).chB (aCrystal, 32, 52, 52, 58, 55, 50)
         .comp (cpOptical, 40, 1).chorus (bFx1, 0.7f, 40, 40).reverb (rRoom, 1.2f, 10, 16).ctls (ab, T (bFx1)));
    add (PB ("NEW CHAPTER JAZZ").amp (bAmp1, aBoutique, 40, 58, 55, 45, 42, 55).cab (bAmp1, c1x12Open, mRibbon, 40)
         .chB (aCrystal, 25, 58, 50, 42, 40, 50).comp (cpOptical, 30, 1)
         .delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1).reverb (rHall, 2.0f, 20, 22).ctls (ab, T (bDly1)));
    add (PB ("VELVET LEAD").amp (bAmp1, aBoutique, 68, 52, 62, 50, 45, 55).cab (bAmp1, c2x12Open, mRibbon, 35)
         .drive (bOd2, oTransparent, 30, -5, 4).off (bOd2).delay (bDly1, dAnalog, 440, sOff, 30, 24).off (bDly1)
         .reverb (rHall, 2.6f, 30, 22).ctls (T (bOd2), T (bDly1)));
    add (PB ("PEDAL SEARING LD").amp (bAmp1, aMark, 74, 48, 62, 60, 55, 52).ns (-58).drive (bOd1, oGreen, 10, 15, 5).off (bOd1)
         .wah (1, 50, 60).ring (bFx1, 600, 35, 80).off (bFx1).delay (bDly1, dDigital, 400, sOff, 28, 22).off (bDly1)
         .ctls (T (bDly1), T (bOd1)));
    add (PB ("BITING STACK LD").amp (bAmp1, a800, 72, 50, 65, 60, 58, 55).chB (aPlexi, 55, 50, 60, 58, 55, 60)
         .drive (bOd1, oGreen, 10, 15, 6).ns (-58).delay (bDly1, dDigital, 400, sOff, 25, 20).off (bDly1)
         .reverb (rHall, 2.0f, 25, 18).ctls (ab, T (bDly1)));

    // ===== 31 ====================================================================================
    add (PB ("DUAL TONALITY").amp (bAmp1, aBrit, 50, 50, 58, 58, 52, 58).amp (bAmp2, aBlack, 40, 52, 52, 58, 52, 55).dualPan (60)
         .vibrato (bFx1, 5.0f, 30).off (bFx1).reverb (rRoom, 1.4f, 12, 18).off (bRev).ctls (T (bFx1), T (bRev)));
    add (PB ("OVERTONAL DRIVE").amp (bAmp1, aPlexi, 60, 50, 60, 58, 55, 60).drive (bOd1, oBlues, 45, 5, 0).off (bOd1)
         .octave (bFx1, 30, 0, 30, 85).off (bFx1).reverb (rRoom, 1.3f, 10, 16).ctls (T (bOd1), T (bFx1)));
    add (PB ("WEST COAST OD").amp (bAmp1, aBoutique, 62, 50, 62, 55, 50, 55).cab (bAmp1, c2x12Open, mDyn, 25)
         .phaser (bFx1, 0, 0.5f, 55, 30).off (bFx1).delay (bDly1, dAnalog, 420, sOff, 28, 22).off (bDly1)
         .reverb (rHall, 2.2f, 25, 20).ctls (T (bFx1), T (bDly1)));
    add (PB ("ST CORE METAL").amp (bAmp1, aRecto, 72, 60, 45, 58, 55, 52).drive (bOd1, oGreen, 0, 15, 6).ns (-52)
         .univ (bFx1, 2.0f, 60).off (bFx1).delay (bDly1, dDigital, 400, sOff, 22, 16).off (bDly1).ctls (T (bFx1), T (bDly1)));
    add (PB ("CLN+DIST+DLY=YEAH").amp (bAmp1, aCrystal, 40, 50, 50, 60, 55, 50).drive (bOd1, oClassic, 60, 5, -2).off (bOd1)
         .delay (bDly1, dDigital, 420, sOff, 35, 30).off (bDly1).reverb (rHall, 2.0f, 20, 20).ctls (T (bOd1), T (bDly1)));

    // ===== 32 ====================================================================================
    add (PB ("MIXTURE ROCK MOD").amp (bAmp1, aPlexi, 62, 50, 60, 58, 55, 60).drive (bOd2, oClassic, 45, 5, 0).off (bOd2)
         .touchWah (bFx1, false, 60, 35, 60, 35).off (bFx1).chorus (bFx2, 0.8f, 30, 30).ctls (T (bOd2), T (bFx1)));
    add (PB ("STEREO MAX").amp (bAmp1, a51, 68, 55, 52, 58, 55, 52).amp (bAmp2, aRecto, 64, 58, 48, 56, 55, 52).dualPan (80)
         .comp (cpVca, 35, 1).off (bComp).ns (-56).delay (bDly1, dPingPong, 400, sOff, 22, 18).off (bDly1)
         .ctls (T (bComp), T (bDly1)));
    add (PB ("INFINITE THING").amp (bAmp1, aBlack, 42, 50, 52, 55, 50, 52).delay (bDly1, dTape, 520, sOff, 70, 34)
         .delay (bDly2, dMod, 780, sOff, 75, 26).dlyMod (bDly2, 0.3f, 40).off (bDly2).reverb (rMod, 9.0f, 40, 40)
         .ctls (T (bDly2), T (bDly1)));
    add (PB ("BRITIFIER").amp (bAmp1, aBrit, 60, 50, 60, 60, 55, 60).amp (bAmp2, a800, 62, 52, 62, 58, 55, 55).dualPan (50)
         .soloBoost (bEq2, 4, 3).reverb (rRoom, 1.3f, 10, 16).ctls (T (bAmp2), T (bEq2)));
    add (PB ("CRESCENT DELAY").amp (bAmp1, aBlack, 48, 50, 55, 58, 52, 58).drive (bOd2, oBlues, 45, 5, 0).off (bOd2)
         .comp (cpVca, 45, 1).off (bComp).delay (bDly1, dMod, 460, s4d, 40, 32).dlyMod (bDly1, 0.6f, 30)
         .reverb (rHall, 2.6f, 25, 22).ctls (T (bOd2), T (bComp)));

    // ===== 33 ====================================================================================
    add (PB ("FLEXIBLE RIG").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).drive (bOd1, oGreen, 40, 5, 2).off (bOd1)
         .chorus (bFx1, 0.7f, 40, 40).off (bFx1).delay (bDly1, dDigital, 400, sOff, 28, 22).off (bDly1)
         .reverb (rRoom, 1.4f, 12, 18).ctls (T (bDly1), T (bFx1)));
    add (PB ("DJENTY CORE").amp (bAmp1, aUltra, 70, 50, 52, 62, 60, 50).cab (bAmp1, c4x12Modern, mDynBright, 35, 5)
         .drive (bOd1, oGreen, 0, 20, 6).ns (-48, 40).comp (cpLimiter, 40, 0).off (bComp)
         .eq (bEq1, 100, 0, 400, -3, 3000, 1.5f, 0, 10000).delay (bDly1, dDigital, 380, sOff, 18, 14).off (bDly1)
         .ctls (T (bComp), T (bDly1)));
    add (PB ("CLASSIC METAL").amp (bAmp1, a800, 74, 55, 58, 60, 58, 55).drive (bOd1, oGreen, 5, 10, 6).ns (-56)
         .soloBoost (bEq2, 4, 3).delay (bDly1, dDigital, 420, sOff, 25, 20).off (bDly1).reverb (rHall, 1.8f, 20, 16)
         .ctls (T (bEq2), T (bDly1)));
    add (PB ("TWIN CRIMSON LD").amp (bAmp1, aMark, 70, 48, 62, 58, 55, 52).ns (-58).pitch (bFx1, 4, 45, 100).off (bFx1)
         .delay (bDly1, dDigital, 400, sOff, 25, 20).off (bDly1).reverb (rHall, 2.2f, 25, 18).ctls (T (bFx1), T (bDly1)));
    add (PB ("PLEXI CRUNCH SOLO").amp (bAmp1, aPlexi, 64, 50, 62, 60, 55, 62).cab (bAmp1, c4x12Green, mDyn, 25)
         .soloBoost (bEq2, 4, 3).delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1).reverb (rRoom, 1.3f, 10, 16)
         .ctls (T (bEq2), T (bDly1)));

    // ===== 34 ====================================================================================
    add (PB ("PLEXI SOLO").amp (bAmp1, aPlexi, 72, 50, 64, 58, 55, 62).drive (bOd1, oTreble, 50, 0, 3).off (bOd1)
         .delay (bDly1, dAnalog, 420, sOff, 28, 22).off (bDly1).reverb (rHall, 2.0f, 20, 18).ctls (T (bOd1), T (bDly1)));
    add (PB ("ROTARY PHAZE").amp (bAmp1, aBrit, 55, 52, 58, 56, 52, 58).rotary (bFx3, false, 40).off (bFx3)
         .phaser (bFx1, 1, 0.4f, 60, 35).off (bFx1).reverb (rRoom, 1.3f, 10, 16).ctls (T (bFx3), T (bFx1)));
    add (PB ("SUPER SLICER").amp (bAmp1, aBrit, 58, 50, 58, 58, 52, 58).slicer (bFx1, 7, 2, 95, 15)
         .octave (bFx3, 0, 0, 45, 90).off (bFx3).delay (bDly1, dDigital, 375, s8d, 25, 20).off (bDly1).bpm (120)
         .ctls (T (bFx3), T (bDly1)));
    add (PB ("FAT FLANGER").amp (bAmp1, aPlexi, 58, 55, 58, 55, 52, 60).flanger (bFx1, 0.18f, 75, 35, 70, 55)
         .delay (bDly1, dAnalog, 400, sOff, 25, 20).off (bDly1).ctls (T (bFx1), T (bDly1)));
    add (PB ("AC RESO STANDARD").amp (bAmp1, aCrystal, 20, 42, 52, 62, 60, 50).cab (bAmp1, cOff, mCond)
         .comp (cpOptical, 45, 2).eq (bEq1, 80, -2, 500, 4, 2500, 3, 2.5f, 13000).soloBoost (bEq2, 3, 2.5f)
         .chorus (bFx1, 0.5f, 30, 30).off (bFx1).delay (bDly1, dDigital, 360, sOff, 18, 16).off (bDly1)
         .reverb (rHall, 2.2f, 20, 24).ctls (T (bDly1), T (bEq2)));

    // ===== 35 ====================================================================================
    add (PB ("RETRO RING SEQ").amp (bAmp1, aBrit, 52, 50, 58, 58, 52, 58).ring (bFx1, 500, 50, 50)
         .slicer (bFx3, 4, 2, 90, 10).off (bFx3).delay (bDly1, dDigital, 375, s8d, 30, 24).off (bDly1).bpm (120)
         .ctls (T (bFx3), T (bDly1)));
    add (PB ("7TH WONDER").amp (bAmp1, a800, 66, 52, 62, 58, 55, 55).ns (-58).pitch (bFx2, 7, 45, 100).off (bFx2)
         .pitch (bFx3, 4, 40, 100).off (bFx3).delay (bDly1, dDigital, 420, sOff, 25, 20).ctls (T (bFx2), T (bFx3)));
    add (PB ("MOVING CHORDS").amp (bAmp1, aBlack, 40, 52, 52, 58, 52, 55).univ (bFx1, 1.5f, 55, false, 50)
         .chorus (bFx2, 0.4f, 40, 40).delay (bDly1, dDigital, 400, sOff, 28, 22).off (bDly1)
         .reverb (rHall, 2.8f, 30, 30).off (bRev).ctls (T (bRev), T (bDly1)));
    add (PB ("CRYSTAL FLAT").amp (bAmp1, aCrystal, 38, 50, 50, 55, 50, 50).chB (aCrystal, 50, 52, 55, 55, 50, 50)
         .drive (bOd1, oBlues, 40, 0, 0).off (bOd1).eq (bEq1, 20, 0, 400, 0, 2000, 0, 0, 7000).off (bEq1)
         .reverb (rRoom, 1.2f, 10, 16).ctls (ab, T (bOd1), T (bEq1)));
    add (PB ("BOUTIQUE 87 PH").amp (bAmp1, aBoutique, 58, 52, 60, 55, 50, 55).cab (bAmp1, c2x12Open, mDyn, 30)
         .chB (aBlack, 35, 50, 52, 58, 52, 55).phaser (bFx1, 0, 0.5f, 55, 30).off (bFx1)
         .delay (bDly1, dAnalog, 400, sOff, 25, 20).off (bDly1).ctls (ab, T (bFx1), T (bDly1)));

    // ===== 36 ====================================================================================
    add (PB ("MAX-MOD 451 OT").amp (bAmp1, a51, 70, 52, 55, 58, 55, 52).cab (bAmp1, c4x12V30, mCond, 35).ns (-56)
         .octave (bFx2, 30, 0, 30, 85).off (bFx2).pitch (bFx1, 12, 70, 40).off (bFx1).delay (bDly1, dDigital, 400, sOff, 25, 18).off (bDly1)
         .ctls (T (bFx2), T (bDly1)));
    add (PB ("TWIN ST FLAT PH").amp (bAmp1, aBlack, 42, 52, 50, 58, 52, 55).amp (bAmp2, aBlack, 42, 52, 50, 58, 52, 55).dualPan (90)
         .drive (bOd1, oBlues, 45, 0, 0).off (bOd1).eq (bEq2, 20, 0, 400, 0, 2000, 0, 0, 20000, 2).off (bEq2)
         .phaser (bFx2, 0, 0.5f, 55, 30).off (bFx2).chorus (bFx3, 0.6f, 35, 35).off (bFx3)
         .delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1).ctls (T (bOd1), T (bFx2)));
    add (PB ("DIAMOND 421 DLY").amp (bAmp1, aBoutique, 60, 52, 60, 58, 52, 55).cab (bAmp1, c2x12Open, mDynBright, 30)
         .chB (aBlack, 35, 50, 52, 58, 52, 55).univ (bFx1, 2.0f, 60).off (bFx1)
         .delay (bDly1, dTape, 440, sOff, 30, 26).delay (bDly2, dAnalog, 300, sOff, 20, 15).off (bDly2).ctls (ab, T (bFx1)));
    add (PB ("SYNTH S-BEND RES").amp (bAmp1, aBrit, 55, 50, 58, 58, 52, 58).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .drive (bOd1, oOcta, 70, 15, -4).touchWah (bFx1, false, 75, 25, 80, 25).pitch (bFx2, 12, 80, 0).off (bFx2)
         .delay (bDly1, dDigital, 350, sOff, 25, 18).ctls (ab, T (bFx2)));
    add (PB ("JUGGERNAUT FLAT").amp (bAmp1, aUltra, 72, 55, 50, 58, 55, 52).cab (bAmp1, c4x12Modern, mDyn, 30)
         .chB (aCrystal, 35, 50, 50, 58, 55, 50).ns (-54).delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1)
         .ctls (ab, T (bDly1)));

    // ===== 37 ====================================================================================
    add (PB ("NATURAL 451 AETHER").amp (bAmp1, aBlack, 42, 52, 52, 58, 52, 55).cab (bAmp1, c2x12Open, mCond, 35)
         .chB (aBrit, 58, 50, 58, 58, 52, 58).delay (bDly1, dMod, 560, sOff, 45, 26).dlyMod (bDly1, 0.3f, 40)
         .reverb (rMod, 6.0f, 35, 36).off (bRev).ctls (ab, T (bRev)));
    add (PB ("MAX-CRUNCH 57 TR").amp (bAmp1, aPlexi, 64, 50, 62, 60, 55, 62).cab (bAmp1, c4x12Green, mDyn, 25)
         .chB (aBlack, 35, 50, 52, 58, 52, 55).trem (bFx1, 5.0f, 55, 35).off (bFx1).reverb (rRoom, 1.3f, 10, 16)
         .ctls (ab, T (bFx1)));
    add (PB ("SUPREME 421 OVER").amp (bAmp1, aBoutique, 66, 50, 62, 56, 52, 55).cab (bAmp1, c2x12Open, mDynBright, 30)
         .chB (aCrystal, 32, 50, 50, 58, 55, 50).octave (bFx1, 25, 0, 30, 90).off (bFx1)
         .delay (bDly1, dAnalog, 400, sOff, 25, 20).reverb (rHall, 2.0f, 20, 18).ctls (ab, T (bFx1)));
    add (PB ("S-BEND DRIVE LD").amp (bAmp1, a800, 70, 52, 62, 58, 55, 55).ns (-58).pitch (bFx2, 12, 50, 100).off (bFx2)
         .pitch (bFx3, -12, 80, 30).off (bFx3).delay (bDly1, dDigital, 400, sOff, 25, 20).ctls (T (bFx2), T (bFx3)));
    add (PB ("DELUXE 57 FZ").amp (bAmp1, aBlack, 52, 50, 55, 58, 52, 68).sag (bAmp1, 55).cab (bAmp1, c1x12Open, mDyn, 25)
         .chB (aBlack, 32, 50, 52, 60, 52, 55).drive (bOd1, oVFuzz, 60, 5, -2)
         .delay (bDly1, dAnalog, 360, sOff, 22, 18).off (bDly1).ctls (ab, T (bDly1)));

    // ===== 38 ====================================================================================
    add (PB ("SOULFUL CLEAN").amp (bAmp1, aBlack, 35, 52, 52, 58, 52, 55).comp (cpOptical, 35, 1)
         .drive (bOd1, oBlues, 35, 5, 0).off (bOd1).chorus (bFx1, 0.5f, 25, 25)
         .delay (bDly1, dAnalog, 380, sOff, 20, 18).off (bDly1).reverb (rRoom, 1.6f, 15, 22).ctls (T (bOd1), T (bDly1)));
    add (PB ("AUSSIE ROCK").amp (bAmp1, aPlexi, 62, 50, 60, 62, 58, 62).cab (bAmp1, c4x12Green, mDyn, 25, 8)
         .soloBoost (bEq2, 4, 3).delay (bDly1, dAnalog, 380, sOff, 15, 14).off (bDly1).off (bRev).ctls (T (bEq2), T (bDly1)));
    add (PB ("SWAMPY BAYOU").amp (bAmp1, aTweed, 50, 55, 58, 55, 50, 62).drive (bOd1, oBlues, 35, 0, 0)
         .trem (bFx1, 4.5f, 60, 40).off (bFx1).trem (bFx3, 6.5f, 70, 60, true).off (bFx3).reverb (rSpring, 2.4f, 0, 30)
         .ctls (T (bFx1), T (bFx3)));
    add (PB ("STARRY ANTHEM").amp (bAmp1, aPlexi, 66, 50, 62, 60, 55, 66).drive (bOd1, oVFuzz, 65, 5, -2)
         .univ (bFx1, 2.6f, 70).off (bFx1).chain (kChainPreFx1).reverb (rRoom, 1.5f, 12, 18).off (bRev).ctls (T (bOd1), T (bRev)));
    add (PB ("ARLINGTON COWBOY").amp (bAmp1, aBlack, 30, 45, 45, 66, 60, 55).bright (bAmp1).comp (cpOptical, 55, 3, 25)
         .chorus (bFx1, 0.6f, 30, 30).off (bFx1).delay (bDly1, dAnalog, 160, sOff, 12, 24).off (bDly1)
         .reverb (rSpring, 1.8f, 0, 22).ctls (T (bFx1), T (bDly1)));

    // ===== 39 ====================================================================================
    add (PB ("DJENTLEMAN").amp (bAmp1, aUltra, 68, 52, 52, 62, 60, 50).cab (bAmp1, c4x12Modern, mDynBright, 35, 5)
         .drive (bOd1, oGreen, 0, 20, 6).ns (-48, 40).chB (aCrystal, 35, 50, 50, 60, 55, 50)
         .eq (bEq1, 100, 0, 400, -3, 3000, 1.5f, 0, 10000).delay (bDly1, dDigital, 380, sOff, 18, 14).off (bDly1)
         .ctls (ab, T (bDly1)));
    add (PB ("LOFI BLUES").amp (bAmp1, aTweed, 58, 50, 62, 50, 45, 62).cab (bAmp1, c1x12Closed, mDyn, 20)
         .drive (bOd1, oCrunch, 45, -10, 0).off (bOd1).eq (bEq2, 300, 0, 1000, 4, 3000, 0, -6, 4000)
         .delay (bDly1, dTape, 320, sOff, 25, 22).off (bDly1).ctls (T (bOd1), T (bDly1)));
    add (PB ("CREAMY").amp (bAmp1, aBoutique, 66, 52, 62, 50, 45, 55).cab (bAmp1, c2x12Open, mRibbon, 35)
         .rotary (bFx2, false, 25).off (bFx2).delay (bDly1, dAnalog, 420, sOff, 28, 22).reverb (rHall, 2.2f, 25, 20)
         .ctls (T (bFx2), T (bDly1)));
    add (PB ("SE MIX").amp (bAmp1, aBrit, 55, 50, 58, 60, 55, 58).amp (bAmp2, aBlack, 42, 52, 52, 58, 52, 55).dualPan (70)
         .chorus (bFx1, 0.6f, 35, 35).off (bFx1).reverb (rRoom, 1.4f, 12, 18).ctls (T (bAmp2), T (bFx1)));
    add (PB ("FAT COMP LEAD").amp (bAmp1, aMark, 68, 52, 62, 58, 55, 52).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .comp (cpSustainer, 60, 2, 40).delay (bDly1, dDigital, 420, sOff, 28, 22).reverb (rHall, 2.2f, 25, 18)
         .ctls (ab, T (bDly1)));

    // ===== 40 ====================================================================================
    add (PB ("SPACED OUT").amp (bAmp1, aBlack, 45, 50, 52, 55, 50, 52).drive (bOd1, oMuff, 50, 5, -2).off (bOd1)
         .flanger (bFx1, 0.08f, 70, 30, 60, 45).pitch (bFx3, 12, 25, 100, 0, 100)
         .delay (bDly1, dMod, 600, sOff, 55, 34).delay (bDly2, dReverse, 800, sOff, 35, 20)
         .reverb (rMod, 12.0f, 50, 48).ctls (T (bOd1), T (bDly2)));
    add (PB ("ELECTRIC SPANISH").amp (bAmp1, aCrystal, 28, 48, 52, 60, 55, 50).comp (cpOptical, 40, 1).soloBoost (bEq2, 3, 2.5f)
         .reverb (rHall, 2.2f, 20, 24).ctls (T (bEq2), T (bRev)));
    add (PB ("FLYING CARPET").amp (bAmp1, aPlexi, 58, 50, 60, 58, 55, 62).drive (bOd1, oVFuzz, 50, 0, -2).off (bOd1)
         .univ (bFx1, 1.8f, 70).chain (kChainPreFx1).delay (bDly1, dTape, 420, sOff, 30, 24).off (bDly1)
         .reverb (rHall, 2.4f, 25, 22).ctls (T (bOd1), T (bDly1)));
    add (PB ("TALK 4 NOTHING").amp (bAmp1, aPlexi, 62, 52, 62, 55, 52, 62).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .wah (2, 40, 75).touchWah (bFx2, false, 65, 30, 75, 50).off (bFx2).reverb (rRoom, 1.3f, 10, 16).ctls (ab, T (bFx2)));
    add (PB ("ORGANIC FOOD").amp (bAmp1, aBrit, 50, 52, 58, 56, 52, 58).octave (bFx1, 35, 15, 30, 70, -10)
         .rotary (bFx2, false, 45).off (bFx2).delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1)
         .reverb (rRoom, 1.4f, 12, 18).ctls (T (bFx2), T (bDly1)));

    // ===== 41 ====================================================================================
    add (PB ("ULTRA STRAIGHT").amp (bAmp1, aUltra, 70, 55, 50, 58, 55, 52).cab (bAmp1, c4x12Modern, mDyn, 30)
         .drive (bOd1, oGreen, 0, 15, 6).off (bOd1).ns (-54).delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1)
         .ctls (T (bOd1), T (bDly1)));
    add (PB ("ULTRA CLEAR").amp (bAmp1, aUltra, 64, 52, 55, 60, 58, 52).cab (bAmp1, c4x12Modern, mDynBright, 35)
         .drive (bOd1, oGreen, 0, 15, 6).off (bOd1).ns (-55).comp (cpLimiter, 35, 1).eq (bEq2, 80, 1, 500, -2, 3500, 2, 1.5f, 12000)
         .ctls (T (bOd1), T (bComp)));
    add (PB ("ULTRA RHYTHM").amp (bAmp1, aUltra, 68, 56, 48, 58, 56, 52).cab (bAmp1, c4x12Modern, mDyn, 30, 8)
         .drive (bOd1, oGreen, 0, 15, 6).ns (-52, 50).comp (cpVca, 30, 1).off (bComp)
         .reverb (rRoom, 0.8f, 5, 10).off (bRev).ctls (T (bComp), T (bRev)));
    add (PB ("ULTRA LEAD").amp (bAmp1, aUltra, 76, 52, 58, 58, 55, 52).cab (bAmp1, c4x12Modern, mDyn, 30)
         .drive (bOd1, oGreen, 5, 15, 6).ns (-55).chorus (bFx1, 0.6f, 30, 30).off (bFx1)
         .delay (bDly1, dDigital, 375, s8d, 30, 24).reverb (rHall, 2.4f, 30, 20).bpm (120).ctls (tap, T (bFx1)));
    add (PB ("ULTRA FULL RIG").amp (bAmp1, aUltra, 72, 55, 52, 58, 56, 52).cab (bAmp1, c4x12Modern, mDyn, 30)
         .drive (bOd1, oGreen, 0, 15, 6).ns (-54).comp (cpLimiter, 30, 0).chorus (bFx1, 0.6f, 30, 30).off (bFx1)
         .eq (bEq2, 80, 1, 500, -2, 3000, 1.5f, 1, 11000).delay (bDly1, dDigital, 400, sOff, 25, 20)
         .reverb (rHall, 2.0f, 25, 16).ctls (T (bFx1), T (bDly1)));

    // ===== 42 ====================================================================================
    add (PB ("OPTIMAL BLENDED").amp (bAmp1, aRecto, 64, 58, 50, 56, 55, 52).amp (bAmp2, aPlexi, 60, 50, 62, 60, 55, 60)
         .dualPan (40).ns (-56).eq (bEq2, 20, 0, 900, 3, 2500, 2, 0, 20000, 2).off (bEq2).comp (cpLimiter, 30, 0)
         .ctls (T (bEq2), T (bComp)));
    add (PB ("OPTIMAL EPIC").amp (bAmp1, aRecto, 70, 60, 48, 56, 55, 52).ns (-55).comp (cpVca, 30, 1).off (bComp)
         .delay (bDly1, dDigital, 500, s4, 30, 24).off (bDly1).reverb (rHall, 3.5f, 35, 24).ctls (T (bComp), T (bDly1)));
    add (PB ("OPTIMAL FEED").amp (bAmp1, aRecto, 72, 58, 52, 58, 56, 60).ns (-58).pitch (bFx1, 12, 60, 70).off (bFx1)
         .octave (bFx2, 0, 0, 40, 90).off (bFx2).delay (bDly1, dDigital, 400, sOff, 22, 18).ctls (T (bFx1), T (bFx2)));
    add (PB ("OPTIMAL DUAL OC").amp (bAmp1, aRecto, 66, 60, 48, 56, 55, 52).ns (-55).octave (bFx1, 60, 0, 0, 85).off (bFx1)
         .eq (bEq2, 20, 0, 900, 3, 2500, 2, 0, 20000, 2).off (bEq2).ctls (T (bEq2), T (bFx1)));
    add (PB ("OPTIMAL AMBIENT").amp (bAmp1, aRecto, 58, 55, 52, 56, 55, 52).ns (-58).chorus (bFx1, 0.4f, 50, 45).off (bFx1)
         .delay (bDly1, dMod, 520, s4d, 45, 30).off (bDly1).reverb (rMod, 7.0f, 40, 38).ctls (T (bFx1), T (bDly1)));

    // ===== 43 ====================================================================================
    add (PB ("TITANIUM BROWN").amp (bAmp1, a51, 68, 52, 60, 56, 55, 58).cab (bAmp1, c4x12Green, mDyn, 25)
         .ns (-56).eq (bEq2, 20, 0, 900, 3, 2500, 2, 0, 20000, 2).off (bEq2).comp (cpLimiter, 30, 0).ctls (T (bEq2), T (bComp)));
    add (PB ("TITANIUM GRITTY").amp (bAmp1, a51, 64, 55, 55, 58, 55, 55).drive (bOd1, oOpAmp, 30, 5, 3).ns (-56)
         .delay (bDly1, dDigital, 375, s8d, 25, 20).bpm (130).ctls (tap, T (bDly1)));
    add (PB ("TITANIUM THRASH").amp (bAmp1, a51, 72, 58, 42, 60, 58, 52).drive (bOd1, oGreen, 0, 15, 6).off (bOd1)
         .drive (bOd2, oMetal, 30, 5, 0).off (bOd2).ns (-50, 50).ctls (T (bOd1), T (bOd2)));
    add (PB ("TITANIUM LEAD").amp (bAmp1, a51, 76, 52, 60, 58, 55, 52).drive (bOd1, oGreen, 5, 15, 6).ns (-55)
         .comp (cpVca, 30, 1).off (bComp).delay (bDly1, dDigital, 400, s8d, 30, 24).off (bDly1).reverb (rHall, 2.4f, 30, 18)
         .ctls (T (bComp), T (bDly1)));
    add (PB ("TITANIUM PRIME").amp (bAmp1, a51, 70, 55, 55, 58, 55, 52).ns (-55).comp (cpLimiter, 30, 0)
         .eq (bEq2, 20, 0, 900, 3, 2500, 2, 0, 20000, 2).off (bEq2).ctls (T (bEq2), T (bComp)));

    // ===== 44 ====================================================================================
    add (PB ("THIRTY ROCKS").amp (bAmp1, aBrit, 66, 50, 58, 62, 55, 62).cab (bAmp1, c2x12Blue, mDyn, 25)
         .drive (bOd1, oTreble, 45, 0, 2).off (bOd1).delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1)
         .reverb (rRoom, 1.3f, 10, 16).ctls (T (bOd1), T (bDly1)));
    add (PB ("CITRUS JUICE").amp (bAmp1, aPlexi, 66, 55, 62, 56, 55, 62).cab (bAmp1, c4x12V30, mDyn, 25)
         .drive (bOd1, oGreen, 25, 5, 4).off (bOd1).delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1)
         .reverb (rRoom, 1.3f, 10, 16).ctls (T (bOd1), T (bDly1)));
    add (PB ("BEEN HERE BEFORE?").amp (bAmp1, aBlack, 48, 50, 55, 58, 52, 60).drive (bOd1, oMuff, 40, 0, -2).off (bOd1)
         .delay (bDly1, dTape, 460, sOff, 45, 32).dlyTone (bDly1, 3500, 120).delay (bDly2, dTape, 690, sOff, 30, 18)
         .reverb (rHall, 2.6f, 25, 22).ctls (T (bDly1), tap));
    add (PB ("DEATH BY SWEDEN").amp (bAmp1, aRecto, 50, 60, 55, 60, 55, 52).drive (bOd1, oMetal, 90, 30, -2)
         .eq (bEq1, 60, 4, 900, 0, 2500, 0, 6, 10000).ns (-50, 50).delay (bDly1, dDigital, 400, sOff, 18, 14).off (bDly1)
         .ctls (T (bOd1), T (bDly1)));
    add (PB ("PLEX PICKIN'").amp (bAmp1, aPlexi, 58, 48, 60, 62, 58, 62).bright (bAmp1).cab (bAmp1, c4x12Green, mDyn, 25)
         .soloBoost (bEq2, 4, 3).delay (bDly1, dAnalog, 360, sOff, 20, 16).off (bDly1).reverb (rRoom, 1.3f, 10, 16)
         .ctls (T (bEq2), T (bDly1)));

    // ===== 45 ====================================================================================
    add (PB ("QUAD RIDER").amp (bAmp1, aPlexi, 62, 50, 60, 58, 55, 60).p (bAmp1, 14, -80)
         .amp (bAmp2, a800, 62, 52, 62, 58, 55, 55).p (bAmp2, 14, 80).ns (-58)
         .drive (bOd1, oGreen, 10, 10, 5).off (bOd1).delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1)
         .ctls (T (bOd1), T (bDly1)));
    add (PB ("ECHO CRUNCH").amp (bAmp1, aBrit, 60, 50, 58, 60, 55, 60).trem (bFx1, 5.0f, 50, 35).off (bFx1)
         .delay (bDly1, dTape, 360, sOff, 30, 28).reverb (rRoom, 1.3f, 10, 16).ctls (T (bFx1), T (bDly1)));
    add (PB ("100 PERCENTA").amp (bAmp1, a800, 70, 52, 64, 58, 55, 58).drive (bOd1, oGreen, 15, 10, 6).off (bOd1).ns (-58)
         .delay (bDly1, dDigital, 400, sOff, 25, 20).off (bDly1).reverb (rRoom, 1.2f, 10, 14).ctls (T (bOd1), T (bDly1)));
    add (PB ("AMBIENT TRIADS").amp (bAmp1, aBlack, 42, 50, 52, 58, 52, 55).pitch (bFx2, 4, 30, 100).pitch (bFx3, 7, 25, 100)
         .delay (bDly1, dMod, 540, sOff, 45, 30).off (bDly1).reverb (rMod, 8.0f, 45, 42).ctls (T (bFx2), T (bDly1)));
    add (PB ("UBER METAL").amp (bAmp1, aRecto, 74, 62, 45, 58, 56, 52).drive (bOd1, oGreen, 0, 15, 6).ns (-50, 50)
         .eq (bEq1, 80, 1.5f, 500, -4, 2500, 1, 0, 9500).delay (bDly1, dDigital, 400, sOff, 20, 16).off (bDly1)
         .ctls (T (bOd1), T (bDly1)));

    // ===== 46 ====================================================================================
    add (PB ("CLASSIC ROCKER").amp (bAmp1, a800, 64, 52, 62, 58, 55, 58).chB (aBlack, 35, 50, 52, 58, 52, 55)
         .phaser (bFx1, 0, 0.5f, 55, 30).off (bFx1).reverb (rRoom, 1.3f, 10, 16).ctls (ab, T (bFx1)));
    add (PB ("POP ROCK RHYTHM").amp (bAmp1, aBrit, 56, 50, 58, 60, 55, 58).comp (cpVca, 30, 1).drive (bOd1, oTransparent, 30, 5, 2)
         .chorus (bFx1, 0.7f, 30, 30).off (bFx1).delay (bDly1, dDigital, 380, sOff, 18, 15).off (bDly1)
         .reverb (rRoom, 1.2f, 10, 16).ctls (T (bOd1), T (bFx1)));
    add (PB ("BRUTAL UBERCORE").amp (bAmp1, aUltra, 76, 60, 45, 60, 58, 50).drive (bOd1, oGreen, 0, 15, 6).ns (-48, 40)
         .octave (bFx1, 55, 0, 0, 85).off (bFx1).delay (bDly1, dDigital, 400, sOff, 18, 14).off (bDly1).ctls (T (bFx1), T (bDly1)));
    add (PB ("BIG BOTTOM").amp (bAmp1, aRecto, 62, 68, 48, 52, 48, 55).cab (bAmp1, c4x12V30, mRibbon, 35)
         .octave (bFx1, 40, 0, 0, 90).flanger (bFx2, 0.15f, 55, 35, 50, 40).off (bFx2).ns (-56).ctls (T (bFx2), T (bFx1)));
    add (PB ("MOLTEN CORE").amp (bAmp1, aMark, 74, 52, 58, 60, 55, 52).drive (bOd1, oGreen, 5, 15, 6).ns (-55)
         .soloBoost (bEq2, 4, 3).delay (bDly1, dDigital, 420, sOff, 25, 20).off (bDly1).reverb (rHall, 2.0f, 25, 16)
         .ctls (T (bEq2), T (bDly1)));

    // ===== 47: bass guitar ======================================================================
    add (PB ("STUDIO BASS").amp (bAmp1, aTweed, 30, 62, 52, 45, 42, 55).cab (bAmp1, c4x10Tweed, mDyn, 35, 8)
         .comp (cpOptical, 50, 2).reverb (rRoom, 0.8f, 5, 10).off (bRev).ns (-65).ctls (T (bComp), T (bRev)));
    add (PB ("ROCK BASS CRUNCH").amp (bAmp1, aTweed, 55, 62, 58, 48, 45, 58).cab (bAmp1, c4x10Tweed, mDyn, 30)
         .drive (bOd1, oCrunch, 45, 0, 0).p (bOd1, 4, 35).flanger (bFx1, 0.2f, 45, 40, 40, 40).off (bFx1).ns (-62)
         .ctls (T (bOd1), T (bFx1)));
    add (PB ("MAX-DRIVE BASS").amp (bAmp1, aTweed, 62, 62, 58, 50, 48, 58).cab (bAmp1, c4x10Tweed, mDyn, 30)
         .comp (cpVca, 45, 1).drive (bOd1, oOpAmp, 40, 0, 0).p (bOd1, 4, 40).octave (bFx1, 50, 0, 0, 90).off (bFx1).ns (-62)
         .ctls (T (bComp), T (bFx1)));
    add (PB ("CLEAN ROCK BASS").amp (bAmp1, aTweed, 38, 60, 55, 48, 45, 55).cab (bAmp1, c4x10Tweed, mDyn, 35)
         .comp (cpOptical, 45, 2).reverb (rRoom, 0.8f, 5, 10).off (bRev).ns (-65).ctls (T (bComp), T (bRev)));
    add (PB ("T WAH BASS").amp (bAmp1, aTweed, 32, 62, 52, 48, 45, 55).cab (bAmp1, c4x10Tweed, mDyn, 35)
         .comp (cpVca, 50, 2).touchWah (bFx1, false, 70, 20, 65, 35).ns (-65).ctls (T (bComp), T (bFx1)));

    // ===== 48: bass guitar ======================================================================
    add (PB ("SLAP BASS CHORUS").amp (bAmp1, aTweed, 28, 62, 42, 60, 58, 55).cab (bAmp1, c4x10Tweed, mDynBright, 35)
         .comp (cpVca, 55, 2, 25).chorus (bFx1, 0.6f, 35, 35).off (bFx1).ns (-65).ctls (T (bComp), T (bFx1)));
    add (PB ("KINGS BASS").amp (bAmp1, aTweed, 40, 65, 55, 45, 42, 58).cab (bAmp1, c4x10Tweed, mDyn, 30)
         .comp (cpOptical, 45, 2).octave (bFx2, 45, 0, 0, 90).off (bFx2).delay (bDly1, dAnalog, 300, sOff, 15, 12).off (bDly1)
         .ns (-65).ctls (T (bFx2), T (bDly1)));
    add (PB ("DEEP FUZZ BASS").amp (bAmp1, aTweed, 45, 65, 55, 45, 42, 58).cab (bAmp1, c4x10Tweed, mDyn, 30)
         .drive (bOd1, oMuff, 60, -5, -2).p (bOd1, 4, 40).octave (bFx1, 55, 0, 0, 85).off (bFx1).ns (-60)
         .ctls (T (bFx1), T (bOd1)));
    add (PB ("DIST ROCK BASS").amp (bAmp1, aTweed, 55, 62, 58, 50, 48, 58).cab (bAmp1, c4x10Tweed, mDyn, 30)
         .drive (bOd1, oClassic, 50, 0, -2).p (bOd1, 4, 40).phaser (bFx1, 0, 0.4f, 50, 30).off (bFx1).ns (-60)
         .delay (bDly1, dAnalog, 320, sOff, 15, 12).off (bDly1).ctls (T (bFx1), T (bDly1)));
    add (PB ("MONO BASS CLOUD").amp (bAmp1, aTweed, 35, 62, 52, 48, 45, 55).cab (bAmp1, c4x10Tweed, mDyn, 35)
         .comp (cpOptical, 45, 2).chorus (bFx1, 0.4f, 40, 35, 12, -15).off (bFx1).delay (bDly1, dMod, 450, sOff, 30, 20).off (bDly1)
         .ns (-65).ctls (T (bFx1), T (bDly1)));

    // ===== 49: bass guitar ======================================================================
    add (PB ("FLANGE BASS").amp (bAmp1, aTweed, 35, 62, 52, 48, 45, 55).cab (bAmp1, c4x10Tweed, mDyn, 35)
         .comp (cpOptical, 45, 2).flanger (bFx2, 0.2f, 50, 40, 45, 40).off (bFx2).reverb (rRoom, 0.8f, 5, 10).off (bRev)
         .ns (-65).ctls (T (bFx2), T (bRev)));
    add (PB ("RAGE BASS").amp (bAmp1, aTweed, 62, 65, 55, 52, 50, 58).cab (bAmp1, c4x10Tweed, mDyn, 30)
         .drive (bOd1, oMetal, 50, 0, -4).p (bOd1, 4, 45).reverb (rRoom, 0.8f, 5, 10).off (bRev).ns (-58)
         .ctls (T (bOd1), T (bRev)));
    add (PB ("SYNTHY OCT BASS").amp (bAmp1, aTweed, 40, 62, 52, 48, 45, 55).cab (bAmp1, c4x10Tweed, mDyn, 35)
         .drive (bOd1, oOcta, 60, 10, -4).p (bOd1, 4, 30).off (bOd1).touchWah (bFx1, false, 75, 15, 75, 30).octave (bFx2, 50, 0, 0, 70)
         .delay (bDly1, dDigital, 300, sOff, 15, 12).off (bDly1).ns (-62).ctls (T (bOd1), T (bDly1)));
    add (PB ("FUZZ BASS").amp (bAmp1, aTweed, 45, 65, 55, 48, 45, 58).cab (bAmp1, c4x10Tweed, mDyn, 30)
         .chB (aTweed, 35, 62, 52, 48, 45, 55).drive (bOd1, oVFuzz, 70, 0, -2).p (bOd1, 4, 40).ns (-60)
         .ctls (T (bOd1), ab));
    add (PB ("AETHER BASS").amp (bAmp1, aTweed, 35, 62, 52, 48, 45, 55).cab (bAmp1, c4x10Tweed, mDyn, 35)
         .octave (bFx1, 0, 0, 30, 90).off (bFx1).trem (bFx2, 4.0f, 50, 40).off (bFx2)
         .delay (bDly1, dMod, 480, sOff, 35, 20).dlyMod (bDly1, 0.3f, 35).ns (-65).ctls (T (bFx1), T (bFx2)));

    // ===== 50: jam sounds ========================================================================
    add (PB ("JAM CLEAN").amp (bAmp1, aCrystal, 38, 50, 50, 60, 55, 50).chorus (bFx1, 0.6f, 35, 35).off (bFx1)
         .delay (bDly1, dDigital, 400, sOff, 25, 20).off (bDly1).reverb (rHall, 2.0f, 20, 20).ctls (T (bFx1), T (bDly1), tap));
    add (PB ("JAM CRUNCH").amp (bAmp1, aBrit, 60, 50, 58, 60, 55, 60).delay (bDly1, dAnalog, 380, sOff, 22, 18).off (bDly1)
         .reverb (rRoom, 1.3f, 10, 16).ctls (T (bDly1), T (bRev), tap));
    add (PB ("JAM DRIVE").amp (bAmp1, a800, 66, 52, 62, 58, 55, 55).drive (bOd1, oGreen, 10, 10, 5).ns (-58)
         .delay (bDly1, dDigital, 400, sOff, 22, 18).off (bDly1).reverb (rRoom, 1.2f, 10, 14).ctls (T (bOd1), T (bDly1), tap));
    add (PB ("JAM SOLO").amp (bAmp1, aBoutique, 70, 50, 62, 55, 52, 55).ns (-58).soloBoost (bEq2, 4, 3)
         .delay (bDly1, dDigital, 420, s4d, 30, 24).reverb (rHall, 2.4f, 30, 20).ctls (T (bEq2), T (bDly1), tap));
    add (PB ("JAM -1OCT").amp (bAmp1, aBrit, 50, 55, 55, 55, 50, 58).octave (bFx1, 70, 0, 0, 80)
         .reverb (rRoom, 1.2f, 10, 14).ctls (T (bFx1), T (bRev), tap));

    // Patch levels, matched to the original Onyx banks (measured with "OnyxTool render": 80% of the
    // RMS difference, rounded to 0.5 dB, peaks kept under +6 dB)
    static constexpr float kLevelTrim[] = {
        0.0f, 3.0f, 0.0f, 2.5f, -2.5f, 0.0f, 0.0f, 2.0f, -4.5f, 4.5f, 0.0f, 0.0f, 0.0f, 0.0f, 4.5f, 0.0f, 0.0f, 0.0f, -2.5f, 0.0f, 3.5f, 4.5f,
        1.5f, 3.5f, 0.0f, 0.0f, 0.0f, -3.5f, -3.5f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 2.0f, 0.0f, 2.5f, -2.5f, 3.5f, 0.0f, 5.5f, 0.0f, 0.0f, -3.5f,
        0.0f, 1.5f, 0.0f, 0.0f, 5.0f, -2.5f, 0.0f, 3.0f, 5.5f, 7.5f, -2.0f, 0.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.5f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 4.0f, 3.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -4.0f, 0.0f, 2.0f, 5.0f, 3.5f, 0.0f, -3.0f, 2.0f, -4.5f, -2.5f,
        0.0f, -2.0f, 2.5f, 0.0f, 0.0f, 5.5f, 0.0f, -5.5f, 3.0f, 3.5f, 2.0f, 4.5f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, -3.0f, 2.0f, 0.0f, 3.5f, 0.0f,
        0.0f, 3.0f, -2.0f, 3.5f, 5.0f, 2.0f, 3.0f, 0.0f, 5.0f, 0.0f, -3.0f, 3.5f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.5f, 0.0f, -3.0f,
        5.0f, 0.0f, 0.0f, -3.5f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 4.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 2.5f, 0.0f, 2.5f, 0.0f, 0.0f, 1.5f, 0.0f, 1.5f, -2.0f,
        -2.0f, 0.0f, 3.0f, 0.0f, -3.0f, 3.0f, 0.0f, 3.5f, 0.0f, 0.0f, 3.0f, 2.5f, 0.0f, 3.0f, 2.0f, 0.0f, -1.5f, 0.0f, 0.0f, 0.0f, -2.0f, 0.0f, 0.0f, -2.0f,
        -4.5f, 0.0f, 0.0f, 0.0f, 3.5f, 0.0f, 0.0f, -3.0f, 0.0f, -3.0f, 2.0f, 2.0f, 0.0f, 2.5f, 2.0f, 0.0f, -2.0f, 1.5f, 2.0f, 0.0f, 0.0f, 2.5f, 0.0f, 2.0f,
        2.0f, 1.5f, 0.0f, -2.5f, 0.0f, 0.0f, -2.5f, 2.5f, 0.0f, 0.0f, 0.0f, 1.5f, 0.0f, 0.0f, 2.5f, 3.5f, 1.5f, 0.0f, 0.0f, -2.5f, -2.0f, 0.0f,
        0.0f, -2.0f, 3.0f, 0.0f, -2.0f, -2.0f, 0.0f, 4.5f, 1.5f, 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.5f
    };
    static_assert (sizeof (kLevelTrim) / sizeof (float) == 250);
    jassert (v.size() - first == 250);
    const auto* spec = paramSpec (bPatch, 0, psLevel);
    for (size_t i = 0; i < 250 && first + i < v.size(); ++i)
    {
        auto& t = v[first + i];
        const juce::Identifier id (slotId (bPatch, psLevel));
        t.setProperty (id, spec->toNorm (spec->toValue ((float) t.getProperty (id)) + kLevelTrim[i]), nullptr);
    }
}
} // namespace onyx::factory
