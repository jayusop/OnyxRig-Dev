// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine/RigEngine.h"
#include "Engine/PatchLibrary.h"

class OnyxRigProcessor : public juce::AudioProcessor,
                         private juce::AudioProcessorValueTreeState::Listener,
                         private juce::Timer
{
public:
    OnyxRigProcessor();
    ~OnyxRigProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Onyx Rig"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return hostProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Panel API (message thread)
    juce::AudioProcessorValueTreeState apvts;
    onyx::RigEngine engine;
    onyx::PatchLibrary library;

    juce::RangedAudioParameter* param (const juce::String& id) const { return apvts.getParameter (id); }
    float paramValue (int block, int slot) const;           // display units
    int blockType (int block) const;
    bool blockOn (int block) const;
    void setParamNorm (const juce::String& id, float norm);  // with host gesture
    void toggleBlock (int block);
    void setBlockType (int block, int type);                 // resets knobs to the type defaults

    void selectPatch (bool user, int index);
    void writePatch (int userIndex);
    void initPatch();
    juce::ValueTree capturePatch() const;
    void applyPatch (const juce::ValueTree& p);
    bool exportPatch (const juce::File& f) const;
    bool importPatch (const juce::File& f);

    bool isUserBank() const   { return userBank; }
    int currentIndex() const  { return patchIndex; }
    int pendingBank() const   { return pendingBankIndex; }
    bool isEdited() const     { return edited.load(); }
    juce::String getPatchName() const { return patchName; }
    void setPatchName (const juce::String& n);
    void setBankMode (bool user);

    // footswitches
    void footBankStep (int delta);
    void footNumber (int number);          // 0..3
    void footCtl (int which);              // 0..2
    void tapTempo();
    bool ctlState (int which) const;
    juce::String ctlLabel (int which) const;

    // chain
    void moveNode (int position, int delta);
    onyx::ChainOrder getChain() const { return engine.getChain(); }

    // expression pedal
    float expressionValue() const;         // 0..1
    void setExpression (float v);
    bool expressionDrivesWah() const;

    void setUserIr (int amp, const juce::File& f);
    juce::File getUserIr (int amp) const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout (OnyxRigProcessor& self);
    void parameterChanged (const juce::String&, float) override;
    void timerCallback() override;
    void storeChainInState();

    bool userBank = false;
    int patchIndex = 0, pendingBankIndex = -1, hostProgram = 0;
    juce::String patchName { "INIT PATCH" };
    std::atomic<bool> edited { false };
    bool applying = false;
    std::atomic<int> pendingProgramChange { -1 };
    juce::Array<double> tapTimes;
    juce::File userIr[2];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OnyxRigProcessor)
};
