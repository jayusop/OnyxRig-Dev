// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Patches: a ValueTree holding the name, chain order, user-IR paths and the normalised value of
// every patch parameter. Factory patches are built in code; 200 user patches (50 banks x 4)
// are stored in ~/Library/Application Support/Onyx Audio/Onyx Rig/UserPatches.xml and shared
// by all plug-in instances.
#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include "BlockDefs.h"

namespace onyx
{
namespace patch
{
    inline const juce::Identifier tag { "PATCH" };
    inline const juce::Identifier name { "name" };
    inline const juce::Identifier chain { "chain" };
    inline const juce::Identifier ir1 { "ir1" };
    inline const juce::Identifier ir2 { "ir2" };

    /** all parameter IDs that belong to a patch (blocks + patch page) */
    const juce::StringArray& paramIds();
    /** the TYPE parameters are stored normalised (0..1), like every other host parameter */
    float typeToNorm (int block, int typeIndex);
    int normToType (int block, float norm);
    /** INIT patch: every block at its defaults, AMP1 + NS on */
    juce::ValueTree makeInit (const juce::String& patchName = "INIT PATCH");
}

class PatchLibrary
{
public:
    static constexpr int kSlotsPerBank = 4;
    static constexpr int kUserBanks = 50;
    static constexpr int kUserPatches = kUserBanks * kSlotsPerBank;

    PatchLibrary();

    int numPatches (bool isUser) const { return isUser ? kUserPatches : (int) factory.size(); }
    int numBanks (bool isUser) const   { return (numPatches (isUser) + kSlotsPerBank - 1) / kSlotsPerBank; }
    juce::ValueTree get (bool user, int index);
    juce::String nameOf (bool user, int index);
    void writeUser (int index, const juce::ValueTree& p);
    static juce::String locationLabel (bool user, int index);   // "U01-1" / "P03-2"

    static juce::File userFile();
    void reloadUser();

private:
    void ensureUserLoaded();
    void saveUser();
    std::vector<juce::ValueTree> factory;
    juce::ValueTree user;              // <USERPATCHES> with PATCH children carrying a "slot" property
    bool userLoaded = false;
    juce::CriticalSection lock;
};

std::vector<juce::ValueTree> buildFactoryPatches();

} // namespace onyx
