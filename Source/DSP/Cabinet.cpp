// Onyx Rig - guitar multi-effects processor
// Copyright (c) 2026 Onyx Audio
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Cabinet.h"
#include <complex>

namespace onyx::dsp
{
namespace
{
using cd = std::complex<double>;

void fft (std::vector<cd>& a, bool inverse)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = 2.0 * M_PI / (double) len * (inverse ? 1.0 : -1.0);
        const cd wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            cd w (1.0, 0.0);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const cd u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
    if (inverse)
        for (auto& x : a) x /= (double) n;
}

double biquadMagDb (const Biquad& q, double w)
{
    const cd z1 = std::polar (1.0, -w), z2 = z1 * z1;
    const cd num = (double) q.b0 + (double) q.b1 * z1 + (double) q.b2 * z2;
    const cd den = 1.0 + (double) q.a1 * z1 + (double) q.a2 * z2;
    return 20.0 * std::log10 (std::max (1e-12, std::abs (num / den)));
}

struct Peak { double f, q, db; };
struct SpeakerDef
{
    double lowHz, lowQ, resHz, resQ, resDb, hiHz;
    int hiOrder;
    std::vector<Peak> peaks;
    double openDipHz, openDipDb;   // 0 = closed back
    uint32_t seed;
};

const SpeakerDef& speaker (int i)
{
    static const SpeakerDef defs[CabSettings::kNumBuiltIn] = {
        { 85, 0.60, 115, 2.0, 3.0, 5200, 4, { { 1200, 1.2, 2.0 }, { 2600, 2.0, 3.0 }, { 450, 1.0, -1.5 } }, 180, -3.0, 11 },   // 1x12 open
        { 75, 0.65, 105, 2.0, 3.0, 6500, 4, { { 3200, 1.5, 3.5 }, { 800, 1.0, -2.0 }, { 1800, 2.0, 1.5 } }, 160, -2.5, 23 },   // 2x12 open
        { 90, 0.65, 120, 2.2, 3.5, 5600, 4, { { 3000, 1.8, 4.5 }, { 1100, 1.5, 1.5 }, { 500, 1.0, -2.0 } }, 170, -2.5, 37 },   // 2x12 blue
        { 80, 0.70, 130, 1.8, 3.0, 4800, 4, { { 1100, 1.2, 3.0 }, { 2400, 2.0, 2.0 }, { 350, 1.0, 1.0 } }, 200, -2.0, 41 },    // 4x10 tweed
        { 70, 0.85, 95, 2.5, 4.5, 4600, 4, { { 1700, 1.5, 3.0 }, { 2700, 2.5, 2.0 }, { 600, 1.0, -1.5 } }, 0, 0, 53 },         // 4x12 green
        { 72, 0.85, 100, 2.5, 4.5, 5200, 4, { { 2300, 1.5, 4.5 }, { 1200, 2.0, -2.5 }, { 3800, 3.0, 2.0 }, { 650, 1.2, 1.0 } }, 0, 0, 67 }, // V-30
        { 65, 0.90, 85, 2.8, 5.0, 5400, 5, { { 2100, 1.4, 3.5 }, { 800, 1.5, -3.0 }, { 4000, 3.0, 2.5 } }, 0, 0, 79 },        // 4x12 modern
        { 95, 0.75, 130, 2.0, 3.5, 5000, 4, { { 1500, 1.3, 2.5 }, { 3000, 2.0, 2.5 }, { 400, 1.0, -1.5 } }, 0, 0, 97 },       // 1x12 closed
    };
    return defs[juce::jlimit (0, CabSettings::kNumBuiltIn - 1, i)];
}

/** magnitude (dB) of the whole speaker + mic chain at angular frequency w (rad/sample) */
struct MagModel
{
    std::vector<Biquad> sections;
    void add (const Biquad& b) { sections.push_back (b); }
    double db (double w) const
    {
        double s = 0;
        for (auto& b : sections) s += biquadMagDb (b, w);
        return s;
    }
};
} // namespace

//==============================================================================
juce::AudioBuffer<float> Cabinet::buildIr (const CabSettings& s, double fs)
{
    const auto& sp = speaker (s.cab);
    const double pos = juce::jlimit (0.0, 1.0, (double) s.pos);
    const double dist = juce::jlimit (0.0, 1.0, (double) s.dist);
    const double room = juce::jlimit (0.0, 1.0, (double) s.room);

    MagModel m;
    Biquad b;
    // enclosure / cone low end
    b.highPass (fs, sp.lowHz, sp.lowQ); m.add (b);
    b.peak (fs, sp.resHz, sp.resQ, sp.resDb); m.add (b);
    if (sp.openDipHz > 0) { b.peak (fs, sp.openDipHz, 1.4, sp.openDipDb); m.add (b); }
    for (auto& p : sp.peaks) { b.peak (fs, p.f, p.q, p.db); m.add (b); }

    // cone roll-off, moved by the mic position (cap centre = brightest)
    const double hi = sp.hiHz * juce::jmap (pos, 1.08, 0.55);
    b.lowPass (fs, hi, 0.54); m.add (b);
    b.lowPass (fs, hi, 1.31); m.add (b);
    if (sp.hiOrder > 4) { b.lowPass (fs, hi * 1.2, 0.7); m.add (b); }
    b.lowPass (fs, std::min (fs * 0.45, hi * 1.6), 0.8); m.add (b);           // steep top above break-up
    b.lowPass (fs, std::min (fs * 0.45, hi * 1.6), 0.8); m.add (b);
    b.peak (fs, 3800, 1.5, 3.5 * std::pow (1.0 - pos, 2.0)); m.add (b);       // cap "fizz" when on axis
    b.peak (fs, 2200, 1.0, -2.5 * pos); m.add (b);                            // off-axis presence loss

    // microphone
    double proximity = 0;
    switch (s.mic)
    {
        case 0: b.peak (fs, 4800, 1.2, 3.0); m.add (b); b.lowPass (fs, 13000, 0.7); m.add (b);
                b.highPass (fs, 55, 0.7); m.add (b); proximity = 5.0; break;                          // dynamic
        case 1: b.peak (fs, 4200, 0.6, 3.0); m.add (b); b.lowShelf (fs, 220, 0.7, -2.5); m.add (b);
                b.lowPass (fs, 15000, 0.7); m.add (b); proximity = 3.0; break;                       // dynamic, bright
        case 2: b.highShelf (fs, 9000, 0.7, 1.5); m.add (b); proximity = 2.5; break;                 // condenser
        default: b.highShelf (fs, 5000, 0.5, -5.0); m.add (b); b.peak (fs, 900, 0.8, 1.0); m.add (b);
                 proximity = 7.0; break;                                                              // ribbon
    }
    b.lowShelf (fs, 160, 0.7, proximity * std::pow (1.0 - dist, 2.0)); m.add (b);
    b.highShelf (fs, 8000, 0.7, -3.0 * dist); m.add (b);

    // irregular cone break-up (deterministic per cabinet)
    Rng rng; rng.s = sp.seed * 2654435761u;
    for (int i = 0; i < 7; ++i)
    {
        const double f = 1200.0 * std::pow (6.0, 0.5 + 0.5 * rng.next());
        const double q = 4.0 + 3.0 * (1.0 + rng.next());
        const double g = 1.8 * rng.next();
        b.peak (fs, f, q, g); m.add (b);
    }

    // ---- minimum-phase IR from the magnitude (real cepstrum) -------------------------
    int N = 8192;
    while (N < (int) (fs * 0.17)) N <<= 1;
    std::vector<double> magDb ((size_t) N / 2 + 1);
    for (int k = 0; k <= N / 2; ++k)
        magDb[(size_t) k] = m.db (std::max (1e-6, 2.0 * M_PI * k / N));

    // normalise the 300 Hz .. 3 kHz average to 0 dB
    double acc = 0; int cnt = 0;
    for (int k = 0; k <= N / 2; ++k)
    {
        const double f = fs * k / N;
        if (f >= 300 && f <= 3000) { acc += magDb[(size_t) k]; ++cnt; }
    }
    const double norm = cnt ? acc / cnt : 0.0;

    std::vector<cd> c ((size_t) N);
    for (int k = 0; k < N; ++k)
    {
        const int kk = k <= N / 2 ? k : N - k;
        const double db = std::max (-120.0, magDb[(size_t) kk] - norm);
        c[(size_t) k] = cd (db * (std::log (10.0) / 20.0), 0.0);
    }
    fft (c, true);                         // real cepstrum
    for (int k = 1; k < N / 2; ++k) c[(size_t) k] *= 2.0;
    for (int k = N / 2 + 1; k < N; ++k) c[(size_t) k] = 0.0;
    fft (c, false);
    for (auto& v : c) v = std::exp (v);
    fft (c, true);                         // minimum-phase impulse response

    const int cabLen = juce::roundToInt (fs * 0.045);
    std::vector<double> h ((size_t) cabLen);
    for (int i = 0; i < cabLen; ++i)
    {
        const double fadeStart = cabLen * 0.6;
        const double w = i < fadeStart ? 1.0 : 0.5 * (1.0 + std::cos (M_PI * (i - fadeStart) / (cabLen - fadeStart)));
        h[(size_t) i] = c[(size_t) i].real() * w;
    }

    // ---- mic distance (floor bounce) and room ----------------------------------------
    const int roomLen = room > 0.005 ? juce::roundToInt (fs * (0.06 + 0.22 * room)) : 0;
    const int bounce = juce::roundToInt (fs * (0.0012 + 0.0045 * dist));
    std::vector<double> path ((size_t) std::max (roomLen, bounce + 1) + 1, 0.0);
    path[0] = 1.0;
    path[(size_t) bounce] += 0.12 + 0.30 * dist;
    if (roomLen > 0)
    {
        Rng nz; nz.s = 0xC0FFEEu + (uint32_t) s.cab;
        const double t60 = 0.12 + 0.35 * room;
        const double gain = 0.10 * room;
        double lp = 0, lpc = std::exp (-2.0 * M_PI * 5000.0 / fs);
        const int pre = juce::roundToInt (fs * 0.004);
        // a few early reflections, then a diffuse decaying tail
        static const double er[] = { 0.0071, 0.0113, 0.0167, 0.0212, 0.0293 };
        for (int i = 0; i < 5; ++i)
        {
            const int d = juce::roundToInt (er[i] * fs * (0.7 + 0.6 * room));
            if (d < (int) path.size()) path[(size_t) d] += (0.18 - 0.025 * i) * room * (i % 2 ? -1.0 : 1.0);
        }
        for (int i = pre; i < roomLen; ++i)
        {
            const double t = (i - pre) / fs;
            const double env = std::exp (-6.9 * t / t60) * std::min (1.0, (i - pre) / (fs * 0.01));
            lp = lp * lpc + (1.0 - lpc) * nz.next();
            path[(size_t) i] += gain * env * lp * 3.0;
        }
    }

    // convolve cab with the path via FFT
    const int outLen = cabLen + (int) path.size() - 1;
    int M = 1;
    while (M < outLen) M <<= 1;
    std::vector<cd> A ((size_t) M), B ((size_t) M);
    for (int i = 0; i < cabLen; ++i) A[(size_t) i] = h[(size_t) i];
    for (size_t i = 0; i < path.size(); ++i) B[i] = path[i];
    fft (A, false); fft (B, false);
    for (int i = 0; i < M; ++i) A[(size_t) i] *= B[(size_t) i];
    fft (A, true);

    juce::AudioBuffer<float> ir (1, outLen);
    for (int i = 0; i < outLen; ++i)
        ir.setSample (0, i, (float) A[(size_t) i].real());
    return ir;
}

//==============================================================================
Cabinet::Cabinet() = default;

void Cabinet::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxBlockSize = maxBlock;
    conv.prepare ({ sr, (juce::uint32) maxBlock, 1 });
    builtVersion = 0;          // force a rebuild for the new rate
    prepared = true;
}

void Cabinet::reset() { conv.reset(); }

void Cabinet::request (const CabSettings& s) noexcept
{
    const int p = juce::roundToInt (s.pos * 100.0f), d = juce::roundToInt (s.dist * 100.0f), r = juce::roundToInt (s.room * 100.0f);
    if (s.cab != reqCab.load (std::memory_order_relaxed) || s.mic != reqMic.load (std::memory_order_relaxed)
        || p != reqPos.load (std::memory_order_relaxed) || d != reqDist.load (std::memory_order_relaxed)
        || r != reqRoom.load (std::memory_order_relaxed))
    {
        reqCab = s.cab; reqMic = s.mic; reqPos = p; reqDist = d; reqRoom = r;
        reqVersion.fetch_add (1);
    }
}

void Cabinet::setUserIr (const juce::File& f)
{
    {
        const juce::SpinLock::ScopedLockType sl (userLock);
        userIr = f;
    }
    userChanged = true;
}

juce::File Cabinet::getUserIr() const
{
    const juce::SpinLock::ScopedLockType sl (userLock);
    return userIr;
}

bool Cabinet::service()
{
    if (! prepared) return false;
    const uint32_t v = reqVersion.load();
    const int cab = reqCab.load();
    const bool userDirty = userChanged.exchange (false);
    if (v == builtVersion && ! (userDirty && cab == CabSettings::kUserIr))
        return false;
    builtVersion = v;

    if (cab == CabSettings::kOff) { active = false; return false; }

    if (cab == CabSettings::kUserIr)
    {
        const auto f = getUserIr();
        if (! f.existsAsFile()) { active = false; return false; }
        if (f != loadedUserIr || userDirty || ! active)
        {
            conv.loadImpulseResponse (f, juce::dsp::Convolution::Stereo::no, juce::dsp::Convolution::Trim::yes, 0,
                                      juce::dsp::Convolution::Normalise::yes);
            loadedUserIr = f;
        }
        active = true;
        return true;
    }

    CabSettings s;
    s.cab = cab; s.mic = reqMic.load();
    s.pos = (float) reqPos.load() / 100.0f; s.dist = (float) reqDist.load() / 100.0f; s.room = (float) reqRoom.load() / 100.0f;
    auto ir = buildIr (s, sr);
    conv.loadImpulseResponse (std::move (ir), sr, juce::dsp::Convolution::Stereo::no, juce::dsp::Convolution::Trim::no,
                              juce::dsp::Convolution::Normalise::no);
    loadedUserIr = juce::File();
    active = true;
    return true;
}

void Cabinet::process (float* data, int n) noexcept
{
    const bool on = active.load (std::memory_order_relaxed);
    // short crossfade between DI and cabinet when the cab is switched on/off
    const float target = on ? 1.0f : 0.0f;
    if (! on && fade <= 0.0f) return;
    if (on && fade >= 1.0f)
    {
        float* ch[] = { data };
        juce::dsp::AudioBlock<float> blk (ch, 1, (size_t) n);
        conv.process (juce::dsp::ProcessContextReplacing<float> (blk));
        return;
    }
    float dry[512];
    for (int start = 0; start < n; start += 512)
    {
        const int len = std::min (512, n - start);
        std::copy (data + start, data + start + len, dry);
        float* ch[] = { data + start };
        juce::dsp::AudioBlock<float> blk (ch, 1, (size_t) len);
        conv.process (juce::dsp::ProcessContextReplacing<float> (blk));
        const float step = 1.0f / (0.01f * (float) sr);
        for (int i = 0; i < len; ++i)
        {
            fade = target > fade ? std::min (1.0f, fade + step) : std::max (0.0f, fade - step);
            data[start + i] = dry[i] + (data[start + i] - dry[i]) * fade;
        }
    }
}

} // namespace onyx::dsp
