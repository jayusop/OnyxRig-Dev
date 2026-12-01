// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PatchLibrary.h"
#include "../DSP/AmpModel.h"

namespace onyx
{
namespace patch
{
const juce::StringArray& paramIds()
{
    static const juce::StringArray ids = []
    {
        juce::StringArray a;
        for (int b = 0; b < kNumPages; ++b)
        {
            if (b < kNumBlocks) { a.add (onId (b)); if (hasTypeParam (b)) a.add (typeId (b)); }
            for (int s = 0; s < maxParams (b); ++s) a.add (slotId (b, s));
        }
        return a;
    }();
    return ids;
}

float typeToNorm (int block, int typeIndex)
{
    const int n = (int) blockInfo (block).types.size();
    return n > 1 ? juce::jlimit (0.0f, 1.0f, (float) typeIndex / (float) (n - 1)) : 0.0f;
}

int normToType (int block, float norm)
{
    const int n = (int) blockInfo (block).types.size();
    return n > 1 ? juce::roundToInt (juce::jlimit (0.0f, 1.0f, norm) * (float) (n - 1)) : 0;
}

juce::ValueTree makeInit (const juce::String& patchName)
{
    juce::ValueTree t (tag);
    t.setProperty (name, patchName, nullptr);
    t.setProperty (chain, chainToString (defaultChainOrder()), nullptr);
    for (int b = 0; b < kNumPages; ++b)
    {
        if (b < kNumBlocks)
        {
            t.setProperty (juce::Identifier (onId (b)), (b == bAmp1 || b == bNs) ? 1.0f : 0.0f, nullptr);
            const int type = b == bAmp1 || b == bAmp2 ? 2 : 0;
            t.setProperty (juce::Identifier (typeId (b)), typeToNorm (b, type), nullptr);
            for (int s = 0; s < maxParams (b); ++s)
            {
                const auto* spec = paramSpec (b, type, s);
                float v = spec ? spec->defaultNorm() : 0.0f;
                if (spec && (b == bAmp1 || b == bAmp2) && s == 9)
                    v = spec->toNorm ((float) dsp::AmpChannel::defaultCabFor (type));
                t.setProperty (juce::Identifier (slotId (b, s)), v, nullptr);
            }
        }
        else
            for (int s = 0; s < maxParams (b); ++s)
                t.setProperty (juce::Identifier (slotId (b, s)), paramSpec (b, 0, s)->defaultNorm(), nullptr);
    }
    return t;
}
} // namespace patch

//==============================================================================
namespace
{
/** small builder for readable factory patch definitions (values in display units) */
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
    /** amp shorthand: gain, bass, middle, treble, presence, master */
    PB& amp (int b, int ty, float g, float bs, float md, float tr, float pr, float ms)
    {
        on (b).type (b, ty);
        return p (b, 0, g).p (b, 1, bs).p (b, 2, md).p (b, 3, tr).p (b, 4, pr).p (b, 5, ms);
    }
    PB& drive (int b, int ty, float drv, float tone, float lvl)
    {
        on (b).type (b, ty);
        return p (b, 0, drv).p (b, 1, tone).p (b, 2, lvl);
    }
    PB& delay (int b, int ty, float ms, int sync, float fb, float lvl)
    {
        on (b).type (b, ty);
        return p (b, 0, ms).p (b, 1, (float) sync).p (b, 2, fb).p (b, 3, lvl);
    }
    PB& reverb (int ty, float time, float pre, float lvl)
    {
        on (bRev).type (bRev, ty);
        return p (bRev, 0, time).p (bRev, 1, pre).p (bRev, 2, lvl);
    }
    PB& ctl (int which, int target) { return p (bPatch, psCtl1 + which, (float) target); }
    operator juce::ValueTree() const { return t; }
};

enum AmpT { aCrystal, aTweed, aBlack, aBrit, aPlexi, a800, aBoutique, aMark, a51, aRecto, aUltra };
enum OdT { oBoost, oTreble, oBlues, oGreen, oTransparent, oCrunch, oClassic, oOpAmp, oMetal, oVFuzz, oMuff, oOcta };
enum DlyT { dDigital, dAnalog, dTape, dPingPong, dMod, dReverse };
enum RevT { rRoom, rHall, rPlate, rSpring, rMod };
enum Sync { sOff, s1, s2d, s2, s2t, s4d, s4, s4t, s8d, s8, s8t, s16d, s16 };
} // namespace

std::vector<juce::ValueTree> buildFactoryPatches()
{
    std::vector<juce::ValueTree> v;
    // ---- bank 1: clean ----------------------------------------------------------------
    v.push_back (PB ("CRYSTAL CHORUS").amp (bAmp1, aCrystal, 45, 55, 50, 60, 55, 50)
                 .on (bComp).type (bComp, 1).p (bComp, 0, 45)
                 .on (bFx1).type (bFx1, fxChorus).p (bFx1, 0, 0.7f).p (bFx1, 1, 50).p (bFx1, 3, 55)
                 .reverb (rHall, 2.6f, 25, 28).ctl (0, bFx1 + 1).ctl (1, bDly1 + 1)
                 .delay (bDly1, dDigital, 420, sOff, 25, 25).off (bDly1));
    v.push_back (PB ("BLACK PANEL SPRING").amp (bAmp1, aBlack, 38, 55, 45, 62, 50, 55).p (bAmp1, 7, 1)
                 .on (bComp).type (bComp, 1).p (bComp, 0, 35)
                 .reverb (rSpring, 2.2f, 0, 35)
                 .on (bFx2).type (bFx2, fxTremolo).p (bFx2, 0, 5.0f).p (bFx2, 1, 45).off (bFx2).ctl (0, bFx2 + 1));
    v.push_back (PB ("ROTARY CLEAN").amp (bAmp1, aCrystal, 55, 50, 55, 50, 50, 50)
                 .on (bFx1).type (bFx1, fxRotary).p (bFx1, 4, 35)
                 .reverb (rRoom, 1.2f, 10, 22).ctl (0, bFx1 + 1));
    v.push_back (PB ("FUNK WAH").amp (bAmp1, aBlack, 32, 50, 55, 60, 55, 50)
                 .on (bComp).type (bComp, 2).p (bComp, 0, 60).p (bComp, 1, 35)
                 .on (bPfx).type (bPfx, 0)
                 .reverb (rRoom, 0.9f, 5, 18).p (bPatch, psLevel, 5.0f));
    // ---- bank 2: crunch ---------------------------------------------------------------
    v.push_back (PB ("TWEED BLUES").amp (bAmp1, aTweed, 62, 55, 60, 55, 50, 60)
                 .drive (bOd1, oBlues, 35, 5, 2).off (bOd1).ctl (0, bOd1 + 1)
                 .reverb (rRoom, 1.4f, 12, 25));
    v.push_back (PB ("BRIT CHIME").amp (bAmp1, aBrit, 55, 45, 55, 65, 50, 60).p (bAmp1, 4, 45)
                 .delay (bDly1, dAnalog, 380, sOff, 28, 25)
                 .reverb (rPlate, 1.8f, 15, 22));
    v.push_back (PB ("PLEXI CRUNCH").amp (bAmp1, aPlexi, 65, 50, 62, 60, 55, 60)
                 .drive (bOd1, oTreble, 55, 0, 0)
                 .drive (bOd2, oGreen, 20, 10, 6).off (bOd2)
                 .reverb (rRoom, 1.3f, 10, 20));
    v.push_back (PB ("VIBE BLUES").amp (bAmp1, aTweed, 55, 50, 55, 55, 50, 55)
                 .drive (bOd1, oTransparent, 40, 0, 0)
                 .on (bFx1).type (bFx1, fxUniV).p (bFx1, 0, 2.0f).p (bFx1, 1, 75)
                 .reverb (rRoom, 1.6f, 10, 22).ctl (0, bFx1 + 1));
    // ---- bank 3: lead -----------------------------------------------------------------
    v.push_back (PB ("BRIT 800 ROCK").amp (bAmp1, a800, 60, 55, 65, 58, 55, 55)
                 .drive (bOd1, oGreen, 5, 5, 6)
                 .delay (bDly1, dDigital, 450, s4, 22, 22).off (bDly1).ctl (1, bDly1 + 1)
                 .reverb (rRoom, 1.5f, 15, 18));
    v.push_back (PB ("BOUTIQUE LEAD").amp (bAmp1, aBoutique, 70, 50, 60, 55, 50, 55)
                 .delay (bDly1, dTape, 420, sOff, 30, 28)
                 .reverb (rHall, 2.4f, 30, 22));
    v.push_back (PB ("MARK SOLO").amp (bAmp1, aMark, 72, 45, 60, 60, 50, 55)
                 .on (bEq1).p (bEq1, 2, 750).p (bEq1, 4, 3.0f)
                 .delay (bDly1, dDigital, 360, s8d, 25, 25)
                 .reverb (rHall, 2.8f, 35, 22));
    v.push_back (PB ("PITCH OCTAVE LEAD").amp (bAmp1, a800, 66, 55, 60, 55, 55, 55)
                 .on (bFx3).type (bFx3, fxPitch).p (bFx3, 0, 12).p (bFx3, 2, 45)
                 .delay (bDly1, dDigital, 380, sOff, 25, 22)
                 .reverb (rHall, 2.2f, 25, 20).ctl (0, bFx3 + 1));
    // ---- bank 4: high gain ------------------------------------------------------------
    v.push_back (PB ("HI-GAIN RHYTHM").amp (bAmp1, a51, 62, 55, 50, 58, 55, 50)
                 .drive (bOd1, oGreen, 0, 10, 6)
                 .on (bNs).p (bNs, 0, -55)
                 .reverb (rRoom, 0.9f, 5, 10));
    v.push_back (PB ("MODERN METAL").amp (bAmp1, aUltra, 70, 55, 42, 60, 60, 50)
                 .drive (bOd1, oGreen, 0, 15, 6)
                 .on (bNs).p (bNs, 0, -50).p (bNs, 2, 95)
                 .on (bEq1).p (bEq1, 0, 60).p (bEq1, 2, 500).p (bEq1, 4, -3.5f).p (bEq1, 9, 9000));
    v.push_back (PB ("RECTO DOOM").amp (bAmp1, aRecto, 68, 65, 45, 50, 45, 55).p (bAmp1, 8, 70)
                 .drive (bOd1, oMuff, 45, -10, -2).off (bOd1).ctl (0, bOd1 + 1)
                 .on (bNs).p (bNs, 0, -55)
                 .reverb (rHall, 3.0f, 20, 15));
    v.push_back (PB ("DUAL AMP STACK").amp (bAmp1, aPlexi, 70, 50, 60, 60, 55, 60).p (bAmp1, 14, -60)
                 .amp (bAmp2, aRecto, 55, 55, 45, 55, 55, 50).p (bAmp2, 14, 60)
                 .drive (bOd1, oGreen, 5, 10, 5)
                 .on (bNs).p (bNs, 0, -58)
                 .reverb (rRoom, 1.1f, 8, 14).ctl (0, ctlAmpSelect));
    // ---- bank 5: ambient / fx ----------------------------------------------------------
    v.push_back (PB ("AMBIENT SWELL").amp (bAmp1, aBlack, 40, 50, 50, 55, 50, 50)
                 .on (bFx1).type (bFx1, fxSlowGear).p (bFx1, 1, 600)
                 .delay (bDly1, dMod, 480, s4d, 45, 35).p (bDly1, 7, 35)
                 .delay (bDly2, dReverse, 700, sOff, 30, 20)
                 .reverb (rMod, 7.0f, 40, 40).p (bPatch, psLevel, 4.0f));
    v.push_back (PB ("FUZZ ROYALE").amp (bAmp1, aPlexi, 35, 50, 60, 55, 50, 60)
                 .drive (bOd1, oVFuzz, 70, 0, 0)
                 .reverb (rRoom, 1.2f, 10, 18));
    v.push_back (PB ("OCTA FUZZ LEAD").amp (bAmp1, aBrit, 40, 50, 55, 55, 50, 55)
                 .drive (bOd1, oOcta, 65, 5, -2)
                 .on (bFx1).type (bFx1, fxOctave).p (bFx1, 0, 50).p (bFx1, 3, 80).off (bFx1).ctl (0, bFx1 + 1)
                 .delay (bDly1, dAnalog, 330, sOff, 25, 20).p (bPatch, psLevel, 5.0f));
    v.push_back (PB ("SHOEGAZE WALL").amp (bAmp1, aBlack, 50, 55, 50, 55, 50, 55)
                 .drive (bOd1, oMuff, 60, 10, -3)
                 .on (bFx1).type (bFx1, fxFlanger).p (bFx1, 0, 0.15f).p (bFx1, 3, 40)
                 .delay (bDly1, dReverse, 600, sOff, 40, 30)
                 .reverb (rHall, 8.0f, 30, 45));
    return v;
}

//==============================================================================
PatchLibrary::PatchLibrary() : factory (buildFactoryPatches()) {}

juce::File PatchLibrary::userFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Application Support").getChildFile ("Onyx Audio").getChildFile ("Onyx Rig").getChildFile ("UserPatches.xml");
}

void PatchLibrary::ensureUserLoaded()
{
    if (userLoaded) return;
    userLoaded = true;
    user = juce::ValueTree ("USERPATCHES");
    if (auto xml = juce::XmlDocument::parse (userFile()))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.hasType ("USERPATCHES")) user = t;
    }
}

void PatchLibrary::reloadUser()
{
    const juce::ScopedLock sl (lock);
    userLoaded = false;
    ensureUserLoaded();
}

void PatchLibrary::saveUser()
{
    auto f = userFile();
    f.getParentDirectory().createDirectory();
    if (auto xml = user.createXml())
        xml->writeTo (f);
}

juce::ValueTree PatchLibrary::get (bool isUser, int index)
{
    if (! isUser)
        return (index >= 0 && index < (int) factory.size()) ? factory[(size_t) index].createCopy() : patch::makeInit();
    const juce::ScopedLock sl (lock);
    ensureUserLoaded();
    for (auto c : user)
        if ((int) c.getProperty ("slot", -1) == index)
        {
            auto copy = c.createCopy();
            copy.removeProperty ("slot", nullptr);
            return copy;
        }
    return patch::makeInit();
}

juce::String PatchLibrary::nameOf (bool isUser, int index)
{
    return get (isUser, index).getProperty (patch::name, "INIT PATCH").toString();
}

void PatchLibrary::writeUser (int index, const juce::ValueTree& p)
{
    const juce::ScopedLock sl (lock);
    ensureUserLoaded();
    for (int i = user.getNumChildren(); --i >= 0;)
        if ((int) user.getChild (i).getProperty ("slot", -1) == index)
            user.removeChild (i, nullptr);
    auto c = p.createCopy();
    c.setProperty ("slot", index, nullptr);
    user.appendChild (c, nullptr);
    saveUser();
}

juce::String PatchLibrary::locationLabel (bool isUser, int index)
{
    return juce::String (isUser ? "U" : "P") + juce::String (index / kSlotsPerBank + 1).paddedLeft ('0', 2)
         + "-" + juce::String (index % kSlotsPerBank + 1);
}

} // namespace onyx
