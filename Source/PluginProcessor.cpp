// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace onyx;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout OnyxRigProcessor::createLayout (OnyxRigProcessor& self)
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto init = patch::makeInit();

    for (int b = 0; b < kNumPages; ++b)
    {
        const auto& info = blockInfo (b);
        if (b < kNumBlocks)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { onId (b), 1 },
                                                                    juce::String (info.longName) + " ON",
                                                                    (float) init.getProperty (juce::Identifier (onId (b))) >= 0.5f));
            juce::StringArray types;
            for (auto* t : info.types) types.add (t);
            if (hasTypeParam (b))
                layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { typeId (b), 1 },
                                                                      juce::String (info.longName) + " TYPE", types,
                                                                      patch::normToType (b, (float) init.getProperty (juce::Identifier (typeId (b))))));
        }
        for (int s = 0; s < maxParams (b); ++s)
        {
            juce::String name = info.perTypeParams ? juce::String (info.longName) + " PARAM " + juce::String (s + 1)
                                                   : juce::String (info.longName) + " " + paramSpec (b, 0, s)->name;
            auto* selfPtr = &self;
            auto attrs = juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([selfPtr, b, s] (float v, int)
                {
                    const int type = b < kNumBlocks ? selfPtr->blockType (b) : 0;
                    if (auto* spec = paramSpec (b, type, s)) return spec->format (spec->toValue (v));
                    return juce::String ("-");
                })
                .withValueFromStringFunction ([selfPtr, b, s] (const juce::String& text)
                {
                    const int type = b < kNumBlocks ? selfPtr->blockType (b) : 0;
                    if (auto* spec = paramSpec (b, type, s))
                    {
                        if (spec->isChoice())
                        {
                            for (int i = 0; i < spec->numChoices(); ++i)
                                if (spec->format ((float) i).equalsIgnoreCase (text.trim())) return spec->toNorm ((float) i);
                        }
                        return spec->toNorm (text.retainCharacters ("-0123456789.").getFloatValue());
                    }
                    return 0.0f;
                });
            layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { slotId (b, s), 1 }, name,
                                                                     juce::NormalisableRange<float> (0.0f, 1.0f),
                                                                     (float) init.getProperty (juce::Identifier (slotId (b, s))), attrs));
        }
    }

    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { gid::input, 1 }, "Input Level",
                                                             juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { gid::output, 1 }, "Output Level",
                                                             juce::NormalisableRange<float> (-40.0f, 12.0f, 0.1f), 0.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { gid::hostSync, 1 }, "Tempo Sync To Host", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { gid::tuner, 1 }, "Tuner", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { gid::tunerMute, 1 }, "Tuner Mute", true));
    return layout;
}

OnyxRigProcessor::OnyxRigProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ONYXRIG", createLayout (*this))
{
    engine.attach (apvts);
    for (auto& id : patch::paramIds()) apvts.addParameterListener (id, this);
    applyPatch (library.get (false, 0));
    startTimerHz (20);
}

OnyxRigProcessor::~OnyxRigProcessor()
{
    stopTimer();
    for (auto& id : patch::paramIds()) apvts.removeParameterListener (id, this);
}

bool OnyxRigProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    const auto in = layouts.getMainInputChannelSet();
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void OnyxRigProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void OnyxRigProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isProgramChange()) pendingProgramChange = msg.getProgramChangeNumber();
        else if (msg.isController() && msg.getControllerNumber() == 11)
        {
            const auto id = expressionDrivesWah() ? slotId (bPfx, 0) : slotId (bFv, 0);
            if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost ((float) msg.getControllerValue() / 127.0f);
        }
    }

    double bpm = 0.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;

    // mono input layouts: make sure channel 0 holds the guitar
    engine.process (buffer, bpm);
}

juce::AudioProcessorEditor* OnyxRigProcessor::createEditor() { return new OnyxRigEditor (*this); }

//==============================================================================
float OnyxRigProcessor::paramValue (int block, int slot) const
{
    const int type = block < kNumBlocks ? blockType (block) : 0;
    const auto* spec = paramSpec (block, type, slot);
    auto* p = apvts.getRawParameterValue (slotId (block, slot));
    return (spec && p) ? spec->toValue (p->load()) : 0.0f;
}

int OnyxRigProcessor::blockType (int block) const
{
    if (! hasTypeParam (block)) return 0;
    return (int) apvts.getRawParameterValue (typeId (block))->load();
}

bool OnyxRigProcessor::blockOn (int block) const
{
    return block < kNumBlocks && apvts.getRawParameterValue (onId (block))->load() >= 0.5f;
}

void OnyxRigProcessor::setParamNorm (const juce::String& id, float norm)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, norm));
        p->endChangeGesture();
    }
}

void OnyxRigProcessor::toggleBlock (int block)
{
    if (block < 0 || block >= kNumBlocks) return;
    setParamNorm (onId (block), blockOn (block) ? 0.0f : 1.0f);
}

void OnyxRigProcessor::setBlockType (int block, int type)
{
    if (! hasTypeParam (block)) return;
    const int n = (int) blockInfo (block).types.size();
    type = juce::jlimit (0, n - 1, type);
    if (auto* p = apvts.getParameter (typeId (block)))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) type));
        p->endChangeGesture();
    }
    // FX blocks change their whole knob set; amps pick the matching cabinet
    if (blockInfo (block).perTypeParams)
        for (int s = 0; s < maxParams (block); ++s)
            if (auto* spec = paramSpec (block, type, s)) setParamNorm (slotId (block, s), spec->defaultNorm());
    if (block == bAmp1 || block == bAmp2)
        if (auto* spec = paramSpec (block, type, 9))
            setParamNorm (slotId (block, 9), spec->toNorm ((float) dsp::AmpChannel::defaultCabFor (type)));
}

//==============================================================================
juce::ValueTree OnyxRigProcessor::capturePatch() const
{
    juce::ValueTree t (patch::tag);
    t.setProperty (patch::name, patchName, nullptr);
    t.setProperty (patch::chain, chainToString (engine.getChain()), nullptr);
    if (userIr[0] != juce::File()) t.setProperty (patch::ir1, userIr[0].getFullPathName(), nullptr);
    if (userIr[1] != juce::File()) t.setProperty (patch::ir2, userIr[1].getFullPathName(), nullptr);
    for (auto& id : patch::paramIds())
        if (auto* p = apvts.getParameter (id))
            t.setProperty (juce::Identifier (id), p->getValue(), nullptr);
    return t;
}

void OnyxRigProcessor::applyPatch (const juce::ValueTree& p)
{
    if (! p.hasType (patch::tag)) return;
    applying = true;
    const auto init = patch::makeInit();
    for (auto& id : patch::paramIds())
        if (auto* prm = apvts.getParameter (id))
        {
            const juce::Identifier key (id);
            const float v = p.hasProperty (key) ? (float) p.getProperty (key) : (float) init.getProperty (key);
            prm->setValueNotifyingHost (v);
        }
    patchName = p.getProperty (patch::name, "INIT PATCH").toString();
    engine.setChain (chainFromString (p.getProperty (patch::chain).toString()));
    for (int a = 0; a < 2; ++a)
    {
        const auto path = p.getProperty (a == 0 ? patch::ir1 : patch::ir2).toString();
        userIr[a] = path.isNotEmpty() ? juce::File (path) : juce::File();
        engine.cabinet (a).setUserIr (userIr[a]);
    }
    storeChainInState();
    applying = false;
    edited = false;
}

void OnyxRigProcessor::selectPatch (bool user, int index)
{
    index = juce::jlimit (0, library.numPatches (user) - 1, index);
    userBank = user;
    patchIndex = index;
    pendingBankIndex = -1;
    applyPatch (library.get (user, index));
}

void OnyxRigProcessor::writePatch (int userIndex)
{
    userIndex = juce::jlimit (0, PatchLibrary::kUserPatches - 1, userIndex);
    library.writeUser (userIndex, capturePatch());
    userBank = true;
    patchIndex = userIndex;
    edited = false;
}

void OnyxRigProcessor::initPatch()
{
    applyPatch (patch::makeInit());
    edited = true;
}

bool OnyxRigProcessor::exportPatch (const juce::File& f) const
{
    if (auto xml = capturePatch().createXml()) return xml->writeTo (f);
    return false;
}

bool OnyxRigProcessor::importPatch (const juce::File& f)
{
    if (auto xml = juce::XmlDocument::parse (f))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (t.hasType (patch::tag)) { applyPatch (t); edited = true; return true; }
    }
    return false;
}

void OnyxRigProcessor::setPatchName (const juce::String& n)
{
    patchName = n.substring (0, 16).toUpperCase();
    edited = true;
}

void OnyxRigProcessor::setBankMode (bool user)
{
    if (user == userBank) return;
    selectPatch (user, 0);
}

//==============================================================================
void OnyxRigProcessor::footBankStep (int delta)
{
    const int banks = library.numBanks (userBank);
    const int base = pendingBankIndex >= 0 ? pendingBankIndex : patchIndex / PatchLibrary::kSlotsPerBank;
    pendingBankIndex = (base + delta + banks) % banks;
    if (pendingBankIndex == patchIndex / PatchLibrary::kSlotsPerBank) pendingBankIndex = -1;
}

void OnyxRigProcessor::footNumber (int number)
{
    const int bank = pendingBankIndex >= 0 ? pendingBankIndex : patchIndex / PatchLibrary::kSlotsPerBank;
    const int idx = bank * PatchLibrary::kSlotsPerBank + juce::jlimit (0, 3, number);
    if (idx < library.numPatches (userBank)) selectPatch (userBank, idx);
}

static int ctlTarget (const OnyxRigProcessor& p, int which)
{
    return juce::roundToInt (p.paramValue (bPatch, psCtl1 + juce::jlimit (0, 2, which)));
}

void OnyxRigProcessor::footCtl (int which)
{
    const int t = ctlTarget (*this, which);
    if (t >= 1 && t <= kNumBlocks) toggleBlock (t - 1);
    else if (t == ctlTap) tapTempo();
    else if (t == ctlTuner) setParamNorm (gid::tuner, apvts.getRawParameterValue (gid::tuner)->load() >= 0.5f ? 0.0f : 1.0f);
    else if (t == ctlAmpSelect)
    {
        // A/B: whichever amp is on goes off and the other one comes on (both on -> AMP1 only)
        const bool a1 = blockOn (bAmp1), a2 = blockOn (bAmp2);
        const bool toB = a1 && ! a2;
        setParamNorm (onId (bAmp1), toB ? 0.0f : 1.0f);
        setParamNorm (onId (bAmp2), toB ? 1.0f : 0.0f);
    }
}

bool OnyxRigProcessor::ctlState (int which) const
{
    const int t = ctlTarget (*this, which);
    if (t >= 1 && t <= kNumBlocks) return blockOn (t - 1);
    if (t == ctlTuner) return apvts.getRawParameterValue (gid::tuner)->load() >= 0.5f;
    if (t == ctlAmpSelect) return blockOn (bAmp2) && ! blockOn (bAmp1);
    return false;
}

juce::String OnyxRigProcessor::ctlLabel (int which) const
{
    const auto* spec = paramSpec (bPatch, 0, psCtl1 + which);
    return spec->format ((float) ctlTarget (*this, which));
}

void OnyxRigProcessor::tapTempo()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (! tapTimes.isEmpty() && now - tapTimes.getLast() > 2000.0) tapTimes.clear();
    tapTimes.add (now);
    while (tapTimes.size() > 5) tapTimes.remove (0);
    if (tapTimes.size() >= 2)
    {
        const double avg = (tapTimes.getLast() - tapTimes.getFirst()) / (tapTimes.size() - 1);
        const float bpm = juce::jlimit (40.0f, 250.0f, (float) (60000.0 / avg));
        setParamNorm (slotId (bPatch, psBpm), paramSpec (bPatch, 0, psBpm)->toNorm (bpm));
        // tapping means "use my tempo"
        setParamNorm (gid::hostSync, 0.0f);
    }
}

void OnyxRigProcessor::moveNode (int position, int delta)
{
    auto o = engine.getChain();
    const int to = position + delta;
    if (position < 0 || position >= kNumNodes || to < 0 || to >= kNumNodes) return;
    std::swap (o[(size_t) position], o[(size_t) to]);
    engine.setChain (o);
    storeChainInState();
    edited = true;
}

void OnyxRigProcessor::storeChainInState()
{
    apvts.state.setProperty (patch::chain, chainToString (engine.getChain()), nullptr);
}

bool OnyxRigProcessor::expressionDrivesWah() const { return blockOn (bPfx); }

float OnyxRigProcessor::expressionValue() const
{
    return apvts.getRawParameterValue (expressionDrivesWah() ? slotId (bPfx, 0) : slotId (bFv, 0))->load();
}

void OnyxRigProcessor::setExpression (float v)
{
    if (auto* p = apvts.getParameter (expressionDrivesWah() ? slotId (bPfx, 0) : slotId (bFv, 0)))
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
}

void OnyxRigProcessor::setUserIr (int amp, const juce::File& f)
{
    userIr[amp & 1] = f;
    engine.cabinet (amp).setUserIr (f);
    edited = true;
}

juce::File OnyxRigProcessor::getUserIr (int amp) const { return userIr[amp & 1]; }

//==============================================================================
void OnyxRigProcessor::parameterChanged (const juce::String&, float)
{
    if (! applying) edited = true;
}

void OnyxRigProcessor::timerCallback()
{
    engine.serviceMessageThread();
    const int pc = pendingProgramChange.exchange (-1);
    if (pc >= 0 && pc < library.numPatches (userBank)) selectPatch (userBank, pc);
}

//==============================================================================
int OnyxRigProcessor::getNumPrograms() { return library.numPatches (false); }

void OnyxRigProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    hostProgram = index;
    selectPatch (false, index);
}

const juce::String OnyxRigProcessor::getProgramName (int index)
{
    return PatchLibrary::locationLabel (false, index) + " " + library.nameOf (false, index);
}

void OnyxRigProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty (patch::chain, chainToString (engine.getChain()), nullptr);
    state.setProperty (patch::name, patchName, nullptr);
    state.setProperty ("userBank", userBank, nullptr);
    state.setProperty ("patchIndex", patchIndex, nullptr);
    state.setProperty ("edited", edited.load(), nullptr);
    state.setProperty (patch::ir1, userIr[0].getFullPathName(), nullptr);
    state.setProperty (patch::ir2, userIr[1].getFullPathName(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void OnyxRigProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    applying = true;
    apvts.replaceState (state);
    engine.setChain (chainFromString (state.getProperty (patch::chain).toString()));
    patchName = state.getProperty (patch::name, "INIT PATCH").toString();
    userBank = (bool) state.getProperty ("userBank", false);
    patchIndex = (int) state.getProperty ("patchIndex", 0);
    for (int a = 0; a < 2; ++a)
    {
        const auto path = state.getProperty (a == 0 ? patch::ir1 : patch::ir2).toString();
        userIr[a] = path.isNotEmpty() ? juce::File (path) : juce::File();
        engine.cabinet (a).setUserIr (userIr[a]);
    }
    applying = false;
    edited = (bool) state.getProperty ("edited", false);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OnyxRigProcessor(); }
