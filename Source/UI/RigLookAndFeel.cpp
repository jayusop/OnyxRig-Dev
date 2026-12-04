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
namespace
{
const juce::Image& grainTile()
{
    static const juce::Image img = []
    {
        juce::Image im (juce::Image::ARGB, 192, 192, true);
        juce::Random rng (1234);
        juce::Image::BitmapData px (im, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < im.getHeight(); ++y)
            for (int x = 0; x < im.getWidth(); ++x)
            {
                // fine grain + a few brighter flecks, like textured powder coat
                // soft gaussian-ish grain with the odd metallic fleck
                const float n = (rng.nextFloat() + rng.nextFloat() + rng.nextFloat()) / 3.0f - 0.5f;
                const bool fleck = rng.nextFloat() > 0.994f;
                const juce::uint8 v = (juce::uint8) (fleck || n > 0.0f ? 255 : 0);
                const juce::uint8 a = (juce::uint8) (fleck ? 70 : juce::jmin (255, (int) (std::abs (n) * 2.0f * 70.0f)));
                px.setPixelColour (x, y, juce::Colour (v, v, v, a));
            }
        return im;
    }();
    return img;
}
} // namespace

void drawGrain (juce::Graphics& g, juce::Rectangle<float> area, float alpha, float corner)
{
    juce::Graphics::ScopedSaveState ss (g);
    g.setTiledImageFill (grainTile(), 0, 0, alpha);
    if (corner > 0.0f) g.fillRoundedRectangle (area, corner);
    else g.fillRect (area);
}

void drawSoftShadow (juce::Graphics& g, const juce::Path& shape, float radius, juce::Point<float> offset, float alpha)
{
    juce::DropShadow (juce::Colours::black.withAlpha (alpha), juce::jmax (1, juce::roundToInt (radius)),
                      offset.roundToInt()).drawForPath (g, shape);
}

void drawRecess (juce::Graphics& g, juce::Rectangle<float> r, float corner, float depth)
{
    // lit lower lip (the panel edge facing the light) and the opening itself
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillRoundedRectangle (r.translated (0, 1.0f).expanded (0.5f), corner + 0.5f);
    g.setColour (juce::Colour (0xff060607));
    g.fillRoundedRectangle (r, corner);
    // shadow cast by the upper wall
    juce::Graphics::ScopedSaveState ss (g);
    juce::Path hole;
    hole.addRoundedRectangle (r, corner);
    g.reduceClipRegion (hole);
    juce::ColourGradient wall (juce::Colours::black.withAlpha (0.85f), 0, r.getY(), juce::Colours::transparentBlack, 0, r.getY() + depth * 2.5f, false);
    g.setGradientFill (wall);
    g.fillRect (r.withHeight (depth * 2.5f));
}

void drawSectionFrame (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, float corner)
{
    const auto f = RigLookAndFeel::font (10.5f, true);
    const float tw = title.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (f, title) + 14.0f;
    const float cx = r.getCentreX();
    juce::Path p;
    p.startNewSubPath (cx - tw * 0.5f, r.getY());
    p.lineTo (r.getX() + corner, r.getY());
    p.quadraticTo (r.getX(), r.getY(), r.getX(), r.getY() + corner);
    p.lineTo (r.getX(), r.getBottom() - corner);
    p.quadraticTo (r.getX(), r.getBottom(), r.getX() + corner, r.getBottom());
    p.lineTo (r.getRight() - corner, r.getBottom());
    p.quadraticTo (r.getRight(), r.getBottom(), r.getRight(), r.getBottom() - corner);
    p.lineTo (r.getRight(), r.getY() + corner);
    p.quadraticTo (r.getRight(), r.getY(), r.getRight() - corner, r.getY());
    p.lineTo (cx + tw * 0.5f, r.getY());
    g.setColour (col::printDim.withAlpha (0.55f));
    g.strokePath (p, juce::PathStrokeType (1.0f));
    if (title.isNotEmpty())
        drawPrintedLabel (g, title, { cx - tw * 0.5f, r.getY() - 7.0f, tw, 14.0f }, 10.5f, juce::Justification::centred, col::printDim);
}

void drawScrew (juce::Graphics& g, juce::Point<float> c, float r)
{
    // countersink in the panel
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - r * 1.25f, c.y - r * 1.15f, r * 2.5f, r * 2.5f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawEllipse (c.x - r * 1.25f, c.y - r * 1.25f, r * 2.5f, r * 2.5f, 0.8f);
    // button head, black oxide steel
    juce::ColourGradient head (juce::Colour (0xff6b7078), c.x - r * 0.6f, c.y - r * 0.8f, juce::Colour (0xff141518), c.x + r * 0.7f, c.y + r, true);
    head.addColour (0.45, juce::Colour (0xff34373c));
    g.setGradientFill (head);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (juce::Colour (0xff08090a));
    g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 0.7f);
    // hex socket
    juce::Path hex;
    for (int i = 0; i < 6; ++i)
    {
        const float a = 0.3f + (float) i * juce::MathConstants<float>::pi / 3.0f;
        const juce::Point<float> p (c.x + r * 0.46f * std::cos (a), c.y + r * 0.46f * std::sin (a));
        if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
    }
    hex.closeSubPath();
    g.setColour (juce::Colour (0xff050506));
    g.fillPath (hex);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.strokePath (hex, juce::PathStrokeType (0.6f), juce::AffineTransform::translation (0, 0.6f));
    // specular glint
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.fillEllipse (c.x - r * 0.62f, c.y - r * 0.72f, r * 0.5f, r * 0.26f);
}

void drawLed (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, bool lit)
{
    if (lit)
    {
        // light spilling onto the panel
        juce::ColourGradient glow (colour.withAlpha (0.45f), c.x, c.y, colour.withAlpha (0.0f), c.x + r * 4.0f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (c.x - r * 4.0f, c.y - r * 4.0f, r * 8.0f, r * 8.0f);
    }
    // black bezel ring
    juce::ColourGradient bezel (juce::Colour (0xff2a2c30), c.x, c.y - r * 1.5f, juce::Colour (0xff030303), c.x, c.y + r * 1.5f, false);
    g.setGradientFill (bezel);
    g.fillEllipse (c.x - r * 1.45f, c.y - r * 1.45f, r * 2.9f, r * 2.9f);
    g.setColour (juce::Colour (0xff020202));
    g.fillEllipse (c.x - r * 1.08f, c.y - r * 1.08f, r * 2.16f, r * 2.16f);
    // diffused lens
    if (lit)
    {
        juce::ColourGradient body (juce::Colours::white.interpolatedWith (colour, 0.35f), c.x, c.y,
                                   colour.withMultipliedBrightness (0.85f), c.x + r, c.y + r * 0.3f, true);
        g.setGradientFill (body);
    }
    else
    {
        juce::ColourGradient body (colour.withMultipliedBrightness (0.32f).withMultipliedSaturation (0.7f), c.x - r * 0.2f, c.y - r * 0.3f,
                                   colour.withMultipliedBrightness (0.08f), c.x + r, c.y + r, true);
        g.setGradientFill (body);
    }
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    // dome reflection
    g.setColour (juce::Colours::white.withAlpha (lit ? 0.75f : 0.22f));
    g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.72f, r * 0.62f, r * 0.38f);
}

void drawPrintedLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float h, juce::Justification j, juce::Colour c)
{
    // silk-screen ink sits slightly proud of the paint: a faint dark edge under the glyphs
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.setFont (RigLookAndFeel::font (h, true));
    g.drawFittedText (text, area.translated (0, 0.8f).toNearestInt(), j, 1, 0.8f);
    g.setColour (c);
    g.setFont (RigLookAndFeel::font (h, true));
    g.drawFittedText (text, area.toNearestInt(), j, 1, 0.8f);
}

} // namespace onyx::ui
