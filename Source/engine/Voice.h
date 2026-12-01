// One organ voice: nine tonewheel-style sines at the drawbar footages, a key click, a
// percussion harmonic and a gate envelope. The footages above 8' use equal-tempered
// ratios like a real tonewheel generator, so the 5 1/3' and 2 2/3' fifths sit 2 cents
// flat and the 1 3/5' third 14 cents sharp, which gives the slow beating of a real organ.
#pragma once

#include "Dsp.h"
#include "Params.h"

namespace bo
{
// Frequency ratios to the played note (8'), in drawbar order.
inline const std::array<double, kNumBars>& barRatios()
{
    static const std::array<double, kNumBars> r {
        0.5,                       // 16'
        std::pow (2.0, 7.0 / 12),  // 5 1/3'
        1.0,                       // 8'
        2.0,                       // 4'
        std::pow (2.0, 19.0 / 12), // 2 2/3'
        4.0,                       // 2'
        std::pow (2.0, 28.0 / 12), // 1 3/5'
        std::pow (2.0, 31.0 / 12), // 1 1/3'
        8.0                        // 1'
    };
    return r;
}

inline const char* barFootage (int i)
{
    static const char* f[kNumBars] = { "16'", "5 1/3'", "8'", "4'", "2 2/3'", "2'", "1 3/5'", "1 1/3'", "1'" };
    return f[std::clamp (i, 0, kNumBars - 1)];
}

// Drawbar position 0..8 to linear gain: 8 = 0 dB, each notch -3 dB, 0 = off.
inline float drawbarGain (int pos)
{
    return pos <= 0 ? 0.0f : std::pow (10.0f, -3.0f * (float) (8 - std::min (pos, 8)) / 20.0f);
}

struct VoiceSettings
{
    std::array<float, kNumBars> bars {};   // linear gains
    float click = 0.4f;
    float perc = 0.5f;
    int percBar = 3;                        // index into the drawbars: 3 = 4' (2nd), 4 = 2 2/3' (3rd)
    float percCoef = 0.999f;                // per-sample decay
    float relCoef = 0.999f;                 // per-sample release
};

struct Voice
{
    int note = -1;
    bool gate = false;          // key or bubble gate open
    bool accent = true;         // feeds the spring send when Send Accents Only is on
    float amp = 0, target = 0;  // gate envelope
    float level = 1;            // velocity x step level
    int gateLeft = -1;          // samples until a bubble hit closes (-1 = held by the key)
    uint32_t age = 0;
    std::array<double, kNumBars> phase {}, inc {};
    float perc = 0, clickEnv = 0, clickAmt = 0;
    Svf clickBp;
    Rng rng { 1 };
    double fs = 48000;

    bool active() const { return note >= 0; }

    void start (int midiNote, float lvl, double sampleRate, uint32_t order, const VoiceSettings& s, bool retrigger)
    {
        fs = sampleRate;
        const bool fresh = note != midiNote || amp < 1e-4f;
        note = midiNote;
        level = lvl;
        gate = true;
        target = 1.0f;
        age = order;
        const double f0 = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
        for (int i = 0; i < kNumBars; ++i)
        {
            inc[(size_t) i] = f0 * barRatios()[(size_t) i] / fs;
            if (fresh) phase[(size_t) i] = 0.137 * i + 0.01 * (midiNote % 7);   // free-running wheels: no phase lock between harmonics
        }
        if (fresh || retrigger) perc = 1.0f;
        rng = Rng ((uint64_t) midiNote * 7919u + order);
        clickBp.reset();
        clickBp.set (fs, 2600.0 + 90.0 * (midiNote % 12), 1.1);
        clickEnv = 1.0f;
        clickAmt = s.click;
    }

    void release (const VoiceSettings& s)
    {
        if (! gate) return;
        gate = false;
        target = 0.0f;
        gateLeft = -1;
        clickEnv = 0.35f;      // the softer contact noise when the key comes up
        clickAmt = s.click;
    }

    void kill() { note = -1; amp = 0; gate = false; gateLeft = -1; }

    // Adds this voice into `out` (and the send sum when it counts). Returns false when it went idle.
    bool render (float* out, float* send, int n, const VoiceSettings& s,
                 const std::array<float, kNumBars>& barsFrom, bool sendAll)
    {
        if (note < 0) return false;
        const auto& tab = sine();
        const float attackStep = (float) (1.0 / (0.0006 * fs));          // 0.6 ms: the contacts close fast
        const float clickDecay = (float) std::exp (-1.0 / (0.0012 * fs));
        const double nyq = 0.45;
        std::array<float, kNumBars> g0 {}, dg {};
        for (int i = 0; i < kNumBars; ++i)
        {
            const double hz = inc[(size_t) i];
            const float fold = hz >= nyq ? 0.0f : (hz > 0.4 ? (float) ((nyq - hz) / 0.05) : 1.0f);
            g0[(size_t) i] = barsFrom[(size_t) i] * fold;
            dg[(size_t) i] = (s.bars[(size_t) i] * fold - g0[(size_t) i]) / (float) std::max (1, n);
        }
        const float percG = s.perc * 0.9f;
        const int pb = std::clamp (s.percBar, 0, kNumBars - 1);
        const float percFold = inc[(size_t) pb] >= nyq ? 0.0f : 1.0f;
        const bool toSend = sendAll || accent;

        for (int k = 0; k < n; ++k)
        {
            if (gateLeft > 0 && --gateLeft == 0) release (s);

            if (target > amp) amp = std::min (target, amp + attackStep);
            else amp = amp * s.relCoef;

            float x = 0;
            for (int i = 0; i < kNumBars; ++i)
            {
                const float g = g0[(size_t) i] + dg[(size_t) i] * (float) k;
                if (g > 0.0f) x += g * tab (phase[(size_t) i]);
                phase[(size_t) i] += inc[(size_t) i];
                if (phase[(size_t) i] >= 1.0) phase[(size_t) i] -= 1.0;
            }
            x *= amp;
            // percussion: an extra 2nd or 3rd harmonic that decays while the key is held
            if (perc > 1e-5f)
            {
                x += percG * perc * percFold * tab (phase[(size_t) pb] + 0.25) * std::min (1.0f, amp * 4.0f);
                perc *= s.percCoef;
            }
            // key click: a band-passed noise burst at the contact
            if (clickEnv > 1e-4f)
            {
                clickBp.tick (rng.bi());
                x += clickAmt * 1.6f * clickEnv * (clickBp.bp + 0.35f * clickBp.hp);
                clickEnv *= clickDecay;
            }
            const float y = x * level * 0.12f;
            out[k] += y;
            if (toSend) send[k] += y;
        }
        if (! gate && amp < 1e-5f && clickEnv < 1e-4f)
        {
            note = -1;
            return false;
        }
        return true;
    }
};
} // namespace bo
