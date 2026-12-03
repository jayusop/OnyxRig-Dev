// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace onyx::ui
{
namespace col
{
    const juce::Colour chassis   { 0xff141517 };
    const juce::Colour chassisHi { 0xff23252a };
    const juce::Colour deck      { 0xff0c0d0e };
    const juce::Colour print     { 0xffc9ccd2 };     // silk-screen text
    const juce::Colour printDim  { 0xff7d828b };
    const juce::Colour accent    { 0xffff3b30 };     // red LED / accent
    const juce::Colour lcdBg     { 0xff081521 };   // backlit panel, edge tone
    const juce::Colour lcdGlow   { 0xff1c4466 };   // backlit panel, centre hot-spot
    const juce::Colour lcdText   { 0xfff4faff };
    const juce::Colour lcdDim    { 0xffa3bbd0 };   // secondary text - readable on the lit panel
    const juce::Colour lcdOff    { 0xff0c1c2b };   // unlit cells / tracks
    const juce::Colour lcdAccent { 0xff5fd0ff };
}

class RigLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RigLookAndFeel();
    static juce::Font font (float height, bool bold = false);
    static juce::Font mono (float height, bool bold = false);

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;
    juce::Font getPopupMenuFont() override { return font (15.0f); }
    void drawAlertBox (juce::Graphics&, juce::AlertWindow&, const juce::Rectangle<int>& textArea, juce::TextLayout&) override;
};

/** shared drawing helpers */
void drawScrew (juce::Graphics& g, juce::Point<float> c, float r);
void drawLed (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, bool lit);
void drawPrintedLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float height,
                       juce::Justification j = juce::Justification::centred, juce::Colour c = col::print);

} // namespace onyx::ui
