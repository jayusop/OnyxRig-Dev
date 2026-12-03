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

void RigKnob::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float d = std::min (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f * (size == Size::Large ? 0.78f : 0.74f);
    const float norm = param ? param->getValue() : 0.0f;
    const float startA = -0.75f * kPi, endA = 0.75f * kPi;
    const float ang = startA + norm * (endA - startA);

    // printed scale
    const int ticks = steps > 1 && steps <= 12 ? steps : 11;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = startA + (endA - startA) * (float) i / (float) (ticks - 1);
        const float r0 = r * 1.12f, r1 = r * ((i == 0 || i == ticks - 1) ? 1.26f : 1.2f);
        g.setColour (param ? col::printDim : col::printDim.withAlpha (0.3f));
        g.drawLine (c.x + r0 * std::sin (a), c.y - r0 * std::cos (a), c.x + r1 * std::sin (a), c.y - r1 * std::cos (a), 1.3f);
    }
    // value arc (subtle)
    if (param)
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, r * 1.05f, r * 1.05f, 0.0f, startA, ang, true);
        g.setColour (col::accent.withAlpha (0.55f));
        g.strokePath (arc, juce::PathStrokeType (1.6f));
    }

    // drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - r + 2, c.y - r + 4, 2 * r, 2 * r);

    // knurled skirt
    juce::ColourGradient skirt (Colour (0xff3a3d42), c.x, c.y - r, Colour (0xff0b0b0c), c.x, c.y + r, false);
    g.setGradientFill (skirt);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (Colour (0xff050506));
    const int ridges = size == Size::Small ? 28 : 40;
    for (int i = 0; i < ridges; ++i)
    {
        const float a = ang + 2.0f * kPi * (float) i / (float) ridges;
        g.drawLine (c.x + r * 0.84f * std::sin (a), c.y - r * 0.84f * std::cos (a), c.x + r * 0.99f * std::sin (a), c.y - r * 0.99f * std::cos (a), 1.0f);
    }
    // cap
    const float rc = r * 0.78f;
    juce::ColourGradient cap (Colour (0xff4a4e55), c.x - rc * 0.5f, c.y - rc, Colour (0xff111214), c.x + rc * 0.4f, c.y + rc, true);
    g.setGradientFill (cap);
    g.fillEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawEllipse (c.x - rc, c.y - rc, 2 * rc, 2 * rc, 1.0f);
    // pointer
    g.setColour (param ? Colour (0xfff2f2f2) : Colour (0xff4a4a4a));
    juce::Path ptr;
    ptr.addRoundedRectangle (-r * 0.045f, -r * 0.95f, r * 0.09f, r * 0.5f, r * 0.04f);
    g.fillPath (ptr, juce::AffineTransform::rotation (ang).translated (c));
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
    const float r = std::min (b.getWidth(), b.getHeight()) * 0.44f;
    // collar
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - r * 1.08f + 2, c.y - r * 1.08f + 5, r * 2.16f, r * 2.16f);
    juce::ColourGradient collar (Colour (0xff2c2f34), c.x, c.y - r * 1.1f, Colour (0xff08090a), c.x, c.y + r * 1.1f, false);
    g.setGradientFill (collar);
    g.fillEllipse (c.x - r * 1.1f, c.y - r * 1.1f, r * 2.2f, r * 2.2f);
    // rubber grip
    juce::ColourGradient body (Colour (0xff35383d), c.x - r * 0.4f, c.y - r, Colour (0xff0e0f11), c.x + r * 0.5f, c.y + r, true);
    g.setGradientFill (body);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (Colour (0xff060607));
    for (int i = 0; i < 60; ++i)
    {
        const float a = angle + 2.0f * kPi * (float) i / 60.0f;
        g.drawLine (c.x + r * 0.88f * std::sin (a), c.y - r * 0.88f * std::cos (a), c.x + r * 0.995f * std::sin (a), c.y - r * 0.995f * std::cos (a), 1.4f);
    }
    // top
    const float rt = r * 0.84f;
    juce::ColourGradient top (Colour (0xff3d4148), c.x - rt * 0.6f, c.y - rt, Colour (0xff141518), c.x + rt * 0.6f, c.y + rt, false);
    g.setGradientFill (top);
    g.fillEllipse (c.x - rt, c.y - rt, 2 * rt, 2 * rt);
    // finger dimple
    const Point<float> dp (c.x + rt * 0.55f * std::sin (angle), c.y - rt * 0.55f * std::cos (angle));
    const float dr = rt * 0.2f;
    juce::ColourGradient dim (Colour (0xff060607), dp.x - dr * 0.4f, dp.y - dr * 0.4f, Colour (0xff3a3d42), dp.x + dr, dp.y + dr, true);
    g.setGradientFill (dim);
    g.fillEllipse (dp.x - dr, dp.y - dr, 2 * dr, 2 * dr);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawEllipse (c.x - rt, c.y - rt, 2 * rt, 2 * rt, 1.0f);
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
    auto b = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (b.translated (0, 3), 6.0f);
    if (pressed) b = b.translated (0, 1.5f);
    juce::ColourGradient body (pressed ? Colour (0xff1a1c1f) : Colour (0xff34373c), b.getX(), b.getY(),
                               pressed ? Colour (0xff0c0d0e) : Colour (0xff15161a), b.getX(), b.getBottom(), false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (pressed ? 0.03f : 0.09f));
    g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.0f);

    auto textArea = b;
    if (! ledColour.isTransparent())
    {
        const bool lit = ledState ? ledState() : false;
        const auto ledArea = textArea.removeFromTop (b.getHeight() * 0.36f);
        drawLed (g, { ledArea.getCentreX(), ledArea.getBottom() - 3.0f }, 3.2f, ledColour, lit);
    }
    g.setColour (Colour (0xffe6e8eb));
    g.setFont (RigLookAndFeel::font (std::min (13.0f, b.getHeight() * 0.36f), true));
    g.drawFittedText (text, textArea.reduced (3, 0).toNearestInt(), juce::Justification::centred, 2, 0.75f);
}

//==============================================================================
void FootSwitch::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float w = b.getWidth();
    // scribble strip
    auto strip = Rectangle<float> (4, 0, w - 8, 24);
    g.setColour (Colour (0xff000000));
    g.fillRoundedRectangle (strip.expanded (1.5f), 4.0f);
    juce::ColourGradient stripLit (col::lcdGlow, strip.getCentreX(), strip.getCentreY(), col::lcdBg, strip.getX(), strip.getY(), true);
    g.setGradientFill (stripLit);
    g.fillRoundedRectangle (strip, 3.5f);
    g.setColour (col::lcdAccent.withAlpha (0.18f));
    g.drawRoundedRectangle (strip.reduced (0.5f), 3.5f, 1.0f);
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
    // LED
    const int mode = ledMode ? ledMode() : 0;
    const bool lit = mode == 1 || (mode == 2 && (blinkPhase / 6) % 2 == 0);
    drawLed (g, { w * 0.5f, 40.0f }, 5.0f, ledColour ? ledColour() : col::accent, lit);

    // switch: hex nut + chrome cap
    const Point<float> c (w * 0.5f, 98.0f + (pressed ? 1.5f : 0.0f));
    const float r = std::min (w * 0.36f, 36.0f);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (c.x - r * 1.25f + 2, c.y - r * 1.25f + 6, r * 2.5f, r * 2.5f);
    juce::Path hex;
    for (int i = 0; i < 6; ++i)
    {
        const float a = kPi / 6.0f + (float) i * kPi / 3.0f;
        const Point<float> p (c.x + r * 1.18f * std::cos (a), c.y + r * 1.18f * std::sin (a));
        if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
    }
    hex.closeSubPath();
    juce::ColourGradient nut (Colour (0xff8d939b), c.x - r, c.y - r, Colour (0xff2a2d31), c.x + r, c.y + r, false);
    g.setGradientFill (nut);
    g.fillPath (hex);
    g.setColour (Colour (0xff111214));
    g.strokePath (hex, juce::PathStrokeType (1.0f));
    juce::ColourGradient chrome (Colour (0xffeef1f4), c.x - r * 0.5f, c.y - r * 0.8f, Colour (0xff3c4046), c.x + r * 0.6f, c.y + r, true);
    chrome.addColour (0.55, Colour (0xff9aa0a8));
    g.setGradientFill (chrome);
    g.fillEllipse (c.x - r * 0.86f, c.y - r * 0.86f, r * 1.72f, r * 1.72f);
    g.setColour (Colour (0xff2a2d31));
    g.drawEllipse (c.x - r * 0.86f, c.y - r * 0.86f, r * 1.72f, r * 1.72f, 1.2f);
    for (float k : { 0.62f, 0.4f })
    {
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawEllipse (c.x - r * k, c.y - r * k, r * 2 * k, r * 2 * k, 1.0f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.fillEllipse (c.x - r * 0.45f, c.y - r * 0.62f, r * 0.5f, r * 0.22f);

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
    // housing
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (b.reduced (4).translated (0, 5), 12.0f);
    juce::ColourGradient housing (Colour (0xff26282c), 0, 0, Colour (0xff0b0c0d), 0, b.getHeight(), false);
    g.setGradientFill (housing);
    g.fillRoundedRectangle (b.reduced (4), 12.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (b.reduced (4.5f), 12.0f, 1.0f);

    // toe switch indicator
    const bool toe = toeState ? toeState() : false;
    const auto ta = toeArea();
    drawLed (g, { ta.getX() + 12, ta.getCentreY() }, 4.5f, Colour (0xff7dff4a), toe);
    drawPrintedLabel (g, "TOE: WAH", ta.withTrimmedLeft (24), 11.0f, juce::Justification::centredLeft, col::printDim);

    // treadle in perspective: the toe end rises / narrows with the position
    auto tr = treadleArea();
    const float tilt = v;                       // 0 heel down .. 1 toe down
    const float topInset = 10.0f * (1.0f - tilt), lift = 26.0f * (1.0f - tilt);
    juce::Path pedal;
    pedal.startNewSubPath (tr.getX() + topInset, tr.getY() + lift);
    pedal.lineTo (tr.getRight() - topInset, tr.getY() + lift);
    pedal.lineTo (tr.getRight(), tr.getBottom());
    pedal.lineTo (tr.getX(), tr.getBottom());
    pedal.closeSubPath();
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillPath (pedal, juce::AffineTransform::translation (0, 6));
    juce::ColourGradient face (Colour (0xff3a3d42).withMultipliedBrightness (0.8f + 0.4f * (1.0f - tilt)), 0, tr.getY(),
                               Colour (0xff101113), 0, tr.getBottom(), false);
    g.setGradientFill (face);
    g.fillPath (pedal);
    // rubber grip ribs
    g.saveState();
    g.reduceClipRegion (pedal);
    for (float y = tr.getY() + lift + 10; y < tr.getBottom() - 8; y += 9.0f)
    {
        g.setColour (Colour (0xff070708));
        g.fillRect (tr.getX() + 14, y, tr.getWidth() - 28, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRect (tr.getX() + 14, y + 4, tr.getWidth() - 28, 1.0f);
    }
    g.restoreState();
    g.setColour (juce::Colours::white.withAlpha (0.1f));
    g.strokePath (pedal, juce::PathStrokeType (1.0f));

    // position bar + label
    const auto bar = Rectangle<float> (b.getRight() - 12, tr.getY() + 6, 3, tr.getHeight() - 12);
    g.setColour (Colour (0xff050506));
    g.fillRect (bar);
    g.setColour (col::accent);
    g.fillRect (bar.withTop (bar.getBottom() - bar.getHeight() * v));
    drawPrintedLabel (g, targetLabel ? targetLabel() : juce::String ("EXP"), { 0, b.getBottom() - 36, b.getWidth(), 22 }, 12.5f);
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
        auto seg = Rectangle<float> (b.getX(), b.getBottom() - (float) (i + 1) * segH + 1.0f, b.getWidth(), segH - 2.0f);
        g.setColour (lit ? c : c.withMultipliedBrightness (0.15f));
        g.fillRoundedRectangle (seg, 1.0f);
    }
}

} // namespace onyx::ui
