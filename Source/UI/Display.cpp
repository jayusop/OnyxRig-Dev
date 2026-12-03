// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Display.h"
#include "../PluginProcessor.h"

namespace onyx::ui
{
using juce::Colour;
using juce::Rectangle;

namespace
{
// Backlit-LCD text: a soft halo of the text colour around the glyphs, then the glyphs.
template <typename Draw>
void glow (juce::Graphics& g, Colour c, float radius, Draw&& draw)
{
    static constexpr float d[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { .7f, .7f }, { -.7f, .7f }, { .7f, -.7f }, { -.7f, -.7f } };
    g.setColour (c.withMultipliedAlpha (0.11f));
    for (auto& o : d) draw (o[0] * radius, o[1] * radius);
    g.setColour (c);
    draw (0.0f, 0.0f);
}

void glowText (juce::Graphics& g, const juce::String& text, Rectangle<float> r, juce::Justification j, Colour c, float radius = 1.6f)
{
    glow (g, c, radius, [&] (float dx, float dy) { g.drawText (text, r.translated (dx, dy), j); });
}

void glowFitted (juce::Graphics& g, const juce::String& text, Rectangle<float> r, juce::Justification j, float minScale, Colour c, float radius = 1.6f)
{
    glow (g, c, radius, [&] (float dx, float dy) { g.drawFittedText (text, r.translated (dx, dy).toNearestInt(), j, 1, minScale); });
}

// light spilling out around a lit element
void halo (juce::Graphics& g, Rectangle<float> r, Colour c, float corner)
{
    g.setColour (c.withAlpha (0.10f));
    g.fillRoundedRectangle (r.expanded (5.0f), corner + 5.0f);
    g.setColour (c.withAlpha (0.20f));
    g.fillRoundedRectangle (r.expanded (2.5f), corner + 2.5f);
}
} // namespace

void LcdDisplay::tick (const dsp::Tuner::Reading& t)
{
    tunerReading = t;
    ++blink;
    if (messageTimer > 0 && --messageTimer == 0) message.clear();
    repaint();
}

//==============================================================================
Rectangle<float> LcdDisplay::tileRect (int position) const
{
    // 15 nodes, the AMP node is twice as wide -> 16 units
    const float x0 = 12.0f, gap = 5.0f;
    const float unit = ((float) kWidth - 2 * x0 - gap * (kNumNodes - 1)) / 16.0f;
    const auto order = proc.getChain();
    float x = x0;
    for (int i = 0; i < position; ++i) x += (order[(size_t) i] == nAmp ? 2 * unit : unit) + gap;
    const float w = order[(size_t) position] == nAmp ? 2 * unit : unit;
    return { x, 66.0f, w, 50.0f };
}

int LcdDisplay::tileAt (juce::Point<float> p, int* ampSide) const
{
    for (int i = 0; i < kNumNodes; ++i)
    {
        const auto r = tileRect (i).expanded (2.5f, 6.0f);
        if (r.contains (p))
        {
            if (ampSide) *ampSide = p.x > r.getCentreX() ? 1 : 0;
            return i;
        }
    }
    return -1;
}

juce::RangedAudioParameter* LcdDisplay::columnParam (int column, const ParamSpec** spec) const
{
    const int block = sel.block();
    const int type = proc.blockType (block);
    const int slot = sel.page * kColumns + column;
    const auto* s = paramSpec (block, type, slot);
    if (spec) *spec = s;
    return s ? proc.param (slotId (block, slot)) : nullptr;
}

//==============================================================================
void LcdDisplay::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    // bezel + backlit panel (cached at the current device scale)
    const float scale = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    g.drawImage (backlight (scale), b, juce::RectanglePlacement::stretchToFit);
    const auto screen = b.reduced (3.0f);

    const bool tuner = proc.apvts.getRawParameterValue (gid::tuner)->load() >= 0.5f;
    paintHeader (g);
    if (tuner) paintTuner (g);
    else
    {
        paintChain (g);
        paintParams (g);
    }

    if (message.isNotEmpty())
    {
        auto box = Rectangle<float> (150, 96, (float) kWidth - 300, 64);
        halo (g, box, col::lcdAccent, 8.0f);
        g.setColour (Colour (0xf2081624));
        g.fillRoundedRectangle (box, 8.0f);
        g.setColour (col::lcdAccent);
        g.drawRoundedRectangle (box, 8.0f, 1.5f);
        g.setFont (RigLookAndFeel::font (22.0f, true));
        glow (g, col::lcdText, 1.8f, [&] (float dx, float dy)
              { g.drawFittedText (message, box.reduced (10).translated (dx, dy).toNearestInt(), juce::Justification::centred, 2); });
    }

    // glass reflection
    juce::ColourGradient glare (juce::Colours::white.withAlpha (0.06f), 0, 0, juce::Colours::white.withAlpha (0.0f), 0, b.getHeight() * 0.45f, false);
    g.setGradientFill (glare);
    g.fillRoundedRectangle (screen.withHeight (screen.getHeight() * 0.45f), 6.0f);
}

const juce::Image& LcdDisplay::backlight (float scale)
{
    const int w = juce::roundToInt ((float) kWidth * scale), h = juce::roundToInt ((float) kHeight * scale);
    if (backlightCache.isValid() && backlightCache.getWidth() == w && backlightCache.getHeight() == h)
        return backlightCache;

    backlightCache = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (backlightCache);
    g.addTransform (juce::AffineTransform::scale (scale));

    const auto b = Rectangle<float> (0, 0, (float) kWidth, (float) kHeight);
    g.setColour (Colour (0xff000000));
    g.fillRoundedRectangle (b, 8.0f);
    const auto screen = b.reduced (3.0f);

    juce::Path panel;
    panel.addRoundedRectangle (screen, 6.0f);
    g.reduceClipRegion (panel);

    // diffuser: bright centre falling off to the edges
    juce::ColourGradient lit (col::lcdGlow, screen.getCentreX(), screen.getCentreY() - 10.0f,
                              col::lcdBg, screen.getX(), screen.getY(), true);
    lit.addColour (0.55, col::lcdGlow.interpolatedWith (col::lcdBg, 0.45f));
    g.setGradientFill (lit);
    g.fillRect (screen);

    // edge-lit LED strips along the top and bottom
    for (int i = 0; i < 2; ++i)
    {
        const float y0 = i == 0 ? screen.getY() : screen.getBottom();
        const float y1 = i == 0 ? screen.getY() + 26.0f : screen.getBottom() - 26.0f;
        juce::ColourGradient edge (Colour (0xff7fc8ff).withAlpha (0.16f), 0, y0, Colour (0x007fc8ff), 0, y1, false);
        g.setGradientFill (edge);
        g.fillRect (screen.getX(), std::min (y0, y1), screen.getWidth(), 26.0f);
    }

    // pixel matrix
    g.setColour (Colour (0xff000000).withAlpha (0.16f));
    for (float y = screen.getY() + 2.0f; y < screen.getBottom(); y += 3.0f)
        g.fillRect (screen.getX(), y, screen.getWidth(), 0.6f);
    for (float x = screen.getX() + 2.0f; x < screen.getRight(); x += 3.0f)
        g.fillRect (x, screen.getY(), 0.6f, screen.getHeight());

    // inner shadow where the bezel overlaps the panel
    juce::DropShadow (Colour (0xcc000000), 8, {}).drawForPath (g, [&] {
        juce::Path ring;
        ring.addRectangle (b.expanded (20.0f));
        ring.addRoundedRectangle (screen, 6.0f);
        ring.setUsingNonZeroWinding (false);
        return ring; }());

    g.resetToDefaultState();
    g.addTransform (juce::AffineTransform::scale (scale));
    // thin rim of light bleeding past the bezel
    g.setColour (col::lcdAccent.withAlpha (0.22f));
    g.drawRoundedRectangle (screen.expanded (0.5f), 6.5f, 1.0f);
    return backlightCache;
}

void LcdDisplay::paintHeader (juce::Graphics& g)
{
    const bool user = proc.isUserBank();
    const int pending = proc.pendingBank();
    juce::String loc = PatchLibrary::locationLabel (user, proc.currentIndex());
    const bool blinkOn = (blink / 8) % 2 == 0;
    if (pending >= 0)
        loc = juce::String (user ? "U" : "P") + juce::String (pending + 1).paddedLeft ('0', 2) + "-" + (blinkOn ? "?" : " ");

    auto locBox = Rectangle<float> (12, 10, 118, 42);
    halo (g, locBox, col::lcdAccent, 5.0f);
    juce::ColourGradient locFill (col::lcdAccent.brighter (0.25f), 0, locBox.getY(), col::lcdAccent.darker (0.15f), 0, locBox.getBottom(), false);
    g.setGradientFill (locFill);
    g.fillRoundedRectangle (locBox, 5.0f);
    g.setColour (Colour (0xff04101a));
    g.setFont (RigLookAndFeel::mono (28.0f, true));
    g.drawText (loc, locBox, juce::Justification::centred);

    g.setFont (RigLookAndFeel::font (30.0f, true));
    auto nameArea = Rectangle<float> (144, 8, 430, 46);
    glowFitted (g, proc.getPatchName() + (proc.isEdited() ? " *" : ""), nameArea, juce::Justification::centredLeft, 0.8f, col::lcdText, 2.0f);

    // tempo + bank mode
    g.setFont (RigLookAndFeel::mono (16.0f, true));
    const bool sync = proc.apvts.getRawParameterValue (gid::hostSync)->load() >= 0.5f;
    const juce::String tempo = juce::String (proc.engine.currentBpm.load(), 1) + " BPM";
    glowText (g, tempo, Rectangle<float> (580, 10, 168, 20), juce::Justification::centredRight, col::lcdDim, 1.2f);
    g.setFont (RigLookAndFeel::mono (12.0f, true));
    glowText (g, (sync ? "HOST SYNC  " : "") + juce::String (user ? "USER" : "PRESET"), Rectangle<float> (560, 32, 188, 18), juce::Justification::centredRight, col::lcdDim, 1.0f);

    g.setColour (col::lcdDim.withAlpha (0.35f));
    g.fillRect (12.0f, 58.0f, (float) kWidth - 24.0f, 1.0f);
}

void LcdDisplay::paintChain (juce::Graphics& g)
{
    const auto order = proc.getChain();
    // signal line
    g.setColour (col::lcdAccent.withAlpha (0.12f));
    g.fillRect (12.0f, 88.0f, (float) kWidth - 24.0f, 6.0f);
    g.setColour (col::lcdDim.withAlpha (0.75f));
    g.fillRect (12.0f, 90.0f, (float) kWidth - 24.0f, 2.0f);

    for (int i = 0; i < kNumNodes; ++i)
    {
        const int node = order[(size_t) i];
        auto r = tileRect (i);
        if (reordering && node == dragNode)
            r = r.withX (juce::jlimit (6.0f, (float) kWidth - r.getWidth() - 6.0f, dragX - r.getWidth() * 0.5f)).translated (0, -4);

        auto drawTile = [&] (Rectangle<float> t, int block, const juce::String& label)
        {
            const bool on = proc.engine.blockActive[block].load() || proc.blockOn (block);
            const Colour c (blockInfo (block).colour);
            g.setFont (RigLookAndFeel::font (label.length() > 3 ? 11.5f : 13.0f, true));
            if (on)
            {
                halo (g, t, c, 4.0f);
                juce::ColourGradient fill (c.brighter (0.35f), t.getX(), t.getY(), c.darker (0.25f), t.getX(), t.getBottom(), false);
                g.setGradientFill (fill);
                g.fillRoundedRectangle (t, 4.0f);
                g.setColour (juce::Colours::white.withAlpha (0.25f));
                g.fillRoundedRectangle (t.withHeight (t.getHeight() * 0.42f).reduced (2.0f, 1.5f), 3.0f);
                g.setColour (Colour (0xff050505));
                g.drawFittedText (label, t.reduced (1, 2).toNearestInt(), juce::Justification::centred, 1, 0.6f);
            }
            else
            {
                g.setColour (col::lcdOff.withAlpha (0.85f));
                g.fillRoundedRectangle (t, 4.0f);
                g.setColour (col::lcdDim.withAlpha (0.65f));
                g.drawRoundedRectangle (t.reduced (0.5f), 4.0f, 1.0f);
                glowFitted (g, label, t.reduced (1, 2), juce::Justification::centred, 0.6f, col::lcdDim, 1.0f);
            }
        };

        if (node == nAmp)
        {
            const auto a = r.withWidth (r.getWidth() * 0.5f - 1.5f);
            const auto bb = r.withTrimmedLeft (r.getWidth() * 0.5f + 1.5f);
            drawTile (a, bAmp1, "AMP1");
            drawTile (bb, bAmp2, "AMP2");
        }
        else
            drawTile (r, nodeFirstBlock (node), nodeName (node));

        if (! sel.patchPage && node == sel.node)
        {
            auto s = r;
            if (node == nAmp) s = sel.ampSide == 0 ? r.withWidth (r.getWidth() * 0.5f - 1.5f) : r.withTrimmedLeft (r.getWidth() * 0.5f + 1.5f);
            g.setColour (col::lcdText.withAlpha (0.25f));
            g.drawRoundedRectangle (s.expanded (2.5f), 5.0f, 5.0f);
            g.setColour (col::lcdText);
            g.drawRoundedRectangle (s.expanded (2.5f), 5.0f, 2.0f);
            juce::Path tri;
            tri.addTriangle (s.getCentreX() - 6, s.getBottom() + 12, s.getCentreX() + 6, s.getBottom() + 12, s.getCentreX(), s.getBottom() + 5);
            g.fillPath (tri);
        }
    }
}

void LcdDisplay::paintParams (juce::Graphics& g)
{
    const int block = sel.block();
    const int type = proc.blockType (block);
    const auto& info = blockInfo (block);
    const int n = numParams (block, type);
    const int pages = std::max (1, (n + kColumns - 1) / kColumns);

    // block title row
    auto row = Rectangle<float> (14, 132, (float) kWidth - 28, 30);
    g.setFont (RigLookAndFeel::font (14.0f, true));
    glowText (g, info.longName, row.removeFromLeft (150), juce::Justification::centredLeft, col::lcdDim, 1.0f);
    if (block < kNumBlocks)
    {
        const bool on = proc.blockOn (block);
        auto badge = row.removeFromRight (58).reduced (4, 4);
        if (on) halo (g, badge, Colour (info.colour), 4.0f);
        g.setColour (on ? Colour (info.colour) : col::lcdOff.brighter (0.4f));
        g.fillRoundedRectangle (badge, 4.0f);
        g.setColour (on ? Colour (0xff050505) : col::lcdDim);
        g.setFont (RigLookAndFeel::font (13.0f, true));
        g.drawText (on ? "ON" : "OFF", badge, juce::Justification::centred);
    }
    g.setFont (RigLookAndFeel::mono (12.0f, true));
    glowText (g, "PAGE " + juce::String (sel.page + 1) + "/" + juce::String (pages), row.removeFromRight (90), juce::Justification::centredRight, col::lcdDim, 1.0f);
    g.setFont (RigLookAndFeel::font (24.0f, true));
    const juce::String typeName = block < kNumBlocks ? juce::String (info.types[(size_t) juce::jlimit (0, (int) info.types.size() - 1, type)]) : "PATCH";
    glowText (g, typeName, row, juce::Justification::centredLeft, col::lcdText, 1.8f);

    // knob columns
    const auto area = paramArea();
    const float colW = area.getWidth() / kColumns;
    for (int c = 0; c < kColumns; ++c)
    {
        const ParamSpec* spec = nullptr;
        auto* p = columnParam (c, &spec);
        auto col = Rectangle<float> (area.getX() + colW * (float) c, area.getY(), colW, area.getHeight()).reduced (6, 2);
        g.setColour (col::lcdDim.withAlpha (0.22f));
        if (c > 0) g.fillRect (col.getX() - 6.0f, col.getY() + 6, 1.0f, col.getHeight() - 12);
        if (p == nullptr || spec == nullptr)
        {
            g.setColour (col::lcdDim.withAlpha (0.4f));
            g.setFont (RigLookAndFeel::font (18.0f));
            g.drawText ("-", col, juce::Justification::centred);
            continue;
        }
        const float norm = p->getValue();
        const float value = spec->toValue (norm);
        g.setFont (RigLookAndFeel::font (13.0f, true));
        glowFitted (g, spec->name, col.removeFromTop (20), juce::Justification::centred, 0.7f, col::lcdDim, 1.0f);
        g.setFont (RigLookAndFeel::font (spec->isChoice() ? 18.0f : 25.0f, true));
        glowFitted (g, spec->format (value), col.removeFromTop (38), juce::Justification::centred, 0.6f, dragColumn == c ? col::lcdAccent : col::lcdText, 2.0f);
        auto bar = col.removeFromTop (8).reduced (8, 1);
        g.setColour (col::lcdOff);
        g.fillRoundedRectangle (bar, 2.0f);
        g.setColour (col::lcdDim.withAlpha (0.3f));
        g.drawRoundedRectangle (bar, 2.0f, 0.8f);
        const Colour barColour = block < kNumBlocks ? Colour (info.colour) : col::lcdAccent;
        g.setColour (barColour.withAlpha (0.25f));
        g.fillRoundedRectangle (bar.expanded (0, 2.0f).withWidth (std::max (2.0f, bar.getWidth() * norm)), 3.0f);
        g.setColour (barColour.brighter (0.2f));
        if (spec->unit == Unit::Tone || spec->unit == Unit::Pan || (spec->unit == Unit::Db && spec->min < 0 && spec->max > 0))
        {
            const float zero = spec->toNorm (0.0f);
            const float x0 = bar.getX() + bar.getWidth() * std::min (zero, norm), x1 = bar.getX() + bar.getWidth() * std::max (zero, norm);
            g.fillRoundedRectangle (Rectangle<float> (x0, bar.getY(), std::max (2.0f, x1 - x0), bar.getHeight()), 2.0f);
        }
        else
            g.fillRoundedRectangle (bar.withWidth (std::max (2.0f, bar.getWidth() * norm)), 2.0f);
    }
}

void LcdDisplay::paintTuner (juce::Graphics& g)
{
    auto area = Rectangle<float> (12, 64, (float) kWidth - 24, (float) kHeight - 72);
    const auto& t = tunerReading;
    g.setFont (RigLookAndFeel::font (14.0f, true));
    const bool mute = proc.apvts.getRawParameterValue (gid::tunerMute)->load() >= 0.5f;
    glowText (g, juce::String ("TUNER") + (mute ? "   [MUTE]" : "   [BYPASS]"), area.removeFromTop (20), juce::Justification::centredLeft, col::lcdDim, 1.0f);

    const bool inTune = t.valid && std::abs (t.cents) < 3.0f;
    g.setFont (RigLookAndFeel::font (86.0f, true));
    auto noteArea = area.removeFromTop (100);
    glowText (g, t.valid ? juce::String (dsp::Tuner::noteName (t.note)) : juce::String ("-"), noteArea, juce::Justification::centred,
              t.valid ? (inTune ? Colour (0xff4cd964) : col::lcdText) : col::lcdDim.withAlpha (0.4f), 3.0f);
    g.setFont (RigLookAndFeel::mono (14.0f, true));
    if (t.valid)
        glowText (g, juce::String (t.hz, 1) + " Hz   " + (t.cents >= 0 ? "+" : "") + juce::String (t.cents, 1) + " c", noteArea.removeFromRight (230), juce::Justification::centredRight, col::lcdDim, 1.0f);

    // segment meter
    auto meter = area.removeFromTop (40).reduced (40, 6);
    const int segs = 41;
    const float sw = meter.getWidth() / (float) segs;
    const int lit = t.valid ? juce::jlimit (0, segs - 1, juce::roundToInt ((t.cents / 50.0f) * 20.0f) + 20) : -1;
    for (int i = 0; i < segs; ++i)
    {
        auto s = Rectangle<float> (meter.getX() + sw * (float) i + 1, meter.getY() + (i == 20 ? 0 : 6), sw - 2, meter.getHeight() - (i == 20 ? 0 : 12));
        const bool centre = i == 20;
        Colour c = centre ? Colour (0xff4cd964) : (std::abs (i - 20) < 4 ? Colour (0xffd8f05a) : col::accent);
        const bool on = lit >= 0 && (i == lit || (centre && inTune));
        if (on) halo (g, s, c, 1.5f);
        g.setColour (on ? c : c.withMultipliedBrightness (0.25f));
        g.fillRoundedRectangle (s, 1.5f);
    }
}

//==============================================================================
void LcdDisplay::mouseDown (const juce::MouseEvent& e)
{
    dragNode = -1; dragColumn = -1; reordering = false;
    if (proc.apvts.getRawParameterValue (gid::tuner)->load() >= 0.5f) return;

    int side = 0;
    const int pos = tileAt (e.position, &side);
    if (pos >= 0)
    {
        const int node = proc.getChain()[(size_t) pos];
        if (sel.patchPage || sel.node != node || (node == nAmp && sel.ampSide != side)) sel.page = 0;
        sel.patchPage = false;
        sel.node = node;
        if (node == nAmp) sel.ampSide = side;
        dragNode = node;
        dragX = e.position.x;
        if (onSelectionChanged) onSelectionChanged();
        repaint();
        return;
    }
    if (paramArea().contains (e.position))
    {
        const int c = (int) (e.position.x / ((float) kWidth / kColumns));
        if (auto* p = columnParam (c))
        {
            dragColumn = c;
            paramDragStart = p->getValue();
            p->beginChangeGesture();
        }
    }
}

void LcdDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (dragNode >= 0)
    {
        if (! reordering && std::abs (e.getDistanceFromDragStartX()) > 10) reordering = true;
        if (! reordering) return;
        dragX = e.position.x;
        // move the dragged node one step at a time towards the pointer
        const auto order = proc.getChain();
        int cur = 0;
        for (int i = 0; i < kNumNodes; ++i) if (order[(size_t) i] == dragNode) cur = i;
        const auto r = tileRect (cur);
        if (cur > 0 && dragX < tileRect (cur - 1).getCentreX()) proc.moveNode (cur, -1);
        else if (cur < kNumNodes - 1 && dragX > tileRect (cur + 1).getCentreX() + (r.getWidth() - tileRect (cur + 1).getWidth()) * 0.5f)
            proc.moveNode (cur, +1);
        repaint();
        return;
    }
    if (dragColumn >= 0)
    {
        const ParamSpec* spec = nullptr;
        if (auto* p = columnParam (dragColumn, &spec))
        {
            float v;
            if (spec->isChoice())
            {
                const int n = spec->numChoices();
                const int st = (int) ((float) -e.getDistanceFromDragStartY() / 12.0f);
                v = juce::jlimit (0.0f, 1.0f, paramDragStart + (float) st / (float) std::max (1, n - 1));
            }
            else
                v = juce::jlimit (0.0f, 1.0f, paramDragStart - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1000.0f : 200.0f));
            p->setValueNotifyingHost (v);
        }
        repaint();
    }
}

void LcdDisplay::mouseUp (const juce::MouseEvent&)
{
    if (dragColumn >= 0)
        if (auto* p = columnParam (dragColumn)) p->endChangeGesture();
    if (reordering && onMessage) onMessage ("CHAIN: " + juce::String (nodeName (dragNode)) + " MOVED");
    dragNode = -1; dragColumn = -1; reordering = false;
    repaint();
}

void LcdDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    int side = 0;
    const int pos = tileAt (e.position, &side);
    if (pos >= 0)
    {
        const int node = proc.getChain()[(size_t) pos];
        proc.toggleBlock (node == nAmp ? bAmp1 + side : nodeFirstBlock (node));
        repaint();
        return;
    }
    if (paramArea().contains (e.position))
    {
        const int c = (int) (e.position.x / ((float) kWidth / kColumns));
        if (auto* p = columnParam (c))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
    }
}

} // namespace onyx::ui
