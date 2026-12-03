// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The main LCD: patch header, signal-chain view (click = select, double-click = on/off,
// drag = reorder), the selected block's parameter page and the tuner.
#pragma once

#include "Controls.h"
#include "../Engine/BlockDefs.h"
#include "../DSP/Tuner.h"

class OnyxRigProcessor;

namespace onyx::ui
{
struct Selection
{
    int node = nAmp;
    int ampSide = 0;
    bool patchPage = false;
    int page = 0;
    int block() const { return patchPage ? (int) bPatch : (node == nAmp ? bAmp1 + ampSide : nodeFirstBlock (node)); }
};

class LcdDisplay : public juce::Component
{
public:
    static constexpr int kWidth = 760, kHeight = 262, kColumns = 6;
    LcdDisplay (OnyxRigProcessor& p, Selection& s) : proc (p), sel (s) {}

    std::function<void()> onSelectionChanged;
    std::function<void (const juce::String&)> onMessage;
    void tick (const dsp::Tuner::Reading& tuner);
    void showMessage (const juce::String& text) { message = text; messageTimer = 45; repaint(); }
    /** x-centre of parameter column i (for aligning the knobs below the display) */
    static float columnCentre (int i) { return (float) kWidth / kColumns * ((float) i + 0.5f); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> tileRect (int position) const;
    int tileAt (juce::Point<float> p, int* ampSide = nullptr) const;
    juce::Rectangle<float> paramArea() const { return { 0.0f, 168.0f, (float) kWidth, (float) kHeight - 172.0f }; }
    void paintHeader (juce::Graphics&);
    void paintChain (juce::Graphics&);
    void paintParams (juce::Graphics&);
    void paintTuner (juce::Graphics&);
    juce::RangedAudioParameter* columnParam (int column, const ParamSpec** spec = nullptr) const;
    const juce::Image& backlight (float scale);

    juce::Image backlightCache;   // static lit panel (gradient, LED edges, pixel grid)

    OnyxRigProcessor& proc;
    Selection& sel;
    dsp::Tuner::Reading tunerReading;
    int blink = 0;
    juce::String message;
    int messageTimer = 0;

    // mouse state
    int dragNode = -1, dragColumn = -1;
    bool reordering = false;
    float dragX = 0, paramDragStart = 0;
};

} // namespace onyx::ui
