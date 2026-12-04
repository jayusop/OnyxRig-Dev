// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Controls.h"

namespace onyx::ui
{
using juce::Colour;
using juce::Point;
using juce::Rectangle;
static constexpr float kPi = juce::MathConstants<float>::pi;

//==============================================================================
void RigKnob::bind (juce::RangedAudioParameter* p, int numSteps)
{
    param = p;
    steps = numSteps;
    repaint();
}

namespace
{
/** soft round contact shadow, cheap enough to draw every frame */
void roundShadow (juce::Graphics& g, Point<float> c, float r, float dy, float alpha)
{
    for (int i = 5; i >= 0; --i)
    {
        const float k = 1.0f + 0.07f * (float) i;
        g.setColour (juce::Colours::black.withAlpha (alpha / 6.0f));
        g.fillEllipse (c.x - r * k, c.y - r * k + dy, 2 * r * k, 2 * r * k);
    }
}

/** brightness of a surface facet whose outward normal points at angle a (0 = up), light from upper left */
float facetLight (float a) { return 0.5f + 0.5f * std::cos (a + 0.6f); }

/** machined knurling: ridges catch the light on the side facing it */
void drawKnurl (juce::Graphics& g, Point<float> c, float rOuter, float rInner, int ridges, float rot, Colour base)
{
    for (int i = 0; i < ridges; ++i)
    {
        const float a = rot + 2.0f * kPi * (float) i / (float) ridges;
        const float l = facetLight (a);
        g.setColour (base.withMultipliedBrightness (0.55f + 1.6f * l));
        const float w = std::max (0.8f, rOuter * 0.045f);
        g.drawLine (c.x + rInner * std::sin (a), c.y - rInner * std::cos (a), c.x + rOuter * std::sin (a), c.y - rOuter * std::cos (a), w);
    }
}
} // namespace

void RigKnob::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float d = std::min (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f * (size == Size::Large ? 0.76f : 0.72f);
    const float norm = param ? param->getValue() : 0.0f;
    const float startA = -0.75f * kPi, endA = 0.75f * kPi;
    const float ang = startA + norm * (endA - startA);

    // printed scale: fine ticks, heavier end marks, dots for min / max
    const int ticks = steps > 1 && steps <= 12 ? steps : 11;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = startA + (endA - startA) * (float) i / (float) (ticks - 1);
        const bool major = i == 0 || i == ticks - 1 || (ticks == 11 && i == 5);
        const float r0 = r * 1.13f, r1 = r * (major ? 1.27f : 1.21f);
        g.setColour (param ? col::print.withAlpha (major ? 0.85f : 0.55f) : col::printDim.withAlpha (0.3f));
        g.drawLine (c.x + r0 * std::sin (a), c.y - r0 * std::cos (a), c.x + r1 * std::sin (a), c.y - r1 * std::cos (a), major ? 1.6f : 1.1f);
    }
    // illuminated position indicator ring (thin, like an LED collar)
    if (param)
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, r * 1.06f, r * 1.06f, 0.0f, startA, ang, true);
        g.setColour (col::accent.withAlpha (0.25f));
        g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col::accent.withAlpha (0.85f));
        g.strokePath (arc, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    roundShadow (g, c, r, r * 0.14f, 0.55f);

    // skirt: black ABS, knurled
    juce::ColourGradient skirt (Colour (0xff2e3136), c.x, c.y - r, Colour (0xff060607), c.x, c.y + r, false);
    g.setGradientFill (skirt);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    drawKnurl (g, c, r * 0.985f, r * 0.80f, size == Size::Small ? 36 : 48, ang, Colour (0xff1c1e22));
    g.setColour (juce::Colours::black.withAlpha (0.9f));
    g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.0f);

    // cap
    const float rc = r * 0.76f;
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - rc - 1, c.y - rc + 1, 2 * rc + 2, 2 * rc + 2);
    if (size == Size::Large)
    {
        // brushed aluminium insert
        juce::ColourGradient al (Colour (0xffe3e6ea), c.x - rc * 0.6f, c.y - rc, Colour (0xff6c727b), c.x + rc * 0.5f, c.y + rc, false);
        al.addColour (0.5, Colour (0xffaab0b8));
        g.setGradientFill (al);
        g.fillEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
        for (float k = 0.12f; k < 1.0f; k += 0.06f)
        {
            g.setColour ((((int) (k * 100)) % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.06f));
            g.drawEllipse (c.x - rc * k, c.y - rc * k, 2 * rc * k, 2 * rc * k, 0.8f);
        }
    }
    else
    {
        juce::ColourGradient cap (Colour (0xff43474e), c.x - rc * 0.55f, c.y - rc * 0.8f, Colour (0xff0d0e10), c.x + rc * 0.5f, c.y + rc, true);
        g.setGradientFill (cap);
        g.fillEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
        for (float k = 0.25f; k < 1.0f; k += 0.18f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.035f));
            g.drawEllipse (c.x - rc * k, c.y - rc * k, 2 * rc * k, 2 * rc * k, 0.8f);
        }
    }
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    juce::Path rim;
    rim.addCentredArc (c.x, c.y, rc - 0.5f, rc - 0.5f, 0.0f, -2.2f, 0.9f, true);
    g.strokePath (rim, juce::PathStrokeType (1.0f));

    // indicator: printed line on the cap continuing as a notch in the skirt
    const bool alu = size == Size::Large;
    g.setColour (param ? (alu ? Colour (0xff111214) : Colour (0xfff4f4f2)) : Colour (0xff4a4a4a));
    juce::Path ptr;
    ptr.addRoundedRectangle (-r * 0.04f, -rc * 0.95f, r * 0.08f, rc * 0.55f, r * 0.04f);
    g.fillPath (ptr, juce::AffineTransform::rotation (ang).translated (c));
    g.setColour (param ? Colour (0xfff4f4f2) : Colour (0xff4a4a4a));
    juce::Path notch;
    notch.addRectangle (-r * 0.03f, -r * 0.99f, r * 0.06f, r * 0.2f);
    g.fillPath (notch, juce::AffineTransform::rotation (ang).translated (c));

    // specular highlight
    juce::ColourGradient spec (juce::Colours::white.withAlpha (alu ? 0.45f : 0.16f), c.x - rc * 0.35f, c.y - rc * 0.55f,
                               juce::Colours::white.withAlpha (0.0f), c.x - rc * 0.35f + rc * 0.7f, c.y - rc * 0.55f, true);
    g.setGradientFill (spec);
    g.fillEllipse (c.x - rc * 0.95f, c.y - rc * 0.95f, rc * 1.3f, rc * 1.0f);
}

void RigKnob::setNorm (float v)
{
    if (param == nullptr) return;
    v = juce::jlimit (0.0f, 1.0f, v);
    if (steps > 1) v = std::round (v * (float) (steps - 1)) / (float) (steps - 1);
    if (std::abs (v - param->getValue()) > 1.0e-6f)
    {
        param->setValueNotifyingHost (v);
        if (onEdit) onEdit();
    }
    repaint();
}

void RigKnob::mouseDown (const juce::MouseEvent&)
{
    if (! param) return;
    dragging = true;
    dragStart = param->getValue();
    dragAccum = 0;
    param->beginChangeGesture();
}

void RigKnob::mouseDrag (const juce::MouseEvent& e)
{
    if (! param) return;
    const float sens = e.mods.isShiftDown() ? 1200.0f : 220.0f;
    const float delta = ((float) -e.getDistanceFromDragStartY() + (float) e.getDistanceFromDragStartX() * 0.3f) / sens;
    if (steps > 1)
    {
        // choice knobs: one step per ~14 px
        const float stepPx = steps > 12 ? 9.0f : 14.0f;
        const int st = (int) ((float) (-e.getDistanceFromDragStartY()) / stepPx);
        setNorm (dragStart + (float) st / (float) (steps - 1));
    }
    else
        setNorm (dragStart + delta);
}

void RigKnob::mouseUp (const juce::MouseEvent&)
{
    if (param && dragging) param->endChangeGesture();
    dragging = false;
}

void RigKnob::mouseDoubleClick (const juce::MouseEvent&)
{
    if (! param) return;
    param->beginChangeGesture();
    setNorm (param->getDefaultValue());
    param->endChangeGesture();
}

void RigKnob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (! param) return;
    const float dir = (std::abs (w.deltaY) > 1.0e-6f ? w.deltaY : -w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
    param->beginChangeGesture();
    if (steps > 1) setNorm (param->getValue() + (dir > 0 ? 1.0f : -1.0f) / (float) (steps - 1));
    else           setNorm (param->getValue() + dir * 0.06f);
    param->endChangeGesture();
}

//==============================================================================
void EncoderDial::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float r = std::min (b.getWidth(), b.getHeight()) * 0.43f;
    // panel collar ring
    juce::ColourGradient collar (Colour (0xff3a3d43), c.x, c.y - r * 1.12f, Colour (0xff060607), c.x, c.y + r * 1.12f, false);
    g.setGradientFill (collar);
    g.fillEllipse (c.x - r * 1.12f, c.y - r * 1.12f, r * 2.24f, r * 2.24f);
    g.setColour (juce::Colour (0xff030303));
    g.fillEllipse (c.x - r * 1.04f, c.y - r * 1.04f, r * 2.08f, r * 2.08f);

    roundShadow (g, c, r, r * 0.12f, 0.7f);
    // rubber grip with fine knurl
    juce::ColourGradient body (Colour (0xff2a2d32), c.x, c.y - r, Colour (0xff050506), c.x, c.y + r, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    drawKnurl (g, c, r * 0.99f, r * 0.82f, 72, angle, Colour (0xff181a1d));
    g.setColour (juce::Colours::black);
    g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.2f);

    // machined aluminium top with concentric turning marks
    const float rt = r * 0.8f;
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (c.x - rt - 1.5f, c.y - rt + 1.5f, 2 * rt + 3, 2 * rt + 3);
    juce::ColourGradient top (Colour (0xffd5d9de), c.x - rt * 0.7f, c.y - rt, Colour (0xff5d636b), c.x + rt * 0.6f, c.y + rt, false);
    top.addColour (0.45, Colour (0xff9da3ab));
    g.setGradientFill (top);
    g.fillEllipse (c.x - rt, c.y - rt, 2 * rt, 2 * rt);
    for (float k = 0.06f; k < 1.0f; k += 0.035f)
    {
        g.setColour ((((int) (k * 1000)) % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.05f));
        g.drawEllipse (c.x - rt * k, c.y - rt * k, 2 * rt * k, 2 * rt * k, 0.7f);
    }
    // conical sheen
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.4f), c.x - rt * 0.3f, c.y - rt * 0.5f, juce::Colours::white.withAlpha (0.0f), c.x + rt * 0.3f, c.y + rt * 0.2f, false);
    g.setGradientFill (sheen);
    g.fillEllipse (c.x - rt, c.y - rt, 2 * rt, 2 * rt);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    juce::Path rim;
    rim.addCentredArc (c.x, c.y, rt - 0.5f, rt - 0.5f, 0.0f, -2.3f, 0.8f, true);
    g.strokePath (rim, juce::PathStrokeType (1.0f));
    g.setColour (Colour (0xff2a2d31));
    g.drawEllipse (c.x - rt, c.y - rt, 2 * rt, 2 * rt, 1.0f);

    // finger dimple
    const Point<float> dp (c.x + rt * 0.58f * std::sin (angle), c.y - rt * 0.58f * std::cos (angle));
    const float dr = rt * 0.18f;
    juce::ColourGradient dim (Colour (0xff3e434a), dp.x, dp.y - dr, Colour (0xffeef0f3), dp.x, dp.y + dr, false);
    g.setGradientFill (dim);
    g.fillEllipse (dp.x - dr, dp.y - dr, 2 * dr, 2 * dr);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawEllipse (dp.x - dr, dp.y - dr, 2 * dr, 2 * dr, 0.8f);
}

void EncoderDial::mouseDown (const juce::MouseEvent& e) { lastY = (float) e.position.y; accum = 0; }

void EncoderDial::mouseDrag (const juce::MouseEvent& e)
{
    const float dy = lastY - (float) e.position.y;
    lastY = (float) e.position.y;
    accum += dy;
    angle += dy * 0.02f;
    while (std::abs (accum) >= 14.0f)
    {
        const int s = accum > 0 ? 1 : -1;
        accum -= 14.0f * (float) s;
        if (onStep) onStep (s);
    }
    repaint();
}

void EncoderDial::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    wheelAccum += (std::abs (w.deltaY) > 1.0e-6f ? w.deltaY : -w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
    angle += w.deltaY * 0.6f;
    while (std::abs (wheelAccum) >= 0.12f)
    {
        const int s = wheelAccum > 0 ? 1 : -1;
        wheelAccum -= 0.12f * (float) s;
        if (onStep) onStep (s);
    }
    repaint();
}

//==============================================================================
void PanelButton::paint (juce::Graphics& g)
{
    const auto well = getLocalBounds().toFloat().reduced (1.5f);
    drawRecess (g, well, 7.0f, 2.0f);

    // silicone key: side wall visible below the top face, compresses when pressed
    auto key = well.reduced (3.0f);
    const float travel = pressed ? 1.0f : 3.5f;
    const auto wall = key.withTrimmedTop (pressed ? 2.0f : 0.0f);
    juce::ColourGradient side (Colour (0xff1a1c1f), 0, wall.getY(), Colour (0xff050506), 0, wall.getBottom(), false);
    g.setGradientFill (side);
    g.fillRoundedRectangle (wall, 6.0f);
    auto face = wall.withTrimmedBottom (travel);
    juce::ColourGradient top (pressed ? Colour (0xff26282c) : Colour (0xff3d4046), 0, face.getY(),
                              pressed ? Colour (0xff151618) : Colour (0xff1d1f23), 0, face.getBottom(), false);
    top.addColour (0.18, pressed ? Colour (0xff222428) : Colour (0xff33363b));
    g.setGradientFill (top);
    g.fillRoundedRectangle (face, 5.5f);
    drawGrain (g, face, 0.25f, 5.5f);
    g.setColour (juce::Colours::white.withAlpha (pressed ? 0.05f : 0.16f));
    g.drawLine (face.getX() + 5, face.getY() + 0.7f, face.getRight() - 5, face.getY() + 0.7f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (face.reduced (0.3f), 5.5f, 0.8f);

    auto textArea = face;
    if (! ledColour.isTransparent())
    {
        const bool lit = ledState ? ledState() : false;
        const auto ledArea = textArea.removeFromTop (face.getHeight() * 0.38f);
        // light-pipe window in the key
        const auto pipe = Rectangle<float> (ledArea.getCentreX() - 7.0f, ledArea.getBottom() - 6.0f, 14.0f, 4.0f);
        if (lit)
        {
            juce::ColourGradient glow (ledColour.withAlpha (0.5f), pipe.getCentreX(), pipe.getCentreY(), ledColour.withAlpha (0.0f), pipe.getCentreX() + 16, pipe.getCentreY(), true);
            g.setGradientFill (glow);
            g.fillEllipse (pipe.expanded (14, 8));
        }
        g.setColour (juce::Colour (0xff020202));
        g.fillRoundedRectangle (pipe.expanded (1.2f), 2.5f);
        g.setColour (lit ? juce::Colours::white.interpolatedWith (ledColour, 0.45f) : ledColour.withMultipliedBrightness (0.2f));
        g.fillRoundedRectangle (pipe, 2.0f);
        g.setColour (juce::Colours::white.withAlpha (lit ? 0.6f : 0.12f));
        g.fillRect (pipe.getX() + 2, pipe.getY() + 0.6f, pipe.getWidth() - 4, 1.0f);
    }
    // pad-printed legend
    const auto font = RigLookAndFeel::font (std::min (12.5f, face.getHeight() * 0.34f), true);
    g.setFont (font);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawFittedText (text, textArea.reduced (3, 0).translated (0, 1).toNearestInt(), juce::Justification::centred, 2, 0.75f);
    g.setColour (Colour (0xffdfe2e6).withAlpha (pressed ? 0.75f : 1.0f));
    g.drawFittedText (text, textArea.reduced (3, 0).toNearestInt(), juce::Justification::centred, 2, 0.75f);
}

//==============================================================================
void FootSwitch::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float w = b.getWidth();
    // scribble strip in a moulded bezel
    auto strip = Rectangle<float> (5, 1, w - 10, 23);
    juce::ColourGradient bez (Colour (0xff2c2f34), 0, strip.getY() - 3, Colour (0xff08090a), 0, strip.getBottom() + 3, false);
    g.setGradientFill (bez);
    g.fillRoundedRectangle (strip.expanded (3.0f), 5.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine (strip.getX(), strip.getY() - 2.4f, strip.getRight(), strip.getY() - 2.4f, 0.8f);
    g.setColour (Colour (0xff000000));
    g.fillRoundedRectangle (strip.expanded (0.8f), 3.5f);
    juce::ColourGradient stripLit (col::lcdGlow, strip.getCentreX(), strip.getCentreY(), col::lcdBg, strip.getX(), strip.getY(), true);
    g.setGradientFill (stripLit);
    g.fillRoundedRectangle (strip, 3.0f);
    if (caption)
    {
        const auto captionText = caption();
        const auto captionArea = strip.reduced (4, 1);
        g.setFont (RigLookAndFeel::mono (11.5f, true));
        g.setColour (col::lcdText.withAlpha (0.14f));
        for (auto d : { juce::Point<float> (1, 0), { -1, 0 }, { 0, 1 }, { 0, -1 } })
            g.drawFittedText (captionText, captionArea.translated (d.x, d.y).toNearestInt(), juce::Justification::centred, 1, 0.6f);
        g.setColour (col::lcdText);
        g.drawFittedText (captionText, captionArea.toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }
    // glass reflection on the strip
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillRoundedRectangle (strip.withHeight (strip.getHeight() * 0.45f), 3.0f);

    // LED
    const int mode = ledMode ? ledMode() : 0;
    const bool lit = mode == 1 || (mode == 2 && (blinkPhase / 6) % 2 == 0);
    drawLed (g, { w * 0.5f, 41.0f }, 4.2f, ledColour ? ledColour() : col::accent, lit);

    const Point<float> base (w * 0.5f, 98.0f);
    const float r = std::min (w * 0.36f, 36.0f);

    // mounting washer on the deck
    roundShadow (g, base, r * 1.42f, 3.0f, 0.6f);
    juce::ColourGradient washer (Colour (0xff4b4f56), base.x, base.y - r * 1.4f, Colour (0xff0c0d0f), base.x, base.y + r * 1.4f, false);
    g.setGradientFill (washer);
    g.fillEllipse (base.x - r * 1.4f, base.y - r * 1.4f, r * 2.8f, r * 2.8f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawEllipse (base.x - r * 1.4f, base.y - r * 1.4f, r * 2.8f, r * 2.8f, 1.0f);

    // hex nut: each facet lit according to its orientation
    const float rn = r * 1.2f;
    for (int i = 0; i < 6; ++i)
    {
        const float a0 = kPi / 6.0f + (float) i * kPi / 3.0f, a1 = a0 + kPi / 3.0f;
        juce::Path facet;
        facet.addTriangle (base.x, base.y, base.x + rn * std::cos (a0), base.y + rn * std::sin (a0), base.x + rn * std::cos (a1), base.y + rn * std::sin (a1));
        const float mid = (a0 + a1) * 0.5f;                     // outward normal, screen angle
        const float l = 0.5f + 0.5f * std::cos (mid + kPi * 0.5f + 0.6f + kPi);   // lit from the upper left
        g.setColour (Colour (0xff1f2226).interpolatedWith (Colour (0xffd9dde2), juce::jlimit (0.0f, 1.0f, l)));
        g.fillPath (facet);
    }
    {
        juce::Path hex;
        for (int i = 0; i < 6; ++i)
        {
            const float a = kPi / 6.0f + (float) i * kPi / 3.0f;
            const Point<float> p (base.x + rn * std::cos (a), base.y + rn * std::sin (a));
            if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
        }
        hex.closeSubPath();
        g.setColour (Colour (0xff0a0b0c));
        g.strokePath (hex, juce::PathStrokeType (1.0f));
    }
    // threaded bushing
    juce::ColourGradient bush (Colour (0xff2b2e33), base.x, base.y - r, Colour (0xff050506), base.x, base.y + r, false);
    g.setGradientFill (bush);
    g.fillEllipse (base.x - r * 0.98f, base.y - r * 0.98f, r * 1.96f, r * 1.96f);
    for (float k = 0.86f; k < 0.98f; k += 0.04f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawEllipse (base.x - r * k, base.y - r * k, 2 * r * k, 2 * r * k, 0.6f);
    }

    // chrome dome cap (moves down when stomped)
    const float press = pressed ? 1.0f : 0.0f;
    const Point<float> c (base.x, base.y + 2.0f * press);
    const float rc = r * (0.82f - 0.02f * press);
    roundShadow (g, c, rc, 2.5f - press, 0.7f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path dome;
        dome.addEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
        g.reduceClipRegion (dome);
        // environment reflection: sky, horizon, floor
        juce::ColourGradient env (Colour (0xfff7f9fb), 0, c.y - rc, Colour (0xff9aa1a9), 0, c.y + rc, false);
        env.addColour (0.30, Colour (0xffc9ced4));
        env.addColour (0.48, Colour (0xff2c3036));
        env.addColour (0.56, Colour (0xff575d65));
        env.addColour (0.80, Colour (0xffb8bec6));
        g.setGradientFill (env);
        g.fillRect (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
        // spherical falloff towards the rim
        juce::ColourGradient fall (juce::Colours::transparentBlack, c.x, c.y, juce::Colours::black.withAlpha (0.55f), c.x + rc, c.y, true);
        fall.addColour (0.7, juce::Colours::transparentBlack);
        g.setGradientFill (fall);
        g.fillRect (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
        // window highlight
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.fillEllipse (c.x - rc * 0.5f, c.y - rc * 0.72f, rc * 0.62f, rc * 0.26f);
        g.setColour (juce::Colours::white.withAlpha (pressed ? 0.0f : 0.25f));
        g.fillEllipse (c.x + rc * 0.15f, c.y + rc * 0.45f, rc * 0.4f, rc * 0.14f);
        if (pressed)
        {
            g.setColour (juce::Colours::black.withAlpha (0.2f));
            g.fillRect (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
        }
    }
    g.setColour (Colour (0xff1a1c1f));
    g.drawEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc, 1.2f);

    drawPrintedLabel (g, text, { 0, b.getHeight() - 26.0f, w, 22.0f }, 14.0f);
}

void FootSwitch::mouseDown (const juce::MouseEvent&)
{
    pressed = true;
    repaint();
    if (onPress) onPress();
}

//==============================================================================
Rectangle<float> ExpressionPedal::toeArea() const    { return { 18.0f, 8.0f, (float) getWidth() - 36.0f, 40.0f }; }
Rectangle<float> ExpressionPedal::treadleArea() const { return { 14.0f, 54.0f, (float) getWidth() - 28.0f, (float) getHeight() - 96.0f }; }

void ExpressionPedal::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float v = getValue ? getValue() : 0.0f;
    // die-cast housing
    const auto housing = b.reduced (4);
    {
        juce::Path p; p.addRoundedRectangle (housing, 14.0f);
        drawSoftShadow (g, p, 8, { 0, 5 }, 0.9f);
    }
    juce::ColourGradient hg (Colour (0xff2b2e33), 0, housing.getY(), Colour (0xff0a0b0c), 0, housing.getBottom(), false);
    g.setGradientFill (hg);
    g.fillRoundedRectangle (housing, 14.0f);
    drawGrain (g, housing, 0.45f, 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawLine (housing.getX() + 12, housing.getY() + 0.7f, housing.getRight() - 12, housing.getY() + 0.7f, 1.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (housing.reduced (0.5f), 14.0f, 1.0f);

    // toe switch pad
    const bool toe = toeState ? toeState() : false;
    const auto ta = toeArea();
    drawRecess (g, ta.reduced (2), 6.0f, 2.0f);
    drawLed (g, { ta.getX() + 14, ta.getCentreY() }, 3.6f, Colour (0xff7dff4a), toe);
    drawPrintedLabel (g, "TOE: WAH", ta.withTrimmedLeft (28), 11.0f, juce::Justification::centredLeft, col::print);

    // treadle cavity
    auto tr = treadleArea();
    drawRecess (g, tr.expanded (4, 2), 8.0f, 4.0f);

    // treadle in perspective: the toe end rises / narrows as it is lifted
    const float tilt = v;                       // 0 heel down .. 1 toe down
    const float topInset = 10.0f * (1.0f - tilt), lift = 26.0f * (1.0f - tilt);
    juce::Path pedal;
    pedal.startNewSubPath (tr.getX() + topInset, tr.getY() + lift);
    pedal.lineTo (tr.getRight() - topInset, tr.getY() + lift);
    pedal.lineTo (tr.getRight(), tr.getBottom());
    pedal.lineTo (tr.getX(), tr.getBottom());
    pedal.closeSubPath();
    drawSoftShadow (g, pedal, 6, { 0.0f, 4.0f + 6.0f * (1.0f - tilt) }, 0.9f);
    // cast aluminium frame
    juce::ColourGradient metal (Colour (0xff9aa0a8).withMultipliedBrightness (0.85f + 0.3f * (1.0f - tilt)), 0, tr.getY(),
                                Colour (0xff3b4047), 0, tr.getBottom(), false);
    g.setGradientFill (metal);
    g.fillPath (pedal);
    // rubber tread pad
    juce::Path pad (pedal);
    pad.applyTransform (juce::AffineTransform::scale (0.86f, 0.9f, tr.getCentreX(), tr.getBottom() - 6));
    juce::ColourGradient rubber (Colour (0xff2b2e33).withMultipliedBrightness (0.9f + 0.4f * (1.0f - tilt)), 0, tr.getY(), Colour (0xff0b0c0d), 0, tr.getBottom(), false);
    g.setGradientFill (rubber);
    g.fillPath (pad);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (pad);
        for (float y = tr.getY() + lift + 8; y < tr.getBottom() - 6; y += 8.0f)
        {
            g.setColour (Colour (0xff050506));
            g.fillRect (tr.getX(), y, tr.getWidth(), 3.0f);
            g.setColour (juce::Colours::white.withAlpha (0.09f));
            g.fillRect (tr.getX(), y + 3.0f, tr.getWidth(), 1.0f);
        }
        drawGrain (g, tr, 0.3f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawLine (tr.getX() + topInset + 2, tr.getY() + lift + 0.7f, tr.getRight() - topInset - 2, tr.getY() + lift + 0.7f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.strokePath (pedal, juce::PathStrokeType (1.0f));
    // heel hinge
    auto hinge = Rectangle<float> (tr.getX() + 6, tr.getBottom() - 4, tr.getWidth() - 12, 9);
    juce::ColourGradient hz (Colour (0xffd0d4d9), 0, hinge.getY(), Colour (0xff2a2d31), 0, hinge.getBottom(), false);
    g.setGradientFill (hz);
    g.fillRoundedRectangle (hinge, 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (hinge, 4.0f, 0.8f);

    // position bar in a smoked window
    const auto bar = Rectangle<float> (b.getRight() - 13, tr.getY() + 6, 4, tr.getHeight() - 12);
    drawRecess (g, bar.expanded (1.5f), 2.0f, 1.0f);
    const auto litBar = bar.withTop (bar.getBottom() - bar.getHeight() * v);
    g.setColour (col::accent.withAlpha (0.3f));
    g.fillRect (litBar.expanded (2, 0));
    g.setColour (col::accent);
    g.fillRect (litBar);
    drawPrintedLabel (g, targetLabel ? targetLabel() : juce::String ("EXP"), { 0, b.getBottom() - 36, b.getWidth(), 22 }, 12.5f);
    for (auto p : { Point<float> (16, b.getBottom() - 16), Point<float> (b.getRight() - 16, b.getBottom() - 16) })
        drawScrew (g, p, 4.0f);
}

void ExpressionPedal::mouseDown (const juce::MouseEvent& e)
{
    if (toeArea().contains (e.position)) { if (onToe) onToe(); repaint(); return; }
    draggingPedal = true;
    dragStartValue = getValue ? getValue() : 0.0f;
    if (onGestureStart) onGestureStart();
}

void ExpressionPedal::mouseDrag (const juce::MouseEvent& e)
{
    if (! draggingPedal || ! setValue) return;
    setValue (juce::jlimit (0.0f, 1.0f, dragStartValue - (float) e.getDistanceFromDragStartY() / (treadleArea().getHeight() * 0.8f)));
    repaint();
}

void ExpressionPedal::mouseUp (const juce::MouseEvent&)
{
    if (draggingPedal && onGestureEnd) onGestureEnd();
    draggingPedal = false;
}

void ExpressionPedal::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (setValue && getValue) setValue (juce::jlimit (0.0f, 1.0f, getValue() + w.deltaY * 0.08f));
    repaint();
}

//==============================================================================
void LedMeter::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float lvl = level ? level() : 0.0f;
    const float db = juce::Decibels::gainToDecibels (lvl, -60.0f);
    const int n = 12;
    const float segH = b.getHeight() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float th = -48.0f + 48.0f * (float) i / (float) (n - 1);
        const bool lit = db >= th;
        const Colour c = i >= n - 1 ? Colour (0xffff3b30) : (i >= n - 3 ? Colour (0xffffc23d) : Colour (0xff4cd964));
        auto seg = Rectangle<float> (b.getX() + 0.5f, b.getBottom() - (float) (i + 1) * segH + 1.0f, b.getWidth() - 1.0f, segH - 2.0f);
        if (lit)
        {
            g.setColour (c.withAlpha (0.35f));
            g.fillRoundedRectangle (seg.expanded (1.0f), 1.5f);
            juce::ColourGradient body (juce::Colours::white.interpolatedWith (c, 0.55f), seg.getCentreX(), seg.getY(), c, seg.getCentreX(), seg.getBottom(), false);
            g.setGradientFill (body);
        }
        else
            g.setColour (c.withMultipliedBrightness (0.16f).withMultipliedSaturation (0.6f));
        g.fillRoundedRectangle (seg, 1.0f);
    }
    // smoked window glass
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRect (b.withWidth (b.getWidth() * 0.4f));
}

} // namespace onyx::ui
