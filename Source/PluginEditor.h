// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "PluginProcessor.h"
#include "UI/Controls.h"
#include "UI/Display.h"

class OnyxRigEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kWidth = 1360, kHeight = 790;
    explicit OnyxRigEditor (OnyxRigProcessor&);
    ~OnyxRigEditor() override;
    void resized() override;

    // used by the UI test tool
    onyx::ui::Selection& selection() { return sel; }
    void pressButton (const juce::String& label);
    void stepEncoder (int delta) { moveCursor (delta); }

private:
    struct Chassis : juce::Component
    {
        void paint (juce::Graphics&) override;
    };

    void timerCallback() override;
    void refreshKnobs();
    void moveCursor (int delta);
    void showMenu();
    void showWriteMenu();
    void renamePatch();
    void chooseIr (int amp);
    void showMessage (const juce::String& s) { display.showMessage (s); }
    onyx::ui::PanelButton& addButton (const juce::String& label, juce::Colour led, std::function<void()> click,
                                      std::function<bool()> ledState = nullptr);

    OnyxRigProcessor& proc;
    onyx::ui::RigLookAndFeel lnf;
    onyx::ui::Selection sel;
    juce::Component panel;
    Chassis chassis;
    onyx::ui::LcdDisplay display { proc, sel };
    onyx::ui::RigKnob knobs[6];
    onyx::ui::RigKnob inputKnob { onyx::ui::RigKnob::Size::Medium }, outputKnob { onyx::ui::RigKnob::Size::Large };
    onyx::ui::LedMeter inMeter, outMeter;
    onyx::ui::EncoderDial dial;
    juce::OwnedArray<onyx::ui::PanelButton> buttons;
    juce::OwnedArray<onyx::ui::FootSwitch> foot;
    onyx::ui::ExpressionPedal pedal;
    juce::TooltipWindow tooltips { this, 600 };
    std::unique_ptr<juce::FileChooser> chooser;
    int blink = 0;
    int boundBlock = -1, boundType = -1, boundPage = -1;
    float lastPedalValue = -1.0f;
    bool lastPedalToe = false;
    juce::String lastPedalLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OnyxRigEditor)
};
