// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// OnyxTool - developer utility
//   OnyxTool icon <out-dir>        render Resources/Icon.svg to PNGs (+ .iconset)
//   OnyxTool render <out-dir>      render every factory patch with a synthetic guitar DI -> WAV + stats
//   OnyxTool amps                  level / brightness of every amp model (for calibration)
//   OnyxTool check                 tone stack / cabinet responses, aliasing, drive levels
//   OnyxTool snapshot <out.png>    render the editor to a PNG
//   OnyxTool uitest                drive the panel like a user and check the results
//   OnyxTool bench                 CPU benchmark of the heaviest patches
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "BinaryData.h"

using namespace juce;
namespace odsp = onyx::dsp;
using namespace onyx;

static int renderIcons (const File& outDir)
{
    auto drawable = Drawable::createFromImageData (BinaryData::Icon_svg, BinaryData::Icon_svgSize);
    if (! drawable) { std::cerr << "SVG parse failed\n"; return 1; }
    outDir.createDirectory();
    auto iconset = outDir.getChildFile ("OnyxRig.iconset");
    iconset.createDirectory();
    auto renderPng = [&] (int size, const File& f)
    {
        Image img (Image::ARGB, size, size, true);
        Graphics g (img);
        drawable->drawWithin (g, Rectangle<float> (0, 0, (float) size, (float) size), RectanglePlacement::centred, 1.0f);
        f.deleteFile();
        FileOutputStream os (f);
        PNGImageFormat().writeImageToStream (img, os);
    };
    for (int s : { 16, 32, 128, 256, 512 })
    {
        renderPng (s, iconset.getChildFile ("icon_" + String (s) + "x" + String (s) + ".png"));
        renderPng (s * 2, iconset.getChildFile ("icon_" + String (s) + "x" + String (s) + "@2x.png"));
    }
    renderPng (1024, outDir.getChildFile ("Icon_1024.png"));
    renderPng (512, outDir.getChildFile ("Icon_512.png"));
    std::cout << "icons written to " << outDir.getFullPathName() << "\n";
    return 0;
}

//==============================================================================
// Synthetic electric guitar DI: Karplus-Strong strings with pick position and pickup filtering
struct GuitarSynth
{
    struct Str { std::vector<float> buf; int pos = 0; float lp = 0, amp = 0; bool on = false; };
    double sr;
    Str strings[6];
    odsp::Rng rng;
    odsp::Biquad pickup;
    explicit GuitarSynth (double s) : sr (s) { pickup.peak (sr, 3200, 1.2, 4.0); }

    void pluck (int s, float freq, float vel)
    {
        auto& st = strings[s];
        const int len = std::max (2, (int) (sr / freq));
        st.buf.assign ((size_t) len, 0.0f);
        float lp = 0;
        const float bright = 0.35f + 0.5f * vel;
        for (int i = 0; i < len; ++i)
        {
            lp += (rng.next() - lp) * bright;
            st.buf[(size_t) i] = lp * vel;
        }
        // pick position comb (~1/5 of the string)
        const int comb = std::max (1, len / 5);
        for (int i = len - 1; i >= comb; --i) st.buf[(size_t) i] -= st.buf[(size_t) (i - comb)] * 0.9f;
        st.pos = 0; st.lp = 0; st.on = true; st.amp = 1.0f;
    }
    void mute (int s) { strings[s].amp = 0.0f; }

    float next()
    {
        float out = 0;
        for (auto& st : strings)
        {
            if (! st.on) continue;
            const int len = (int) st.buf.size();
            const int nxt = (st.pos + 1) % len;
            const float v = 0.5f * (st.buf[(size_t) st.pos] + st.buf[(size_t) nxt]) * (st.amp > 0.5f ? 0.9985f : 0.92f);
            st.buf[(size_t) st.pos] = v;
            st.pos = nxt;
            out += v;
        }
        return pickup.process (out) * 0.28f;
    }
};

static AudioBuffer<float> makeDi (double sr, double seconds)
{
    GuitarSynth gs (sr);
    const int total = (int) (sr * seconds);
    AudioBuffer<float> b (1, total);
    auto hz = [] (int midi) { return 440.0f * std::pow (2.0f, (midi - 69) / 12.0f); };
    struct Ev { double t; int string; int midi; float vel; bool mute; };
    std::vector<Ev> ev;
    // chords (E5 / A5 / D5 / C5 power chords, strummed) then a single-note line
    const int chords[4][3] = { { 40, 47, 52 }, { 45, 52, 57 }, { 50, 57, 62 }, { 48, 55, 60 } };
    for (int c = 0; c < 4; ++c)
        for (int k = 0; k < 2; ++k)
        {
            const double t = c * 1.0 + k * 0.5;
            for (int s = 0; s < 3; ++s) ev.push_back ({ t + s * 0.012, s, chords[c][s], 0.85f - 0.2f * k, false });
            for (int s = 0; s < 3; ++s) ev.push_back ({ t + 0.44, s, 0, 0, true });
        }
    const int line[] = { 64, 67, 69, 71, 74, 71, 69, 67, 69, 64, 62, 64 };
    for (int i = 0; i < 12; ++i) ev.push_back ({ 4.2 + i * 0.25, 3 + (i % 2), line[i], 0.8f, false });
    ev.push_back ({ 7.2, 3, 76, 0.9f, false });
    std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b2) { return a.t < b2.t; });
    size_t e = 0;
    for (int i = 0; i < total; ++i)
    {
        while (e < ev.size() && ev[e].t * sr <= i)
        {
            if (ev[e].mute) gs.mute (ev[e].string); else gs.pluck (ev[e].string, hz (ev[e].midi), ev[e].vel);
            ++e;
        }
        b.setSample (0, i, gs.next());
    }
    return b;
}

struct Stats { float peak = 0, rms = 0, centroid = 0; bool bad = false; };

static Stats stats (const AudioBuffer<float>& b, double sr)
{
    Stats s;
    double sum = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = b.getSample (c, i);
            if (! std::isfinite (v)) s.bad = true;
            s.peak = std::max (s.peak, std::abs (v));
            sum += (double) v * v;
        }
    s.rms = (float) std::sqrt (sum / (b.getNumChannels() * (double) b.getNumSamples()));
    // spectral centroid of channel 0 (FFT 8192 averaged over frames)
    juce::dsp::FFT fft (13);
    std::vector<float> data (16384), mag (4096, 0.0f);
    for (int start = 0; start + 8192 <= b.getNumSamples(); start += 8192)
    {
        std::fill (data.begin(), data.end(), 0.0f);
        for (int i = 0; i < 8192; ++i) data[(size_t) i] = b.getSample (0, start + i) * (0.5f - 0.5f * std::cos (2.0f * MathConstants<float>::pi * i / 8191.0f));
        fft.performFrequencyOnlyForwardTransform (data.data());
        for (int k = 0; k < 4096; ++k) mag[(size_t) k] += data[(size_t) k];
    }
    double num = 0, den = 0;
    for (int k = 1; k < 4096; ++k) { const double f = k * sr / 8192.0; num += f * mag[(size_t) k]; den += mag[(size_t) k]; }
    s.centroid = den > 0 ? (float) (num / den) : 0.0f;
    return s;
}

static void printStats (const String& name, const Stats& s)
{
    std::cout << name.paddedRight (' ', 24) << " peak " << String (Decibels::gainToDecibels (s.peak), 1).paddedLeft (' ', 6)
              << " dB  rms " << String (Decibels::gainToDecibels (s.rms), 1).paddedLeft (' ', 6) << " dB  centroid "
              << String (juce::roundToInt (s.centroid)).paddedLeft (' ', 5) << " Hz" << (s.bad ? "  ** NaN/Inf **" : "") << "\n";
}

static void settle (OnyxRigProcessor& proc, int block)
{
    // let the cabinet IR builders / background convolution loader finish
    AudioBuffer<float> buf (2, block);
    MidiBuffer midi;
    for (int k = 0; k < 30; ++k)
    {
        proc.engine.serviceMessageThread();
        buf.clear();
        proc.processBlock (buf, midi);
        Thread::sleep (8);
    }
}

static AudioBuffer<float> runPatch (OnyxRigProcessor& proc, const AudioBuffer<float>& di, double sr, int block)
{
    settle (proc, block);
    const int total = di.getNumSamples() + (int) (sr * 1.5);
    AudioBuffer<float> out (2, total), buf (2, block);
    MidiBuffer midi;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        buf.setSize (2, n, false, false, true);
        buf.clear();
        for (int i = 0; i < n; ++i)
            buf.setSample (0, i, pos + i < di.getNumSamples() ? di.getSample (0, pos + i) : 0.0f);
        proc.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, n);
    }
    return out;
}

static void writeWav (const File& f, const AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<OutputStream> os (f.createOutputStream());
    if (os == nullptr) return;
    auto opts = AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (b.getNumChannels()).withBitsPerSample (24);
    if (auto w = wav.createWriterFor (os, opts))
        w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

static int renderPatches (const File& outDir)
{
    outDir.createDirectory();
    const double sr = 48000.0; const int block = 256;
    const auto di = makeDi (sr, 8.0);
    writeWav (outDir.getChildFile ("00_DI.wav"), di, sr);
    printStats ("DI", stats (di, sr));
    OnyxRigProcessor proc;
    proc.setPlayConfigDetails (2, 2, sr, block);
    proc.prepareToPlay (sr, block);
    int bad = 0;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        if (auto* only = std::getenv ("ONYX_ONLY")) if (String (only).getIntValue() != i + 1) continue;
        proc.setCurrentProgram (i);
        // ONYX_SET="pfx_on=0,amp1_p1=0.7" overrides normalised parameter values (for A/B checks)
        if (auto* ov = std::getenv ("ONYX_SET"))
            for (auto& kv : StringArray::fromTokens (ov, ",", ""))
                proc.setParamNorm (kv.upToFirstOccurrenceOf ("=", false, false), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
        proc.engine.reset();
        auto out = runPatch (proc, di, sr, block);
        const auto s = stats (out, sr);
        printStats (String (i + 1).paddedLeft ('0', 2) + " " + proc.library.nameOf (false, i), s);
        if (s.bad || s.peak > 3.9f || s.rms < 1.0e-4f) ++bad;
        writeWav (outDir.getChildFile (String (i + 1).paddedLeft ('0', 2) + "_" + proc.library.nameOf (false, i).replaceCharacter (' ', '_') + ".wav"), out, sr);
    }
    std::cout << (bad ? String (bad) + " patch(es) look wrong\n" : String ("all patches OK\n"));
    return bad ? 1 : 0;
}

static int ampSurvey()
{
    const double sr = 48000.0; const int block = 256;
    const auto di = makeDi (sr, 8.0);
    OnyxRigProcessor proc;
    proc.setPlayConfigDetails (2, 2, sr, block);
    proc.prepareToPlay (sr, block);
    for (int gain : { 20, 50, 80 })
    {
        std::cout << "--- GAIN " << gain << "\n";
        for (int m = 0; m < odsp::AmpChannel::kNumModels; ++m)
        {
            proc.applyPatch (patch::makeInit());
            proc.setParamNorm (onId (bNs), 0.0f);
            proc.setBlockType (bAmp1, m);
            proc.setParamNorm (slotId (bAmp1, 0), gain / 100.0f);
            if (std::getenv ("ONYX_DI")) proc.setParamNorm (slotId (bAmp1, 9), paramSpec (bAmp1, m, 9)->toNorm (9.0f));
            proc.engine.reset();
            auto out = runPatch (proc, di, sr, block);
            printStats (blockInfo (bAmp1).types[(size_t) m], stats (out, sr));
        }
    }
    return 0;
}


//==============================================================================
static float bandDb (const std::vector<float>& mag, double sr, int N, double f)
{
    const int k = juce::jlimit (1, N / 2 - 1, (int) std::round (f * N / sr));
    return Decibels::gainToDecibels (mag[(size_t) k] + 1.0e-9f);
}

static int dspCheck()
{
    const double sr = 48000.0;
    int problems = 0;
    // 1. tone stacks
    std::cout << "TONE STACKS (dB at 100 / 400 / 1k / 3k / 8k Hz)\n";
    const char* names[] = { "fender", "marshall", "vox", "modern", "mark" };
    const odsp::ToneStack::Components comps[] = { odsp::ToneStack::fender(), odsp::ToneStack::marshall(), odsp::ToneStack::vox(),
                                                  odsp::ToneStack::modern(), odsp::ToneStack::mark() };
    for (int i = 0; i < 5; ++i)
    {
        odsp::ToneStack ts;
        ts.setComponents (comps[i]);
        for (auto set : { std::array<double, 3> { 0.5, 0.5, 0.5 }, std::array<double, 3> { 1.0, 0.0, 1.0 }, std::array<double, 3> { 0.0, 1.0, 0.0 } })
        {
            String line = String (names[i]).paddedRight (' ', 9) + " T" + String (set[0], 1) + " M" + String (set[1], 1) + " B" + String (set[2], 1) + " :";
            for (double f : { 100.0, 400.0, 1000.0, 3000.0, 8000.0 })
            {
                const double db = 20.0 * std::log10 (ts.magnitudeAt (f, set[0], set[1], set[2]));
                if (! std::isfinite (db) || db < -45 || db > 20) ++problems;
                line << String (db, 1).paddedLeft (' ', 7);
            }
            std::cout << line << "\n";
        }
    }
    // 2. cabinets
    std::cout << "\nCABINETS (dynamic mic, pos 30, dist 10; dB at 80 / 200 / 1k / 2.5k / 5k / 10k Hz)\n";
    const int N = 16384;
    for (int c = 0; c < odsp::CabSettings::kNumBuiltIn; ++c)
    {
        odsp::CabSettings cs; cs.cab = c; cs.room = 0;
        auto ir = odsp::Cabinet::buildIr (cs, sr);
        std::vector<float> data ((size_t) N * 2, 0.0f);
        for (int i = 0; i < std::min (N, ir.getNumSamples()); ++i) data[(size_t) i] = ir.getSample (0, i);
        juce::dsp::FFT fft (14);
        fft.performFrequencyOnlyForwardTransform (data.data());
        String line = String (paramSpec (bAmp1, 0, 9)->choices[(size_t) c]).paddedRight (' ', 12) + ":";
        for (double f : { 80.0, 200.0, 1000.0, 2500.0, 5000.0, 10000.0 })
            line << String (bandDb (data, sr, N, f), 1).paddedLeft (' ', 7);
        std::cout << line << "   (" << ir.getNumSamples() << " taps)\n";
    }
    // 3. aliasing: 3.7 kHz sine through the hottest amp, energy away from harmonics
    std::cout << "\nALIASING (3.7 kHz sine, -6 dBFS, amp only, no cab): non-harmonic energy relative to total\n";
    for (int m : { 4, 8, 10 })
    {
        odsp::AmpChannel amp;
        amp.prepare (sr, 512);
        odsp::AmpParams p; p.type = m; p.gain = 0.9f;
        amp.setParams (p);
        odsp::CabSettings cs; cs.cab = odsp::CabSettings::kOff;
        amp.setCab (cs);
        amp.cabinet().service();
        const int len = N + 8192;
        std::vector<float> x ((size_t) len);
        const double f0 = 3700.0;
        for (int i = 0; i < len; ++i) x[(size_t) i] = 0.5f * (float) std::sin (2.0 * M_PI * f0 * i / sr);
        for (int i = 0; i < len; i += 512) amp.process (x.data() + i, std::min (512, len - i));
        std::vector<float> data ((size_t) N * 2, 0.0f);
        for (int i = 0; i < N; ++i) data[(size_t) i] = x[(size_t) (8192 + i)] * (0.5f - 0.5f * std::cos (2.0f * MathConstants<float>::pi * i / (N - 1)));
        juce::dsp::FFT fft (14);
        fft.performFrequencyOnlyForwardTransform (data.data());
        double harm = 0, other = 0;
        for (int k = 2; k < N / 2; ++k)
        {
            const double f = k * sr / N;
            const double e = (double) data[(size_t) k] * data[(size_t) k];
            const double ratio = f / f0;
            const bool isHarm = std::abs (ratio - std::round (ratio)) * f0 < 40.0;
            (isHarm ? harm : other) += e;
        }
        const double db = 10.0 * std::log10 (other / (harm + other) + 1e-20);
        if (db > -40.0) ++problems;
        std::cout << String (blockInfo (bAmp1).types[(size_t) m]).paddedRight (' ', 14) << String (db, 1) << " dB\n";
    }
    // 4. drive pedals with the guitar DI: output vs input RMS at drive 50, level 0 dB
    std::cout << "\nDRIVES (guitar DI, drive 50, level 0 dB): output - input RMS\n";
    const auto di = makeDi (sr, 8.0);
    const auto inSt = stats (di, sr);
    for (int t = 0; t < odsp::Drive::kNumTypes; ++t)
    {
        odsp::Drive d;
        d.prepare (sr, 256);
        odsp::DriveParams dp; dp.type = t; dp.drive = 0.5f;
        d.setParams (dp);
        AudioBuffer<float> buf (2, di.getNumSamples());
        buf.clear();
        buf.copyFrom (0, 0, di, 0, 0, di.getNumSamples());
        for (int i = 0; i + 256 <= buf.getNumSamples(); i += 256) d.process (buf.getWritePointer (0) + i, buf.getWritePointer (1) + i, 256, false);
        AudioBuffer<float> mono (1, buf.getNumSamples());
        mono.copyFrom (0, 0, buf, 0, 0, buf.getNumSamples());
        const auto st = stats (mono, sr);
        std::cout << String (blockInfo (bOd1).types[(size_t) t]).paddedRight (' ', 14)
                  << String (Decibels::gainToDecibels (st.rms) - Decibels::gainToDecibels (inSt.rms), 1).paddedLeft (' ', 6) << " dB   centroid "
                  << juce::roundToInt (st.centroid) << " Hz\n";
    }
    // 5. tuner accuracy on guitar-string fundamentals (sawtooth-ish tone with harmonics)
    std::cout << "\nTUNER\n";
    for (double hz : { 82.41, 110.0, 146.83, 196.0, 246.94, 329.63, 440.0 * std::pow (2.0, 7.0 / 1200.0) })
    {
        odsp::Tuner tu;
        tu.prepare (sr);
        std::vector<float> x (24000);
        for (int i = 0; i < 24000; ++i)
        {
            double v = 0;
            for (int h = 1; h <= 6; ++h) v += std::sin (2.0 * M_PI * hz * h * i / sr) / h;
            x[(size_t) i] = 0.2f * (float) v;
        }
        tu.push (x.data(), (int) x.size());
        const auto r = tu.analyse();
        const double expectMidi = 69.0 + 12.0 * std::log2 (hz / 440.0);
        const double err = r.valid ? (r.note + r.cents / 100.0 - expectMidi) * 100.0 : 999.0;
        if (std::abs (err) > 2.0) ++problems;
        std::cout << String (hz, 2).paddedLeft (' ', 8) << " Hz -> " << (r.valid ? String (odsp::Tuner::noteName (r.note)) + String (r.note / 12 - 1) : String ("--"))
                  << "  " << String (r.cents, 1) << " c   (error " << String (err, 2) << " c)\n";
    }
    std::cout << (problems ? String (problems) + " problem(s)\n" : String ("DSP checks OK\n"));
    return problems ? 1 : 0;
}

static int snapshot (const File& outFile)
{
    OnyxRigProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 256);
    proc.prepareToPlay (48000.0, 256);
    if (auto* p = std::getenv ("ONYX_PATCH")) proc.setCurrentProgram (String (p).getIntValue() - 1);
    std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
    ed->setSize (OnyxRigEditor::kWidth, OnyxRigEditor::kHeight);
    if (std::getenv ("ONYX_TUNER")) proc.setParamNorm (gid::tuner, 1.0f);
    MessageManager::getInstance()->runDispatchLoopUntil (150);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    outFile.deleteFile();
    FileOutputStream os (outFile);
    PNGImageFormat().writeImageToStream (img, os);
    std::cout << "snapshot: " << outFile.getFullPathName() << "\n";
    return 0;
}

static int uitest()
{
    OnyxRigProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 256);
    proc.prepareToPlay (48000.0, 256);
    std::unique_ptr<AudioProcessorEditor> edBase (proc.createEditor());
    auto* ed = dynamic_cast<OnyxRigEditor*> (edBase.get());
    int fails = 0;
    auto check = [&] (bool ok, const String& what) { std::cout << (ok ? "  ok   " : "  FAIL ") << what << "\n"; if (! ok) ++fails; };

    proc.selectPatch (false, 0);
    check (proc.getPatchName() == "CRYSTAL CHORUS", "factory patch 1 loads");
    ed->pressButton (juce::CharPointer_UTF8 ("BANK \xe2\x96\xb2"));
    check (proc.pendingBank() == 1, "BANK UP arms bank 2");
    ed->pressButton ("3");
    check (proc.currentIndex() == 6 && proc.getPatchName() == "PLEXI CRUNCH", "number 3 selects P02-3");
    const bool od2 = proc.blockOn (bOd2);
    ed->pressButton ("CTL 1");
    check (proc.blockOn (bOd2) != od2, "CTL1 toggles OD2");
    ed->selection().node = nAmp; ed->selection().ampSide = 0;
    const int t = proc.blockType (bAmp1);
    ed->pressButton (juce::CharPointer_UTF8 ("TYPE \xe2\x96\xb6"));
    check (proc.blockType (bAmp1) == t + 1, "TYPE > changes the amp model (" + String (t) + " -> " + String (proc.blockType (bAmp1)) + ")");
    const auto before = proc.getChain();
    ed->pressButton (juce::CharPointer_UTF8 ("MOVE \xe2\x97\x80"));
    check (proc.getChain() != before, "MOVE < reorders the chain");
    ed->stepEncoder (1);
    check (ed->selection().node == nAmp && ed->selection().ampSide == 1, "encoder steps AMP1 -> AMP2");
    ed->pressButton ("ON/OFF");
    check (proc.blockOn (bAmp2), "ON/OFF switches AMP2 on");
    proc.setExpression (0.25f);
    check (std::abs (proc.expressionValue() - 0.25f) < 0.01f, "expression pedal drives FV");
    proc.setPatchName ("my test");
    check (proc.isEdited() && proc.getPatchName() == "MY TEST", "rename marks edited");
    // state round trip
    MemoryBlock mb;
    proc.getStateInformation (mb);
    OnyxRigProcessor other;
    other.setStateInformation (mb.getData(), (int) mb.getSize());
    check (other.getPatchName() == "MY TEST" && other.getChain() == proc.getChain() && other.blockOn (bAmp2), "state save / restore");
    std::cout << (fails ? String (fails) + " UI check(s) failed\n" : String ("all UI checks passed\n"));
    return fails ? 1 : 0;
}

static int bench()
{
    const double sr = 48000.0; const int block = 128;
    const auto di = makeDi (sr, 8.0);
    OnyxRigProcessor proc;
    proc.setPlayConfigDetails (2, 2, sr, block);
    proc.prepareToPlay (sr, block);
    for (int p : { 16, 17, 20 })
    {
        proc.setCurrentProgram (p - 1);
        settle (proc, block);
        AudioBuffer<float> buf (2, block);
        MidiBuffer midi;
        const auto t0 = Time::getMillisecondCounterHiRes();
        for (int pos = 0; pos + block <= di.getNumSamples(); pos += block)
        {
            buf.clear();
            buf.copyFrom (0, 0, di, 0, pos, block);
            proc.processBlock (buf, midi);
        }
        const double ms = Time::getMillisecondCounterHiRes() - t0;
        std::cout << proc.library.nameOf (false, p - 1).paddedRight (' ', 20) << " " << String (8000.0 / ms, 1) << "x realtime ("
                  << String (100.0 * ms / 8000.0, 1) << "% of one core)\n";
    }
    return 0;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::cout << "usage: OnyxTool icon|render|amps|check|snapshot|uitest|bench [path]\n"; return 1; }
    const String cmd (argv[1]);
    const File arg = argc > 2 ? File::getCurrentWorkingDirectory().getChildFile (argv[2]) : File::getCurrentWorkingDirectory();
    if (cmd == "icon") return renderIcons (arg);
    if (cmd == "render") return renderPatches (arg);
    if (cmd == "amps") return ampSurvey();
    if (cmd == "check") return dspCheck();
    if (cmd == "snapshot") return snapshot (arg);
    if (cmd == "uitest") return uitest();
    if (cmd == "bench") return bench();
    std::cout << "unknown command\n";
    return 1;
}
