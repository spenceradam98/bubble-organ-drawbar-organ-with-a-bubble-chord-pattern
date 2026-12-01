#include "Engine.h"
#include <cstring>

namespace bo
{
int paramIndex (const char* id)
{
    for (int i = 0; i < NumParams; ++i)
        if (std::strcmp (paramDefs()[i].id, id) == 0) return i;
    return -1;
}

Engine::Engine()
{
    for (int i = 0; i < NumParams; ++i) p[(size_t) i] = paramDefs()[i].def;
    held.reserve (128);
    hits.reserve (64);
    prepare (48000.0, 512);
}

void Engine::prepare (double sampleRate, int block)
{
    fs = sampleRate > 0 ? sampleRate : 48000.0;
    maxBlock = std::max (1, block);
    mono.assign ((size_t) maxBlock, 0.0f);
    sendMono.assign ((size_t) maxBlock, 0.0f);
    muteGain.assign ((size_t) maxBlock, 1.0f);
    chorusBuf.assign (4096, 0.0f);
    muteSmooth.setTime (fs, 0.0012);
    outSmooth.setTime (fs, 0.02);
    sendSmooth.setTime (fs, 0.02);
    reset();
}

void Engine::reset()
{
    for (auto& v : voices) v.kill();
    held.clear();
    pedal = false;
    tone.reset(); sendHp.reset(); sendLp.reset();
    std::fill (chorusBuf.begin(), chorusBuf.end(), 0.0f);
    chorusPos = 0;
    muteSmooth.z = 1.0f;
    firstParams = true;
    updateSettings();
}

void Engine::setParams (const std::array<float, NumParams>& values)
{
    const bool wasBubble = bubble;
    p = values;
    for (int i = 0; i < kNumSteps; ++i) custom[(size_t) i] = (int) std::lround (p[(size_t) (Step1 + i)]);
    bubble = p[BubbleOn] > 0.5f;
    updateSettings();
    if (firstParams) { barsPrev = barsNow; outSmooth.z = dbToGain (p[Output]); sendSmooth.z = dbToGain (p[SendLevel]); firstParams = false; return; }

    if (wasBubble != bubble)
    {
        // switching mode: chords held in bubble mode start sustaining, sustained notes wait for the pattern
        for (auto& v : voices) if (v.active()) v.release (vs);
        if (! bubble)
            for (const auto& h : held) startSustained (h.note, h.vel);
    }
}

void Engine::updateSettings()
{
    for (int i = 0; i < kNumBars; ++i) barsNow[(size_t) i] = drawbarGain ((int) std::lround (p[(size_t) (Bar16 + i)]));
    vs.bars = barsNow;
    vs.click = p[Click];
    vs.perc = p[Perc];
    vs.percBar = p[PercHarm] > 0.5f ? 4 : 3;
    vs.percCoef = (float) std::exp (std::log (0.01) / (std::max (0.02f, p[PercDecay]) * fs));     // -40 dB after Perc Decay
    vs.relCoef = (float) std::exp (std::log (0.001) / (std::max (0.001f, p[Release] * 0.001f) * fs)); // -60 dB after Release
}

int Engine::activeVoices() const
{
    int c = 0;
    for (const auto& v : voices) c += v.active() ? 1 : 0;
    return c;
}

float Engine::levelFor (float vel, int stepVal) const
{
    const float sens = p[Velocity];
    float l = 1.0f - sens + sens * vel;
    if (stepVal == 1) l *= 1.0f - 0.65f * p[Accent];
    return l;
}

Voice& Engine::allocate (int note)
{
    for (auto& v : voices) if (v.note == note) return v;
    for (auto& v : voices) if (! v.active()) return v;
    // steal: prefer released voices, then the oldest
    Voice* best = &voices[0];
    for (auto& v : voices)
    {
        const bool bRel = ! best->gate, vRel = ! v.gate;
        if (vRel != bRel ? vRel : v.age < best->age) best = &v;
    }
    best->kill();
    return *best;
}

void Engine::startSustained (int note, float vel)
{
    auto& v = allocate (note);
    v.start (note, levelFor (vel, 2), fs, ++order, vs, true);
    v.gateLeft = -1;
    v.accent = true;
}

void Engine::releaseNote (int note)
{
    for (auto& v : voices)
        if (v.note == note && v.gate && v.gateLeft < 0) v.release (vs);
}

void Engine::handle (const MidiEvent& e)
{
    switch (e.type)
    {
        case MidiEvent::NoteOn:
        {
            bool found = false;
            for (auto& h : held) if (h.note == e.note) { h.vel = e.value; h.key = true; found = true; }
            if (! found && held.size() < 64) held.push_back ({ e.note, e.value, true });
            if (! bubble) startSustained (e.note, e.value);
            break;
        }
        case MidiEvent::NoteOff:
            for (auto& h : held) if (h.note == e.note) h.key = false;
            if (! pedal)
            {
                held.erase (std::remove_if (held.begin(), held.end(), [&] (const Held& h) { return h.note == e.note; }), held.end());
                if (! bubble) releaseNote (e.note);
            }
            break;
        case MidiEvent::Sustain:
            pedal = e.value > 0.5f;
            if (! pedal)
            {
                for (const auto& h : held) if (! h.key && ! bubble) releaseNote (h.note);
                held.erase (std::remove_if (held.begin(), held.end(), [] (const Held& h) { return ! h.key; }), held.end());
            }
            break;
        case MidiEvent::AllOff:
            held.clear();
            pedal = false;
            for (auto& v : voices) v.release (vs);
            break;
    }
}

void Engine::triggerHit (long long k, double samplesPerBeat)
{
    const int step = (int) (((k % kNumSteps) + kNumSteps) % kNumSteps);
    const int val = stepValue ((int) p[Pattern], step, custom);
    if (val <= 0) return;
    uiLastHitStep.store (step);
    uiHits.fetch_add (1);
    const double len = stepLength (k, stepBeats ((int) p[Rate]), p[Swing]);
    const int gateSamples = std::max (8, (int) (p[Gate] * len * samplesPerBeat));
    for (const auto& h : held)
    {
        auto& v = allocate (h.note);
        v.start (h.note, levelFor (h.vel, val), fs, ++order, vs, true);
        v.gateLeft = gateSamples;
        v.accent = val == 2;
    }
}

double Engine::firstHitBeat() const
{
    const double sl = stepBeats ((int) p[Rate]);
    const int mode = (int) p[DownMute], ml = (int) p[MuteLen];
    for (long long k = 0; k < 64; ++k)
    {
        const double t = stepStart (k, sl, p[Swing]);
        if (stepValue ((int) p[Pattern], (int) (k % kNumSteps), custom) > 0 && ! inMuteWindow (mode, ml, t, 4.0)) return t;
    }
    return 0.0;
}

void Engine::renderVoices (float* outMono, float* outSend, int from, int to, int n)
{
    if (to <= from) return;
    const float a = (float) from / (float) n, b = (float) to / (float) n;
    std::array<float, kNumBars> b0, b1;
    for (int i = 0; i < kNumBars; ++i)
    {
        b0[(size_t) i] = barsPrev[(size_t) i] + (barsNow[(size_t) i] - barsPrev[(size_t) i]) * a;
        b1[(size_t) i] = barsPrev[(size_t) i] + (barsNow[(size_t) i] - barsPrev[(size_t) i]) * b;
    }
    VoiceSettings s = vs;
    s.bars = b1;
    const bool sendAll = p[SendAccents] < 0.5f;
    for (auto& v : voices)
        v.render (outMono + from, outSend + from, to - from, s, b0, sendAll);
}

void Engine::process (float* outL, float* outR, float* sendL, float* sendR, int n,
                      const Transport& tp, const MidiEvent* events, int numEvents)
{
    if (n <= 0) return;
    if (n > maxBlock)
    {
        // split oversized blocks; events are re-based per chunk
        int done = 0, ev = 0;
        while (done < n)
        {
            const int m = std::min (maxBlock, n - done);
            int evEnd = ev;
            while (evEnd < numEvents && events[evEnd].offset < done + m) ++evEnd;
            std::vector<MidiEvent> sub (events + ev, events + evEnd);
            for (auto& e : sub) e.offset -= done;
            Transport t2 = tp;
            if (t2.hasInfo) t2.ppq += done / fs * tp.bpm / 60.0;
            process (outL + done, outR + done, sendL ? sendL + done : nullptr, sendR ? sendR + done : nullptr,
                     m, t2, sub.data(), (int) sub.size());
            ev = evEnd; done += m;
        }
        return;
    }

    std::fill (mono.begin(), mono.begin() + n, 0.0f);
    std::fill (sendMono.begin(), sendMono.begin() + n, 0.0f);

    // ---- clock
    const bool host = tp.hasInfo && tp.playing;
    const double bpm = std::clamp ((tp.hasInfo && tp.bpm > 1.0) ? tp.bpm : (double) p[Tempo], 20.0, 400.0);
    const double samplesPerBeat = fs * 60.0 / bpm;
    ppqPerSample = 1.0 / samplesPerBeat;
    double beatsPerBar = 4.0;
    if (tp.hasInfo && tp.timeSigNum > 0 && tp.timeSigDen > 0) beatsPerBar = tp.timeSigNum * 4.0 / tp.timeSigDen;
    double barStart = 0.0;
    double p0;
    if (host)
    {
        p0 = tp.ppq;
        barStart = tp.barStartPpq >= 0 ? tp.barStartPpq : std::floor (tp.ppq / beatsPerBar) * beatsPerBar;
    }
    else
    {
        // free clock: when a chord starts from nothing, restart so its first hit lands on the key press
        if (bubble && held.empty())
            for (int e = 0; e < numEvents; ++e)
                if (events[e].type == MidiEvent::NoteOn)
                {
                    freePpq = firstHitBeat() - events[e].offset * ppqPerSample - 1e-9;
                    break;
                }
        p0 = freePpq;
        barStart = std::floor (p0 / beatsPerBar) * beatsPerBar;
    }
    uiHostClock.store (host);

    // ---- bubble hits in this block
    hits.clear();
    if (bubble)
    {
        const double sl = stepBeats ((int) p[Rate]);
        const double sw = p[Swing];
        const double p1 = p0 + n * ppqPerSample;
        const int mode = (int) p[DownMute], ml = (int) p[MuteLen];
        long long k = (long long) std::floor (p0 / (2.0 * sl)) * 2 - 2;
        for (;; ++k)
        {
            const double t = stepStart (k, sl, sw);
            if (t >= p1) break;
            if (t < p0) continue;
            if (inMuteWindow (mode, ml, t - barStart, beatsPerBar)) continue;
            const int off = std::clamp ((int) std::ceil ((t - p0) * samplesPerBeat - 1e-6), 0, n - 1);
            hits.push_back ({ off, k });
        }
        const long long kNow = [&] { long long j = (long long) std::floor (p1 / (2.0 * sl)) * 2 - 2; while (stepStart (j + 1, sl, sw) <= p1) ++j; return j; }();
        uiStep.store (host || ! held.empty() || activeVoices() > 0 ? (int) (((kNow % kNumSteps) + kNumSteps) % kNumSteps) : -1);
    }
    else
        uiStep.store (-1);

    // ---- mute window gain, per sample
    {
        const int mode = (int) p[DownMute], ml = (int) p[MuteLen];
        bool anyMute = false;
        for (int i = 0; i < n; ++i)
        {
            const bool m = inMuteWindow (mode, ml, p0 + i * ppqPerSample - barStart, beatsPerBar);
            anyMute |= m;
            muteGain[(size_t) i] = muteSmooth.tick (m ? 0.0f : 1.0f);
        }
        uiMuted.store (anyMute);
    }

    // ---- events and voices, in time order (MIDI before a hit at the same sample)
    int cursor = 0, e = 0;
    size_t h = 0;
    while (e < numEvents || h < hits.size())
    {
        const bool takeMidi = e < numEvents && (h >= hits.size() || std::clamp (events[e].offset, 0, n - 1) <= hits[h].offset);
        const int off = takeMidi ? std::clamp (events[e].offset, 0, n - 1) : hits[h].offset;
        renderVoices (mono.data(), sendMono.data(), cursor, off, n);
        cursor = std::max (cursor, off);
        if (takeMidi) handle (events[e++]);
        else triggerHit (hits[h++].k, samplesPerBeat);
    }
    renderVoices (mono.data(), sendMono.data(), cursor, n, n);
    barsPrev = barsNow;

    if (host) lastPpq = p0 + n * ppqPerSample;
    else { freePpq = p0 + n * ppqPerSample; lastPpq = freePpq; }

    // ---- post chain
    const float drive = p[Drive];
    tone.set (fs, 1200.0 * std::pow (16000.0 / 1200.0, (double) p[Tone]), 0.6);
    sendHp.set (fs, p[SendLo], 0.707);
    sendLp.set (fs, std::max (p[SendHi], p[SendLo] * 1.5f), 0.707);
    const float chorus = p[Chorus];
    const float outG = dbToGain (p[Output]);
    const float sendG = dbToGain (p[SendLevel]);
    const double incA = 0.55 / fs, incB = 0.83 / fs;
    const int cn = (int) chorusBuf.size();
    const float norm = 1.0f / (1.0f + 0.45f * chorus);

    for (int i = 0; i < n; ++i)
    {
        const float mg = muteGain[(size_t) i];
        float x = organDrive (mono[(size_t) i], drive);
        tone.tick (x);
        x = tone.lp;

        // chorus: two modulated taps, one per side
        chorusBuf[(size_t) chorusPos] = x;
        float l = x, r = x;
        if (chorus > 0.001f)
        {
            auto tap = [&] (double lfo)
            {
                const double d = (0.006 + 0.0028 * chorus * (0.5 + 0.5 * sine() (lfo))) * fs;
                double rp = chorusPos - d;
                while (rp < 0) rp += cn;
                const int i0 = (int) rp, i1 = (i0 + 1) % cn;
                const float fr = (float) (rp - i0);
                return chorusBuf[(size_t) i0] + fr * (chorusBuf[(size_t) i1] - chorusBuf[(size_t) i0]);
            };
            const float ta = tap (lfoA), tb = tap (lfoB);
            l = (x + 0.9f * chorus * ta) * norm;
            r = (x + 0.9f * chorus * tb) * norm;
        }
        chorusPos = (chorusPos + 1) % cn;
        lfoA += incA; if (lfoA >= 1) lfoA -= 1;
        lfoB += incB; if (lfoB >= 1) lfoB -= 1;

        const float g = outSmooth.tick (outG) * mg;
        outL[i] = l * g;
        outR[i] = r * g;

        if (sendL || sendR)
        {
            sendHp.tick (sendMono[(size_t) i] * mg);
            sendLp.tick (sendHp.hp);
            const float s = sendLp.lp * sendSmooth.tick (sendG);
            if (sendL) sendL[i] = s;
            if (sendR) sendR[i] = s;
        }
    }

    uiVoices.store (activeVoices());
    uiHeld.store ((int) held.size());
}
} // namespace bo
