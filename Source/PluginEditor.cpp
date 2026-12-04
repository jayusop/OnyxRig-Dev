// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
#include "BinaryData.h"

using namespace onyx;
using namespace onyx::ui;
using juce::Colour;
using juce::Rectangle;

namespace
{
constexpr int kDispX = 300, kDispY = 70;
constexpr int kKnobY = 352, kKnobSize = 78;
constexpr int kFootY = 498, kFootW = 118, kFootH = 210, kFootX0 = 34, kFootStep = 124;

const char* kFootLabels[9] = { "BANK \xe2\x96\xbc", "BANK \xe2\x96\xb2", "1", "2", "3", "4", "CTL 1", "CTL 2", "CTL 3" };
}

//==============================================================================
void OnyxRigEditor::Chassis::paint (juce::Graphics& g)
{
    const float W = (float) getWidth(), H = (float) getHeight();
    const auto all = Rectangle<float> (0, 0, W, H);

    // ---- aluminium extrusion frame ---------------------------------------------------------
    juce::ColourGradient frame (Colour (0xff3a3d43), 0, 0, Colour (0xff17181b), 0, H, false);
    frame.addColour (0.08, Colour (0xff2b2e33));
    frame.addColour (0.6, Colour (0xff1e2024));
    g.setGradientFill (frame);
    g.fillRoundedRectangle (all, 16.0f);
    // brushed grain along the extrusion
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path outer;
        outer.addRoundedRectangle (all, 16.0f);
        g.reduceClipRegion (outer);
        juce::Random rng (11);
        for (float y = 0; y < H; y += 1.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.012f * rng.nextFloat()));
            g.fillRect (0.0f, y, W, 1.0f);
        }
    }
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawRoundedRectangle (all.reduced (0.75f).withHeight (40), 16.0f, 1.0f);      // top edge catches the light
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (all.reduced (0.5f), 16.0f, 1.0f);

    // ---- upper deck: black powder-coated steel, sloped towards the player ------------------
    const auto upper = Rectangle<float> (12, 12, W - 24, 452);
    {
        juce::Path p; p.addRoundedRectangle (upper, 10.0f);
        drawSoftShadow (g, p, 8, { 0, 3 }, 0.8f);
    }
    juce::ColourGradient up (Colour (0xff222429), 0, upper.getY(), Colour (0xff131417), 0, upper.getBottom(), false);
    up.addColour (0.35, Colour (0xff1b1d21));
    g.setGradientFill (up);
    g.fillRoundedRectangle (upper, 10.0f);
    drawGrain (g, upper, 0.45f, 10.0f);
    // soft studio-light reflection across the sloped panel
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.045f), W * 0.3f, upper.getY(), juce::Colours::white.withAlpha (0.0f), W * 0.55f, upper.getY() + 260, false);
    g.setGradientFill (sheen);
    g.fillRoundedRectangle (upper, 10.0f);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawLine (upper.getX() + 10, upper.getY() + 0.5f, upper.getRight() - 10, upper.getY() + 0.5f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (upper.reduced (0.5f), 10.0f, 1.0f);

    // ---- bend between the decks -------------------------------------------------------------
    auto fold = Rectangle<float> (12, upper.getBottom() - 2, W - 24, 14);
    juce::ColourGradient bend (Colour (0xff2c2f35), 0, fold.getY(), Colour (0xff070708), 0, fold.getBottom(), false);
    bend.addColour (0.25, Colour (0xff4a4e56));
    bend.addColour (0.45, Colour (0xff1b1d21));
    g.setGradientFill (bend);
    g.fillRect (fold);

    // ---- lower deck: crinkle-finish footswitch plate ----------------------------------------
    const auto lower = Rectangle<float> (12, fold.getBottom(), W - 24, H - fold.getBottom() - 12);
    juce::ColourGradient low (Colour (0xff0c0d0f), 0, lower.getY(), Colour (0xff17181b), 0, lower.getBottom(), false);
    g.setGradientFill (low);
    g.fillRoundedRectangle (lower, 10.0f);
    drawGrain (g, lower, 0.6f, 10.0f);
    juce::ColourGradient cast (juce::Colours::black.withAlpha (0.7f), 0, lower.getY(), juce::Colours::transparentBlack, 0, lower.getY() + 22, false);
    g.setGradientFill (cast);
    g.fillRect (lower.withHeight (22));
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (lower.reduced (0.5f), 10.0f, 1.0f);

    // ---- display window: moulded bezel around the LCD ---------------------------------------
    const auto disp = Rectangle<float> ((float) kDispX, (float) kDispY, (float) LcdDisplay::kWidth, (float) LcdDisplay::kHeight);
    const auto bez = disp.expanded (12);
    {
        juce::Path p; p.addRoundedRectangle (bez, 12.0f);
        drawSoftShadow (g, p, 10, { 0, 4 }, 0.9f);
    }
    juce::ColourGradient bezel (Colour (0xff35383e), 0, bez.getY(), Colour (0xff0d0e10), 0, bez.getBottom(), false);
    bezel.addColour (0.12, Colour (0xff24272b));
    g.setGradientFill (bezel);
    g.fillRoundedRectangle (bez, 12.0f);
    drawGrain (g, bez, 0.25f, 12.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawRoundedRectangle (bez.reduced (0.5f), 12.0f, 1.0f);
    // chamfer going down into the window
    juce::ColourGradient chamfer (Colour (0xff050506), 0, disp.getY() - 5, Colour (0xff3a3e45), 0, disp.getBottom() + 5, false);
    g.setGradientFill (chamfer);
    g.fillRoundedRectangle (disp.expanded (5), 9.0f);
    g.setColour (Colour (0xff000000));
    g.fillRoundedRectangle (disp.expanded (1.5f), 8.0f);

    // ---- logo badge (brushed aluminium nameplate) -------------------------------------------
    auto badge = Rectangle<float> (28, 20, 132, 46);
    {
        juce::Path p; p.addRoundedRectangle (badge, 5.0f);
        drawSoftShadow (g, p, 4, { 0, 2 }, 0.9f);
    }
    juce::ColourGradient alu (Colour (0xffd9dde2), 0, badge.getY(), Colour (0xff8a9099), 0, badge.getBottom(), false);
    alu.addColour (0.5, Colour (0xffb4bac2));
    g.setGradientFill (alu);
    g.fillRoundedRectangle (badge, 5.0f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path p; p.addRoundedRectangle (badge, 5.0f);
        g.reduceClipRegion (p);
        juce::Random rng (5);
        for (float y = badge.getY(); y < badge.getBottom(); y += 0.7f)
        {
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.05f + 0.05f * rng.nextFloat()));
            g.fillRect (badge.getX(), y, badge.getWidth(), 0.5f);
        }
    }
    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.drawLine (badge.getX() + 4, badge.getY() + 0.6f, badge.getRight() - 4, badge.getY() + 0.6f, 1.0f);
    g.setColour (Colour (0xff3a3d42));
    g.drawRoundedRectangle (badge.reduced (0.5f), 5.0f, 1.0f);
    // engraved lettering: highlight below, dark fill
    g.setFont (RigLookAndFeel::font (34.0f, true));
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.drawText ("ONYX", badge.translated (0, 1.2f), juce::Justification::centred);
    g.setColour (Colour (0xff15171a));
    g.drawText ("ONYX", badge, juce::Justification::centred);
    g.setColour (col::accent);
    g.fillRoundedRectangle (badge.getX() + 10, badge.getBottom() + 6, badge.getWidth() - 20, 2.5f, 1.0f);

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.setFont (RigLookAndFeel::font (19.0f, true));
    g.drawText ("RIG-1000", Rectangle<float> (176, 23.8f, 120, 24), juce::Justification::centredLeft);
    g.setColour (Colour (0xffe9ebee));
    g.drawText ("RIG-1000", Rectangle<float> (176, 23, 120, 24), juce::Justification::centredLeft);
    drawPrintedLabel (g, "GUITAR EFFECTS PROCESSOR", { 176, 46, 140, 14 }, 9.5f, juce::Justification::centredLeft, col::printDim);

    // rear-panel jack legend printed along the top edge (the jacks sit on the back)
    {
        const char* jacks[] = { "PHONES", "OUTPUT R", "OUTPUT L/MONO", "SEND", "RETURN", "EXP 2", "CTL 4,5", "USB", "DC IN 9V", "INPUT" };
        float x = 344.0f;
        for (auto* j : jacks)
        {
            const float w = juce::GlyphArrangement::getStringWidth (RigLookAndFeel::font (9.0f, true), j) + 18.0f;
            juce::Path tri;
            tri.addTriangle (x + w * 0.5f - 3.5f, 32.0f, x + w * 0.5f + 3.5f, 32.0f, x + w * 0.5f, 27.0f);
            g.setColour (col::printDim.withAlpha (0.8f));
            g.fillPath (tri);
            drawPrintedLabel (g, j, { x, 34, w, 12 }, 9.5f, juce::Justification::centred, col::print.withAlpha (0.7f));
            x += w + 6.0f;
        }
    }

    // ---- silk-screened sections ----------------------------------------------------------------
    drawSectionFrame (g, { 18, 92, 270, 142 }, "LEVEL");
    drawSectionFrame (g, { 30, 238, 246, 136 }, "FUNCTION");
    drawSectionFrame (g, { 1064, 60, 264, 180 }, "CURSOR / VALUE");

    drawPrintedLabel (g, "INPUT", { 52, 196, 86, 16 }, 12.0f);
    drawPrintedLabel (g, "OUTPUT LEVEL", { 152, 210, 110, 16 }, 12.0f);
    drawPrintedLabel (g, "IN", { 18, 214, 24, 14 }, 10.0f);
    drawPrintedLabel (g, "OUT", { 256, 214, 32, 14 }, 10.0f);
    // meter windows
    for (auto m : { Rectangle<float> (26, 110, 8, 100), Rectangle<float> (268, 104, 8, 106) })
        drawRecess (g, m.expanded (3), 2.5f, 2.0f);

    // knob row numbers
    for (int i = 0; i < 6; ++i)
    {
        const float cx = (float) kDispX + LcdDisplay::columnCentre (i);
        drawPrintedLabel (g, juce::String (i + 1), { cx - 20, (float) kKnobY + kKnobSize + 2, 40, 14 }, 11.0f, juce::Justification::centred, col::printDim);
    }
    drawPrintedLabel (g, "SELECT", { 1150, 222, 90, 14 }, 11.0f);

    // footswitch group brackets
    auto bracket = [&] (float x0, float x1, const juce::String& t)
    {
        const float y = (float) kFootY - 10;
        const float tw = juce::GlyphArrangement::getStringWidth (RigLookAndFeel::font (11.0f, true), t) + 16.0f;
        const float cx = (x0 + x1) * 0.5f;
        g.setColour (col::printDim);
        g.drawLine (x0, y, cx - tw * 0.5f, y, 1.2f);
        g.drawLine (cx + tw * 0.5f, y, x1, y, 1.2f);
        g.drawLine (x0, y, x0, y + 6, 1.2f);
        g.drawLine (x1, y, x1, y + 6, 1.2f);
        drawPrintedLabel (g, t, { cx - tw * 0.5f, y - 8, tw, 16 }, 11.0f);
    };
    bracket ((float) kFootX0 + 6, (float) kFootX0 + kFootStep + kFootW - 6, "BANK");
    bracket ((float) kFootX0 + 2 * kFootStep + 6, (float) kFootX0 + 5 * kFootStep + kFootW - 6, "NUMBER");
    bracket ((float) kFootX0 + 6 * kFootStep + 6, (float) kFootX0 + 8 * kFootStep + kFootW - 6, "CONTROL");

    // fixings
    for (auto p : { juce::Point<float> (24, 24), juce::Point<float> (W - 24, 24), juce::Point<float> (24, 452), juce::Point<float> (W - 24, 452),
                    juce::Point<float> (24, H - 24), juce::Point<float> (W - 24, H - 24),
                    juce::Point<float> (W * 0.5f, H - 24), juce::Point<float> (24, (lower.getY() + H) * 0.5f) })
        drawScrew (g, p, 6.0f);
}

//==============================================================================
PanelButton& OnyxRigEditor::addButton (const juce::String& label, Colour led, std::function<void()> click, std::function<bool()> ledState)
{
    auto* b = buttons.add (new PanelButton (label, led));
    b->onClick = std::move (click);
    b->ledState = std::move (ledState);
    panel.addAndMakeVisible (b);
    return *b;
}

OnyxRigEditor::OnyxRigEditor (OnyxRigProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (panel);
    panel.setBounds (0, 0, kWidth, kHeight);
    panel.addAndMakeVisible (chassis);
    chassis.setBounds (0, 0, kWidth, kHeight);
    chassis.setBufferedToImage (true);

    panel.addAndMakeVisible (display);
    display.setBounds (kDispX, kDispY, LcdDisplay::kWidth, LcdDisplay::kHeight);
    display.onSelectionChanged = [this] { refreshKnobs(); };
    display.onMessage = [this] (const juce::String& s) { showMessage (s); };

    for (int i = 0; i < 6; ++i)
    {
        panel.addAndMakeVisible (knobs[i]);
        const int cx = kDispX + (int) LcdDisplay::columnCentre (i);
        knobs[i].setBounds (cx - kKnobSize / 2, kKnobY, kKnobSize, kKnobSize);
    }

    panel.addAndMakeVisible (inputKnob);
    inputKnob.setBounds (56, 112, 80, 80);
    inputKnob.bind (proc.param (gid::input));
    inputKnob.setTooltip ("Input level (guitar into the processor)");
    panel.addAndMakeVisible (outputKnob);
    outputKnob.setBounds (156, 102, 104, 104);
    outputKnob.bind (proc.param (gid::output));
    outputKnob.setTooltip ("Output level");
    panel.addAndMakeVisible (inMeter);
    inMeter.setBounds (26, 110, 8, 100);
    inMeter.level = [this] { return proc.engine.inPeak.load(); };
    panel.addAndMakeVisible (outMeter);
    outMeter.setBounds (268, 104, 8, 106);
    outMeter.level = [this] { return proc.engine.outPeak.load(); };

    // left column buttons
    auto& tunerBtn = addButton ("TUNER", Colour (0xff4cd964), [this]
    {
        proc.setParamNorm (gid::tuner, proc.apvts.getRawParameterValue (gid::tuner)->load() >= 0.5f ? 0.0f : 1.0f);
    }, [this] { return proc.apvts.getRawParameterValue (gid::tuner)->load() >= 0.5f; });
    tunerBtn.setBounds (40, 246, 108, 54);
    auto& tapBtn = addButton ("TAP", col::accent, [this] { proc.tapTempo(); }, [this]
    {
        const float bpm = proc.engine.currentBpm.load();
        const double ms = juce::Time::getMillisecondCounterHiRes();
        return std::fmod (ms, 60000.0 / std::max (20.0f, bpm)) < 90.0;
    });
    tapBtn.setBounds (158, 246, 108, 54);
    auto& bankBtn = addButton ("USER / PRESET", Colour (0xff4fc3ff), [this]
    {
        proc.setBankMode (! proc.isUserBank());
        showMessage (proc.isUserBank() ? "USER BANKS" : "PRESET BANKS");
    }, [this] { return proc.isUserBank(); });
    bankBtn.setBounds (40, 310, 108, 54);
    auto& syncBtn = addButton ("TEMPO SYNC", Colour (0xffffc23d), [this]
    {
        proc.setParamNorm (gid::hostSync, proc.apvts.getRawParameterValue (gid::hostSync)->load() >= 0.5f ? 0.0f : 1.0f);
    }, [this] { return proc.apvts.getRawParameterValue (gid::hostSync)->load() >= 0.5f; });
    syncBtn.setBounds (158, 310, 108, 54);

    // encoder + cursor buttons
    panel.addAndMakeVisible (dial);
    dial.setBounds (1122, 70, 146, 146);
    dial.onStep = [this] (int d) { moveCursor (d); };
    addButton (juce::CharPointer_UTF8 ("\xe2\x97\x80"), Colour(), [this] { moveCursor (-1); }).setBounds (1074, 116, 46, 46);
    addButton (juce::CharPointer_UTF8 ("\xe2\x96\xb6"), Colour(), [this] { moveCursor (1); }).setBounds (1270, 116, 46, 46);

    // right button grid
    const int gx = 1080, gy = 244, bw = 76, bh = 50, gap = 8;
    auto at = [&] (int c, int r) { return Rectangle<int> (gx + c * (bw + gap), gy + r * (bh + gap), bw, bh); };
    addButton ("ON/OFF", col::accent, [this] { proc.toggleBlock (sel.block()); }, [this] { return proc.blockOn (sel.block()); }).setBounds (at (0, 0));
    addButton (juce::CharPointer_UTF8 ("TYPE \xe2\x97\x80"), Colour(), [this]
    {
        const int b = sel.block();
        if (b < kNumBlocks) { proc.setBlockType (b, proc.blockType (b) - 1); sel.page = 0; refreshKnobs(); }
    }).setBounds (at (1, 0));
    addButton (juce::CharPointer_UTF8 ("TYPE \xe2\x96\xb6"), Colour(), [this]
    {
        const int b = sel.block();
        if (b < kNumBlocks) { proc.setBlockType (b, proc.blockType (b) + 1); sel.page = 0; refreshKnobs(); }
    }).setBounds (at (2, 0));
    addButton (juce::CharPointer_UTF8 ("PAGE \xe2\x97\x80"), Colour(), [this] { sel.page = std::max (0, sel.page - 1); refreshKnobs(); }).setBounds (at (0, 1));
    addButton (juce::CharPointer_UTF8 ("PAGE \xe2\x96\xb6"), Colour(), [this]
    {
        const int b = sel.block();
        const int pages = std::max (1, (numParams (b, proc.blockType (b)) + 5) / 6);
        sel.page = std::min (pages - 1, sel.page + 1);
        refreshKnobs();
    }).setBounds (at (1, 1));
    addButton ("AMP 1/2", Colour(), [this]
    {
        if (sel.node == nAmp && ! sel.patchPage) sel.ampSide ^= 1; else { sel.node = nAmp; sel.patchPage = false; }
        sel.page = 0; refreshKnobs();
    }).setBounds (at (2, 1));
    auto moveSel = [this] (int d)
    {
        if (sel.patchPage) return;
        const auto o = proc.getChain();
        for (int i = 0; i < kNumNodes; ++i)
            if (o[(size_t) i] == sel.node) { proc.moveNode (i, d); break; }
    };
    addButton (juce::CharPointer_UTF8 ("MOVE \xe2\x97\x80"), Colour(), [moveSel] { moveSel (-1); }).setBounds (at (0, 2));
    addButton (juce::CharPointer_UTF8 ("MOVE \xe2\x96\xb6"), Colour(), [moveSel] { moveSel (1); }).setBounds (at (1, 2));
    addButton ("PATCH", Colour (0xff4fc3ff), [this] { sel.patchPage = ! sel.patchPage; sel.page = 0; refreshKnobs(); },
               [this] { return sel.patchPage; }).setBounds (at (2, 2));
    addButton ("MENU", Colour(), [this] { showMenu(); }).setBounds (at (0, 3));
    addButton ("EXIT", Colour(), [this]
    {
        sel.patchPage = false; sel.page = 0;
        if (proc.apvts.getRawParameterValue (gid::tuner)->load() >= 0.5f) proc.setParamNorm (gid::tuner, 0.0f);
        refreshKnobs();
    }).setBounds (at (1, 3));
    addButton ("WRITE", col::accent, [this] { showWriteMenu(); }, [this] { return proc.isEdited() && (blink / 10) % 2 == 0; }).setBounds (at (2, 3));

    // footswitches
    for (int i = 0; i < 9; ++i)
    {
        auto* f = foot.add (new FootSwitch (juce::CharPointer_UTF8 (kFootLabels[i])));
        panel.addAndMakeVisible (f);
        f->setBounds (kFootX0 + i * kFootStep, kFootY, kFootW, kFootH);
        if (i < 2)
        {
            const int d = i == 0 ? -1 : 1;
            f->onPress = [this, d] { proc.footBankStep (d); };
            f->ledMode = [this] { return proc.pendingBank() >= 0 ? 2 : 0; };
            f->ledColour = [] { return Colour (0xff4fc3ff); };
            f->caption = [this]
            {
                const int bank = proc.pendingBank() >= 0 ? proc.pendingBank() : proc.currentIndex() / PatchLibrary::kSlotsPerBank;
                return juce::String (proc.isUserBank() ? "U" : "P") + juce::String (bank + 1).paddedLeft ('0', 2);
            };
        }
        else if (i < 6)
        {
            const int num = i - 2;
            f->onPress = [this, num] { proc.footNumber (num); };
            f->ledColour = [] { return col::accent; };
            f->ledMode = [this, num]
            {
                if (proc.pendingBank() >= 0) return 2;
                return proc.currentIndex() % PatchLibrary::kSlotsPerBank == num ? 1 : 0;
            };
            f->caption = [this, num]
            {
                const int bank = proc.pendingBank() >= 0 ? proc.pendingBank() : proc.currentIndex() / PatchLibrary::kSlotsPerBank;
                const int idx = bank * PatchLibrary::kSlotsPerBank + num;
                return idx < proc.library.numPatches (proc.isUserBank()) ? proc.library.nameOf (proc.isUserBank(), idx) : juce::String ("-");
            };
        }
        else
        {
            const int c = i - 6;
            f->onPress = [this, c] { proc.footCtl (c); };
            f->ledMode = [this, c] { return proc.ctlState (c) ? 1 : 0; };
            f->ledColour = [this, c]
            {
                const int t = juce::roundToInt (proc.paramValue (bPatch, psCtl1 + c));
                return (t >= 1 && t <= kNumBlocks) ? Colour (blockInfo (t - 1).colour) : Colour (0xffffffff);
            };
            f->caption = [this, c] { return proc.ctlLabel (c); };
        }
    }

    // expression pedal
    panel.addAndMakeVisible (pedal);
    pedal.setBounds (1158, 488, 170, 286);
    pedal.getValue = [this] { return proc.expressionValue(); };
    pedal.setValue = [this] (float v) { proc.setExpression (v); };
    pedal.toeState = [this] { return proc.blockOn (bPfx); };
    pedal.onToe = [this] { proc.toggleBlock (bPfx); };
    pedal.targetLabel = [this]
    {
        return juce::String (proc.expressionDrivesWah() ? "EXP: WAH " : "EXP: VOLUME ") + juce::String (juce::roundToInt (proc.expressionValue() * 100.0f));
    };
    pedal.onGestureStart = [this]
    {
        if (auto* prm = proc.param (proc.expressionDrivesWah() ? slotId (bPfx, 0) : slotId (bFv, 0))) prm->beginChangeGesture();
    };
    pedal.onGestureEnd = [this]
    {
        if (auto* prm = proc.param (proc.expressionDrivesWah() ? slotId (bPfx, 0) : slotId (bFv, 0))) prm->endChangeGesture();
    };
    pedal.setTooltip ("Expression pedal: drag up/down. Click the toe area to switch the wah on/off.");

    setResizable (true, true);
    setResizeLimits (kWidth / 2, kHeight / 2, kWidth * 2, kHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) kWidth / kHeight);
    setSize (kWidth, kHeight);
    refreshKnobs();
    startTimerHz (30);
}

OnyxRigEditor::~OnyxRigEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void OnyxRigEditor::resized()
{
    const float s = (float) getWidth() / (float) kWidth;
    panel.setTransform (juce::AffineTransform::scale (s));
}

//==============================================================================
void OnyxRigEditor::refreshKnobs()
{
    const int block = sel.block();
    const int type = proc.blockType (block);
    const int pages = std::max (1, (numParams (block, type) + 5) / 6);
    if (sel.page >= pages) sel.page = pages - 1;
    if (block == boundBlock && type == boundType && sel.page == boundPage) return;
    boundBlock = block; boundType = type; boundPage = sel.page;
    for (int i = 0; i < 6; ++i)
    {
        const int slot = sel.page * 6 + i;
        const auto* spec = paramSpec (block, type, slot);
        knobs[i].bind (spec ? proc.param (slotId (block, slot)) : nullptr, spec && spec->isChoice() ? spec->numChoices() : 0);
        knobs[i].setTooltip (spec ? juce::String (blockInfo (block).longName) + " - " + spec->name : juce::String());
    }
    display.repaint();
}

void OnyxRigEditor::moveCursor (int delta)
{
    // cursor stops: every node, the AMP node twice (AMP1, AMP2)
    const auto o = proc.getChain();
    std::vector<std::pair<int, int>> stops;
    for (auto n : o)
    {
        stops.push_back ({ n, 0 });
        if (n == nAmp) stops.push_back ({ n, 1 });
    }
    int cur = 0;
    for (int i = 0; i < (int) stops.size(); ++i)
        if (stops[(size_t) i].first == sel.node && (sel.node != nAmp || stops[(size_t) i].second == sel.ampSide)) cur = i;
    if (sel.patchPage) { sel.patchPage = false; }
    else cur = juce::jlimit (0, (int) stops.size() - 1, cur + delta);
    sel.node = stops[(size_t) cur].first;
    sel.ampSide = stops[(size_t) cur].second;
    sel.page = 0;
    refreshKnobs();
}

void OnyxRigEditor::timerCallback()
{
    ++blink;
    dsp::Tuner::Reading r;
    if (proc.apvts.getRawParameterValue (gid::tuner)->load() >= 0.5f) r = proc.engine.tuner.analyse();
    refreshKnobs();
    display.tick (r);
    for (auto& k : knobs) k.repaint();
    inputKnob.repaint(); outputKnob.repaint();
    inMeter.repaint(); outMeter.repaint();
    for (auto* f : foot) { f->blinkPhase = blink; f->repaint(); }
    for (auto* b : buttons) if (b->ledState) b->repaint();
    // the pedal is comparatively expensive to draw: only when its state changed
    const float pv = proc.expressionValue();
    const bool toe = proc.blockOn (bPfx);
    const auto label = pedal.targetLabel ? pedal.targetLabel() : juce::String();
    if (std::abs (pv - lastPedalValue) > 1.0e-4f || toe != lastPedalToe || label != lastPedalLabel)
    {
        lastPedalValue = pv; lastPedalToe = toe; lastPedalLabel = label;
        pedal.repaint();
    }
}

void OnyxRigEditor::pressButton (const juce::String& label)
{
    for (auto* b : buttons)
        if (b->text == label && b->onClick) { b->onClick(); return; }
    for (auto* f : foot)
        if (f->text == label && f->onPress) { f->onPress(); return; }
}

//==============================================================================
void OnyxRigEditor::showMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("PATCH");
    m.addItem ("Rename Patch...", [this] { renamePatch(); });
    m.addItem ("Initialize Patch", [this] { proc.initPatch(); showMessage ("PATCH INITIALIZED"); });
    m.addItem ("Reset Chain Order", [this]
    {
        proc.engine.setChain (defaultChainOrder());
        showMessage ("CHAIN RESET");
    });
    juce::PopupMenu list;
    for (int user = 0; user < 2; ++user)
    {
        juce::PopupMenu banks;
        const bool u = user == 1;
        for (int b = 0; b < proc.library.numBanks (u); ++b)
        {
            juce::PopupMenu slots;
            for (int s = 0; s < PatchLibrary::kSlotsPerBank; ++s)
            {
                const int idx = b * PatchLibrary::kSlotsPerBank + s;
                if (idx >= proc.library.numPatches (u)) break;
                slots.addItem (PatchLibrary::locationLabel (u, idx) + "  " + proc.library.nameOf (u, idx), true,
                               u == proc.isUserBank() && idx == proc.currentIndex(), [this, u, idx] { proc.selectPatch (u, idx); });
            }
            banks.addSubMenu ((u ? "U" : "P") + juce::String (b + 1).paddedLeft ('0', 2), slots);
        }
        list.addSubMenu (u ? "User Banks" : "Preset Banks", banks);
    }
    m.addSubMenu ("Patch List", list);
    m.addItem ("Import Patch...", [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Import patch", juce::File(), "*.onyxpatch;*.xml");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            if (fc.getResult().existsAsFile()) showMessage (proc.importPatch (fc.getResult()) ? "PATCH IMPORTED" : "IMPORT FAILED");
        });
    });
    m.addItem ("Export Patch...", [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Export patch", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                                       .getChildFile (proc.getPatchName() + ".onyxpatch"), "*.onyxpatch");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
        {
            if (fc.getResult() != juce::File()) showMessage (proc.exportPatch (fc.getResult().withFileExtension ("onyxpatch")) ? "PATCH EXPORTED" : "EXPORT FAILED");
        });
    });
    m.addSeparator();
    m.addSectionHeader ("CABINET");
    m.addItem ("Load User IR for AMP1...", [this] { chooseIr (0); });
    m.addItem ("Load User IR for AMP2...", [this] { chooseIr (1); });
    m.addItem ("Clear User IRs", [this] { proc.setUserIr (0, {}); proc.setUserIr (1, {}); showMessage ("USER IR CLEARED"); });
    m.addSeparator();
    m.addSectionHeader ("SYSTEM");
    const bool mute = proc.apvts.getRawParameterValue (gid::tunerMute)->load() >= 0.5f;
    m.addItem ("Tuner Mutes Output", true, mute, [this, mute] { proc.setParamNorm (gid::tunerMute, mute ? 0.0f : 1.0f); });
    const bool sync = proc.apvts.getRawParameterValue (gid::hostSync)->load() >= 0.5f;
    m.addItem ("Tempo Sync To Host", true, sync, [this, sync] { proc.setParamNorm (gid::hostSync, sync ? 0.0f : 1.0f); });
    m.addItem ("Window Size 100%", [this] { setSize (kWidth, kHeight); });
    m.addItem ("Window Size 75%", [this] { setSize (kWidth * 3 / 4, kHeight * 3 / 4); });
    m.addSeparator();
    m.addItem ("About Onyx Rig", []
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Onyx Rig " JUCE_STRINGIFY (ONYX_VERSION_STRING),
            "Guitar multi-effects processor\n(c) 2026 Onyx Audio - AGPL-3.0-or-later\n\n"
            "An independent product, not affiliated with Roland / BOSS. All amp, cabinet and effect "
            "models are original designs. Third-party licences: THIRD_PARTY_NOTICES.txt in the bundle.");
    });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (buttons[0]).withParentComponent (this));
}

void OnyxRigEditor::showWriteMenu()
{
    juce::PopupMenu m;
    const int cur = proc.isUserBank() ? proc.currentIndex() : 0;
    m.addSectionHeader ("WRITE \"" + proc.getPatchName() + "\" TO");
    m.addItem (PatchLibrary::locationLabel (true, cur) + "  (" + proc.library.nameOf (true, cur) + ")", [this, cur]
    {
        proc.writePatch (cur);
        showMessage ("WRITTEN TO " + PatchLibrary::locationLabel (true, cur));
    });
    juce::PopupMenu banks;
    for (int b = 0; b < PatchLibrary::kUserBanks; ++b)
    {
        juce::PopupMenu slots;
        for (int s = 0; s < PatchLibrary::kSlotsPerBank; ++s)
        {
            const int idx = b * PatchLibrary::kSlotsPerBank + s;
            slots.addItem (PatchLibrary::locationLabel (true, idx) + "  " + proc.library.nameOf (true, idx), [this, idx]
            {
                proc.writePatch (idx);
                showMessage ("WRITTEN TO " + PatchLibrary::locationLabel (true, idx));
            });
        }
        banks.addSubMenu ("U" + juce::String (b + 1).paddedLeft ('0', 2), slots);
    }
    m.addSubMenu ("Other User Slot", banks);
    m.addSeparator();
    m.addItem ("Rename First...", [this] { renamePatch(); });
    m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this));
}

void OnyxRigEditor::renamePatch()
{
    auto* w = new juce::AlertWindow ("Patch Name", "Up to 16 characters", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.getPatchName());
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
    {
        if (r == 1) proc.setPatchName (w->getTextEditorContents ("name"));
    }), true);
}

void OnyxRigEditor::chooseIr (int amp)
{
    chooser = std::make_unique<juce::FileChooser> ("Load impulse response for AMP" + juce::String (amp + 1), juce::File(), "*.wav;*.aif;*.aiff");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, amp] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        proc.setUserIr (amp, f);
        // switch that amp's cabinet to USER IR
        const int b = bAmp1 + amp;
        if (auto* spec = paramSpec (b, proc.blockType (b), 9))
            proc.setParamNorm (slotId (b, 9), spec->toNorm ((float) dsp::CabSettings::kUserIr));
        showMessage ("IR: " + f.getFileNameWithoutExtension().toUpperCase());
    });
}
