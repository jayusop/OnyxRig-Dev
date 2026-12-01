// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Hardware-style panel controls: knurled knobs, endless encoder, rubber buttons with LEDs,
// metal footswitches, expression pedal and LED meters.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "RigLookAndFeel.h"

namespace onyx::ui
{
class RigKnob : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Size { Small, Medium, Large };
    explicit RigKnob (Size s = Size::Medium) : size (s) {}

    /** binds to a host parameter (nullptr = disabled); steps > 1 snaps to that many positions */
    void bind (juce::RangedAudioParameter* p, int steps = 0);
    juce::RangedAudioParameter* bound() const { return param; }
    std::function<void()> onEdit;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void setNorm (float v);
    Size size;
    juce::RangedAudioParameter* param = nullptr;
    int steps = 0;
    float dragStart = 0, dragAccum = 0;
    bool dragging = false;
};

/** endless rotary encoder: reports detents */
class EncoderDial : public juce::Component
{
public:
    std::function<void (int)> onStep;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    float angle = 0, accum = 0, lastY = 0, wheelAccum = 0;
};

class PanelButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    PanelButton (const juce::String& label, juce::Colour led = juce::Colour()) : text (label), ledColour (led) {}
    std::function<void()> onClick;
    std::function<bool()> ledState;
    juce::String text;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { pressed = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        pressed = false; repaint();
        if (contains (e.getPosition()) && onClick) onClick();
    }

private:
    juce::Colour ledColour;
    bool pressed = false;
};

class FootSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit FootSwitch (const juce::String& label) : text (label) {}
    std::function<void()> onPress;
    std::function<juce::Colour()> ledColour;
    std::function<int()> ledMode;              // 0 off, 1 on, 2 blinking
    std::function<juce::String()> caption;     // small LCD strip above the switch
    juce::String text;
    int blinkPhase = 0;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { pressed = false; repaint(); }

private:
    bool pressed = false;
};

class ExpressionPedal : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<float()> getValue;
    std::function<void (float)> setValue;
    std::function<bool()> toeState;
    std::function<void()> onToe;
    std::function<juce::String()> targetLabel;
    std::function<void()> onGestureStart, onGestureEnd;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    juce::Rectangle<float> treadleArea() const;
    juce::Rectangle<float> toeArea() const;
    float dragStartValue = 0;
    bool draggingPedal = false;
};

class LedMeter : public juce::Component
{
public:
    std::function<float()> level;       // linear peak
    void paint (juce::Graphics&) override;
};

} // namespace onyx::ui
