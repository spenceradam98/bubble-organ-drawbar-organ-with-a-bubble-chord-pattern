// Engine tests: parameter table, step clock and mute windows, drawbar pitch (tempered
// footages within 0.5 cent) and level (3 dB per notch), bubble hits landing within 1 ms of
// the grid with the host transport, swing, the downbeat mute in both modes, the free clock,
// block-size independence, click and percussion, the spring send (accents only, band
// limit), the sustain pedal latch, every preset stable, and CPU headroom.
#include "Engine.h"
#include "Patterns.h"
#include "Presets.h"

#include <chrono>
#include <cstdio>
#include <set>
#include <string>

using namespace bo;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d: ", __FILE__, __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

static const double fs = 48000.0;

static std::array<float, NumParams> cleanParams()
{
    auto v = defaultValues();
    v[Click] = 0; v[Perc] = 0; v[Chorus] = 0; v[Drive] = 0; v[Tone] = 1; v[DownMute] = 0;
    v[Release] = 2; v[Velocity] = 0; v[SendLevel] = 0;
    for (int i = 0; i < kNumBars; ++i) v[(size_t) (Bar16 + i)] = 0;
    v[Bar8] = 8;
    return v;
}

struct Out { std::vector<float> l, r, sl, sr; };

// Renders `seconds` with optional host transport (bpm, playing from startPpq).
// `ev` are absolute-sample MIDI events, sorted.
static Out render (Engine& e, double seconds, bool host, double bpm, const std::vector<std::pair<int, MidiEvent>>& ev,
                   int block = 256, double startPpq = 0)
{
    const int total = (int) (seconds * fs);
    Out o;
    o.l.assign ((size_t) total, 0); o.r = o.l; o.sl = o.l; o.sr = o.l;
    size_t ei = 0;
    std::vector<MidiEvent> blockEv;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        blockEv.clear();
        while (ei < ev.size() && ev[ei].first < pos + n) { auto m = ev[ei].second; m.offset = std::max (0, ev[ei].first - pos); blockEv.push_back (m); ++ei; }
        Transport tp;
        tp.hasInfo = host; tp.playing = host; tp.bpm = bpm; tp.ppq = startPpq + pos / fs * bpm / 60.0;
        e.process (o.l.data() + pos, o.r.data() + pos, o.sl.data() + pos, o.sr.data() + pos, n, tp, blockEv.data(), (int) blockEv.size());
    }
    return o;
}

static MidiEvent on (int note, float vel = 1.0f) { MidiEvent m; m.type = MidiEvent::NoteOn; m.note = note; m.value = vel; return m; }
static MidiEvent off (int note) { MidiEvent m; m.type = MidiEvent::NoteOff; m.note = note; return m; }
static MidiEvent pedal (bool down) { MidiEvent m; m.type = MidiEvent::Sustain; m.value = down ? 1.0f : 0.0f; return m; }

static bool allFinite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static double rms (const std::vector<float>& x, size_t a, size_t b)
{
    double s = 0; b = std::min (b, x.size());
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) std::max<size_t> (1, b - a));
}

// Frequency by linear-interpolated rising zero crossings over [a, b).
static double measureHz (const std::vector<float>& x, size_t a, size_t b)
{
    double first = -1, last = -1; int count = 0;
    for (size_t i = a + 1; i < b; ++i)
        if (x[i - 1] < 0 && x[i] >= 0)
        {
            const double t = (double) (i - 1) + x[i - 1] / (x[i - 1] - x[i]);
            if (first < 0) first = t; else ++count;
            last = t;
        }
    return count > 0 ? count * fs / (last - first) : 0;
}

// Onsets: the first sample above thr/4 of a burst that goes on to exceed `thr`, after at
// least 2 ms below thr/4.
static std::vector<int> onsets (const std::vector<float>& x, float thr)
{
    std::vector<int> o;
    const int need = (int) (0.002 * fs);
    int quiet = need, start = -1;
    float env = 0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        env = std::max (std::abs (x[i]), env * 0.99f);
        if (env < thr * 0.25f) { ++quiet; start = -1; continue; }
        if (start < 0 && quiet >= need) start = (int) i;
        quiet = 0;
        if (start >= 0 && env > thr) { o.push_back (start); start = -2; }
    }
    return o;
}

int main()
{
    // ---- parameter table
    {
        std::set<std::string> ids;
        const auto* d = paramDefs();
        for (int i = 0; i < NumParams; ++i)
        {
            CHECK (ids.insert (d[i].id).second, "duplicate id %s", d[i].id);
            CHECK (d[i].def >= d[i].min && d[i].def <= d[i].max, "default out of range for %s", d[i].id);
            CHECK (paramIndex (d[i].id) == i, "paramIndex %s", d[i].id);
            if (d[i].kind == Kind::Choice)
            {
                int bars = 1; for (const char* c = d[i].choices; *c; ++c) bars += *c == '|';
                CHECK (bars == (int) d[i].max + 1, "choice count for %s", d[i].id);
            }
        }
        CHECK (std::string (patternName (kCustomPattern)) == "Custom", "custom pattern name");
    }

    // ---- step clock and mute windows
    {
        CHECK (std::abs (stepStart (0, 0.25, 0.5) - 0.0) < 1e-12, "step 0");
        CHECK (std::abs (stepStart (1, 0.25, 0.5) - 0.25) < 1e-12, "step 1 straight");
        CHECK (std::abs (stepStart (1, 0.25, 0.75) - 0.375) < 1e-12, "step 1 at 75%% swing");
        CHECK (std::abs (stepStart (-1, 0.25, 0.5) + 0.25) < 1e-12, "negative step");
        CHECK (std::abs (stepStart (7, 0.5, 0.5) - 3.5) < 1e-12, "half rate");
        CHECK (std::abs (stepLength (0, 0.25, 0.6) - 0.3) < 1e-12 && std::abs (stepLength (1, 0.25, 0.6) - 0.2) < 1e-12, "swung lengths");
        CHECK (inMuteWindow (1, 1, 0.0, 4) && inMuteWindow (1, 1, 0.2, 4) && ! inMuteWindow (1, 1, 0.25, 4), "beat 1, 1/16");
        CHECK (! inMuteWindow (1, 1, 2.0, 4) && inMuteWindow (2, 1, 2.0, 4) && inMuteWindow (2, 0, 2.1, 4) && ! inMuteWindow (2, 0, 2.13, 4), "beats 1 & 3");
        CHECK (inMuteWindow (3, 2, 1.3, 4) && ! inMuteWindow (3, 2, 1.5, 4), "every beat, 1/8");
        CHECK (inMuteWindow (1, 1, 4.1, 4) && inMuteWindow (1, 1, -3.9, 4), "wraps across bars");
        CHECK (! inMuteWindow (0, 2, 0.0, 4), "off");
        for (int pIdx = 0; pIdx < kNumPatterns - 1; ++pIdx)
        {
            int n = 0;
            for (int s = 0; s < kNumSteps; ++s) n += factoryPattern (pIdx).steps[(size_t) s] > 0;
            CHECK (n > 0 && factoryPattern (pIdx).steps[0] == 0, "pattern %d has hits and leaves the downbeat", pIdx);
        }
    }

    // ---- drawbar pitch: every footage, tempered ratios, within 0.5 cent
    {
        for (int b = 0; b < kNumBars; ++b)
        {
            Engine e; e.prepare (fs, 256);
            auto v = cleanParams(); v[BubbleOn] = 0; v[Bar8] = 0; v[(size_t) (Bar16 + b)] = 8;
            e.setParams (v);
            const auto o = render (e, 1.0, false, 120, { { 0, on (57) } });   // A3, 220 Hz
            const double want = 220.0 * barRatios()[(size_t) b];
            const double got = measureHz (o.l, (size_t) (0.1 * fs), o.l.size());
            const double cents = 1200.0 * std::log2 (got / want);
            CHECK (std::abs (cents) < 0.5, "drawbar %s: %.3f Hz, want %.3f (%.2f cents)", barFootage (b), got, want, cents);
        }
        CHECK (std::abs (1200.0 * std::log2 (barRatios()[6] / 5.0) - 13.69) < 0.05, "1 3/5' is the tempered third");
    }

    // ---- drawbar level: each notch is 3 dB
    {
        auto level = [] (int pos)
        {
            Engine e; e.prepare (fs, 256);
            auto v = cleanParams(); v[BubbleOn] = 0; v[Bar8] = (float) pos;
            e.setParams (v);
            const auto o = render (e, 0.5, false, 120, { { 0, on (60) } });
            return rms (o.l, (size_t) (0.1 * fs), o.l.size());
        };
        const double l8 = level (8), l5 = level (5), l0 = level (0);
        CHECK (std::abs (20 * std::log10 (l5 / l8) + 9.0) < 0.3, "3 notches = -9 dB (got %.2f)", 20 * std::log10 (l5 / l8));
        CHECK (l0 < 1e-6, "drawbar 0 is silent");
    }

    // ---- bubble hits with the host transport: Offbeat at 120 bpm lands on every "&" within 1 ms
    {
        Engine e; e.prepare (fs, 256);
        auto v = cleanParams(); v[Pattern] = 0; v[Gate] = 0.5f; v[DownMute] = 1;
        e.setParams (v);
        const auto o = render (e, 4.0, true, 120, { { 0, on (60) }, { 0, on (64) }, { 0, on (67) } });
        const auto ons = onsets (o.l, 0.01f);
        const double spb = fs * 60.0 / 120.0;
        CHECK (ons.size() == 8, "8 hits in 2 bars (got %d)", (int) ons.size());
        double worst = 0;
        for (size_t i = 0; i < ons.size(); ++i) worst = std::max (worst, std::abs (ons[i] - (0.5 + (double) i) * spb));
        CHECK (worst < 0.001 * fs, "hits within 1 ms of the grid (worst %.3f ms)", worst / fs * 1000);
        CHECK (rms (o.l, 0, (size_t) (0.4 * spb)) < 1e-6, "nothing before the first offbeat");
        // gate: half a 1/16 step = 1/32 note = 62.5 ms at 120: silent by the middle of the next step
        CHECK (rms (o.l, (size_t) (0.5 * spb + 0.08 * fs), (size_t) (0.5 * spb + 0.2 * fs)) < 1e-4, "gate closes");
    }

    // ---- swing moves odd steps
    {
        Engine e; e.prepare (fs, 256);
        auto v = cleanParams(); v[Pattern] = kCustomPattern; v[Gate] = 0.3f; v[Swing] = 0.66f; v[DownMute] = 0;
        for (int s = 0; s < kNumSteps; ++s) v[(size_t) (Step1 + s)] = 2;
        e.setParams (v);
        const auto o = render (e, 1.0, true, 100, { { 0, on (60) } });
        const auto ons = onsets (o.l, 0.01f);
        const double spb = fs * 60.0 / 100.0;
        CHECK (ons.size() >= 4, "swung hits found");
        if (ons.size() >= 4)
        {
            CHECK (std::abs (ons[1] - 0.33 * spb) < 0.001 * fs, "odd step at 66%% of the pair (%.4f beats)", ons[1] / spb);
            CHECK (std::abs (ons[2] - 0.5 * spb) < 0.001 * fs, "even step on the 8th");
        }
    }

    // ---- downbeat mute: skips hits in the window, keeps the "e" just after it
    {
        Engine e; e.prepare (fs, 128);
        auto v = cleanParams(); v[Pattern] = kCustomPattern; v[Gate] = 0.4f; v[DownMute] = 1; v[MuteLen] = 1;
        for (int s = 0; s < kNumSteps; ++s) v[(size_t) (Step1 + s)] = 2;
        e.setParams (v);
        const auto o = render (e, 2.0, true, 120, { { 0, on (60) } });
        const double spb = fs * 60.0 / 120.0;
        CHECK (rms (o.l, 0, (size_t) (0.24 * spb)) < 1e-6, "beat 1 is silent");
        CHECK (rms (o.l, (size_t) (0.26 * spb), (size_t) (0.35 * spb)) > 0.01, "the \"e\" after beat 1 plays");
        CHECK (rms (o.l, (size_t) (4 * spb + 0.002 * fs), (size_t) (4.24 * spb)) < 1e-6, "beat 1 of bar 2 is silent");
        CHECK (rms (o.l, (size_t) (2 * spb), (size_t) (2.2 * spb)) > 0.01, "beat 3 plays with Beat 1 mode");
    }
    {
        // sustained mode: the organ ducks on beats 1 and 3 and comes back
        Engine e; e.prepare (fs, 256);
        auto v = cleanParams(); v[BubbleOn] = 0; v[DownMute] = 2; v[MuteLen] = 2;
        e.setParams (v);
        const auto o = render (e, 2.0, true, 120, { { 0, on (60) } });
        const double spb = fs * 60.0 / 120.0;
        CHECK (rms (o.l, (size_t) (0.05 * spb), (size_t) (0.45 * spb)) < 1e-4, "sustained: beat 1 ducked");
        CHECK (rms (o.l, (size_t) (2.05 * spb), (size_t) (2.45 * spb)) < 1e-4, "sustained: beat 3 ducked");
        CHECK (rms (o.l, (size_t) (0.6 * spb), (size_t) (1.9 * spb)) > 0.05, "sustained: rest of the bar plays");
    }

    // ---- free clock (standalone / stopped host): the first hit lands on the key press
    {
        Engine e; e.prepare (fs, 512);
        auto v = cleanParams(); v[Pattern] = 0; v[Tempo] = 90;
        e.setParams (v);
        const int pressAt = 3000;
        const auto o = render (e, 2.0, false, 90, { { pressAt, on (62) } }, 512);
        const auto ons = onsets (o.l, 0.01f);
        CHECK (! ons.empty() && std::abs (ons[0] - pressAt) < 0.001 * fs, "first free hit at the key press (%d vs %d)", ons.empty() ? -1 : ons[0], pressAt);
        const double spb = fs * 60.0 / 90.0;
        CHECK (ons.size() >= 2 && std::abs ((ons[1] - ons[0]) - spb) < 0.001 * fs, "free clock keeps the 90 bpm offbeat");
    }

    // ---- block-size independence
    {
        auto run = [] (int block)
        {
            Engine e; e.prepare (fs, 512);
            auto v = defaultValues(); v[Swing] = 0.58f; v[Chorus] = 0.4f; v[Drive] = 0.3f;
            e.setParams (v);
            return render (e, 2.5, true, 128, { { 100, on (55, 0.8f) }, { 120, on (59, 0.6f) }, { 30000, on (62) }, { 70000, off (55) }, { 90000, off (59) } }, block, 3.7);
        };
        const auto a = run (64), b = run (512), c = run (1000);
        double d1 = 0, d2 = 0;
        for (size_t i = 0; i < a.l.size(); ++i) { d1 = std::max (d1, (double) std::abs (a.l[i] - b.l[i])); d2 = std::max (d2, (double) std::abs (a.r[i] - c.r[i])); }
        CHECK (d1 < 1e-4 && d2 < 1e-4, "same output at block 64 / 512 / 1000 (max diff %.2g, %.2g)", d1, d2);
        CHECK (rms (a.l, 0, a.l.size()) > 0.01, "defaults make sound");
    }

    // ---- key click and percussion
    {
        auto hfOnset = [] (float click)
        {
            Engine e; e.prepare (fs, 256);
            auto v = cleanParams(); v[BubbleOn] = 0; v[Click] = click; v[Bar8] = 0; v[Bar16] = 8;   // low, so the click is all the HF
            e.setParams (v);
            const auto o = render (e, 0.1, false, 120, { { 0, on (36) } });
            double s = 0; for (size_t i = 1; i < (size_t) (0.004 * fs); ++i) { const double d = o.l[i] - o.l[i - 1]; s += d * d; }
            return s;
        };
        CHECK (hfOnset (1.0f) > 20 * hfOnset (0.0f), "click adds a bright transient");

        Engine e; e.prepare (fs, 256);
        auto v = cleanParams(); v[BubbleOn] = 0; v[Bar8] = 4; v[Perc] = 1; v[PercDecay] = 0.3f; v[PercHarm] = 1;
        e.setParams (v);
        const auto o = render (e, 1.2, false, 120, { { 0, on (60) } });
        CHECK (rms (o.l, (size_t) (0.005 * fs), (size_t) (0.05 * fs)) > 1.8 * rms (o.l, (size_t) (0.9 * fs), (size_t) (1.1 * fs)), "percussion decays");
    }

    // ---- spring send: accents only, band limited
    {
        Engine e; e.prepare (fs, 256);
        auto v = cleanParams(); v[Pattern] = 2; v[SendAccents] = 1; v[Gate] = 0.5f; v[DownMute] = 0;   // Double Pulse: hard "&", soft "a"
        e.setParams (v);
        const auto o = render (e, 2.0, true, 120, { { 0, on (60) } });
        const double spb = fs * 60.0 / 120.0;
        const size_t hardA = (size_t) (0.5 * spb + 0.005 * fs), hardB = (size_t) (0.55 * spb);
        const size_t softA = (size_t) (0.75 * spb + 0.01 * fs), softB = (size_t) (0.8 * spb);
        CHECK (rms (o.sl, hardA, hardB) > 0.01, "hard hit reaches the send");
        CHECK (rms (o.sl, softA, softB) < 0.1 * rms (o.sl, hardA, hardB), "soft hit stays out of the send");
        CHECK (rms (o.l, softA, softB) > 0.005, "soft hit still plays on the main out");
        bool same = true; for (size_t i = 0; i < o.sl.size(); ++i) same &= o.sl[i] == o.sr[i];
        CHECK (same, "send is mono");

        auto sendLevel = [] (int note)
        {
            Engine e; e.prepare (fs, 256);
            auto v = cleanParams(); v[BubbleOn] = 0; v[SendLo] = 400; v[SendHi] = 4000;
            e.setParams (v);
            const auto o = render (e, 0.6, false, 120, { { 0, on (note) } });
            return rms (o.sl, (size_t) (0.2 * fs), o.sl.size()) / rms (o.l, (size_t) (0.2 * fs), o.l.size());
        };
        CHECK (sendLevel (36) < 0.25 * sendLevel (76), "send low cut removes the bass (%.3f vs %.3f)", sendLevel (36), sendLevel (76));
    }

    // ---- sustain pedal latches the chord in bubble mode; mode switch keeps held notes
    {
        Engine e; e.prepare (fs, 256);
        auto v = cleanParams(); v[Pattern] = 0;
        e.setParams (v);
        const double spb = fs * 60.0 / 120.0;
        const auto o = render (e, 4.0, true, 120, { { 0, pedal (true) }, { 10, on (60) }, { 1000, off (60) }, { (int) (4 * spb), pedal (false) } });
        CHECK (rms (o.l, (size_t) (2.5 * spb), (size_t) (2.6 * spb)) > 0.01, "pedal keeps the bubble going after the key is up");
        CHECK (rms (o.l, (size_t) (4.4 * spb), (size_t) (7.9 * spb)) < 1e-5, "pedal up stops it");

        Engine e2; e2.prepare (fs, 256);
        e2.setParams (v);
        Out o2;
        render (e2, 0.5, true, 120, { { 0, on (60) } });
        v[BubbleOn] = 0; e2.setParams (v);
        o2 = render (e2, 0.5, true, 120, {}, 256, 1.0);
        CHECK (rms (o2.l, (size_t) (0.1 * fs), (size_t) (0.4 * fs)) > 0.05, "switching Bubble off sustains the held chord");
    }

    // ---- every preset: stable, makes sound, and stays under 0 dBFS-ish with a 4-note chord
    {
        for (const auto& pr : factoryPresets())
        {
            Engine e; e.prepare (fs, 256);
            const auto v = presetValues (pr, defaultValues());
            int b = 0; for (int i = 0; i < kNumBars; ++i) b += pr.registration[i] >= '0' && pr.registration[i] <= '8';
            CHECK (b == kNumBars, "%s: registration has 9 drawbars", pr.name);
            for (int i = 0; i < NumParams; ++i)
                CHECK (v[(size_t) i] >= paramDefs()[i].min && v[(size_t) i] <= paramDefs()[i].max, "%s: %s in range", pr.name, paramDefs()[i].id);
            e.setParams (v);
            const auto o = render (e, 2.0, true, 76, { { 0, on (48) }, { 0, on (55) }, { 0, on (60) }, { 0, on (64) } });
            double pk = 0; for (float x : o.l) pk = std::max (pk, (double) std::abs (x));
            CHECK (allFinite (o.l) && allFinite (o.r) && allFinite (o.sl), "%s: finite", pr.name);
            CHECK (rms (o.l, 0, o.l.size()) > 0.005, "%s: makes sound", pr.name);
            CHECK (pk < 1.2, "%s: peak %.2f", pr.name, pk);
        }
    }

    // ---- CPU: 16 notes, all drawbars, chorus and drive, sustained
    {
        Engine e; e.prepare (fs, 512);
        auto v = defaultValues(); v[BubbleOn] = 0; v[Chorus] = 0.5f; v[Drive] = 0.5f; v[Click] = 1; v[Perc] = 1;
        for (int i = 0; i < kNumBars; ++i) v[(size_t) (Bar16 + i)] = 8;
        e.setParams (v);
        std::vector<std::pair<int, MidiEvent>> ev;
        for (int i = 0; i < 16; ++i) ev.push_back ({ 0, on (40 + i * 2) });
        const double secs = 5.0;
        const auto t0 = std::chrono::steady_clock::now();
        const auto o = render (e, secs, true, 120, ev, 512);
        const double el = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("CPU: 16 voices x 9 bars, %.1f%% of real time\n", 100.0 * el / secs);
        CHECK (el / secs < 0.25, "CPU headroom (%.1f%% of real time)", 100.0 * el / secs);
        CHECK (allFinite (o.l), "finite under load");
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
