// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "RigLookAndFeel.h"

namespace onyx::ui
{
RigLookAndFeel::RigLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff15171a));
    setColour (juce::PopupMenu::textColourId, col::print);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff2b3138));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff15171a));
    setColour (juce::AlertWindow::textColourId, col::print);
    setColour (juce::AlertWindow::outlineColourId, juce::Colour (0xff3a3f46));
    setColour (juce::TextEditor::backgroundColourId, col::lcdBg);
    setColour (juce::TextEditor::textColourId, col::lcdText);
    setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff3a3f46));
    setColour (juce::TextEditor::focusedOutlineColourId, col::lcdAccent);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff24272c));
    setColour (juce::TextButton::textColourOffId, col::print);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff24272c));
    setColour (juce::ResizableWindow::backgroundColourId, col::chassis);
}

juce::Font RigLookAndFeel::font (float h, bool bold)
{
    return juce::Font (juce::FontOptions ("Helvetica Neue", h, bold ? juce::Font::bold : juce::Font::plain));
}

juce::Font RigLookAndFeel::mono (float h, bool bold)
{
    return juce::Font (juce::FontOptions ("Menlo", h, bold ? juce::Font::bold : juce::Font::plain));
}

void RigLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (juce::Colour (0xff3a3f46));
    g.drawRect (0, 0, w, h);
}

void RigLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                                        bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                                        const juce::String& shortcut, const juce::Drawable* icon, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (juce::Colour (0xff30353b));
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }
    LookAndFeel_V4::drawPopupMenuItem (g, area, isSeparator, isActive, isHighlighted, isTicked, hasSubMenu, text, shortcut, icon, textColour);
}

void RigLookAndFeel::drawAlertBox (juce::Graphics& g, juce::AlertWindow& w, const juce::Rectangle<int>& textArea, juce::TextLayout& layout)
{
    g.fillAll (findColour (juce::AlertWindow::backgroundColourId));
    g.setColour (findColour (juce::AlertWindow::outlineColourId));
    g.drawRect (w.getLocalBounds());
    layout.draw (g, textArea.toFloat());
}

//==============================================================================
void drawScrew (juce::Graphics& g, juce::Point<float> c, float r)
{
    juce::ColourGradient grad (juce::Colour (0xff5a5e66), c.x - r, c.y - r, juce::Colour (0xff1a1b1e), c.x + r, c.y + r, false);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (juce::Colour (0xff0a0a0b));
    g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 0.8f);
    juce::Path slot;
    slot.addRectangle (-r * 0.7f, -r * 0.12f, r * 1.4f, r * 0.24f);
    g.setColour (juce::Colour (0xff101113));
    g.fillPath (slot, juce::AffineTransform::rotation (0.6f).translated (c));
    slot.applyTransform (juce::AffineTransform::rotation (juce::MathConstants<float>::halfPi));
    g.fillPath (slot, juce::AffineTransform::rotation (0.6f).translated (c));
}

void drawLed (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, bool lit)
{
    if (lit)
    {
        juce::ColourGradient glow (colour.withAlpha (0.55f), c.x, c.y, colour.withAlpha (0.0f), c.x + r * 3.2f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (c.x - r * 3.2f, c.y - r * 3.2f, r * 6.4f, r * 6.4f);
    }
    g.setColour (juce::Colour (0xff050505));
    g.fillEllipse (c.x - r - 1.2f, c.y - r - 1.2f, 2 * r + 2.4f, 2 * r + 2.4f);
    juce::ColourGradient body (lit ? colour.brighter (0.6f) : colour.withMultipliedBrightness (0.22f), c.x - r * 0.3f, c.y - r * 0.4f,
                               lit ? colour : colour.withMultipliedBrightness (0.12f), c.x + r, c.y + r, true);
    g.setGradientFill (body);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (juce::Colours::white.withAlpha (lit ? 0.7f : 0.15f));
    g.fillEllipse (c.x - r * 0.45f, c.y - r * 0.6f, r * 0.6f, r * 0.45f);
}

void drawPrintedLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float h, juce::Justification j, juce::Colour c)
{
    g.setColour (c);
    g.setFont (RigLookAndFeel::font (h, true));
    g.drawFittedText (text, area.toNearestInt(), j, 1, 0.8f);
}

} // namespace onyx::ui
