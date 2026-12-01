// The Bubble Organ engine: plain C++, no JUCE, unit-testable.
//
// MIDI notes either sound while held (Bubble off) or arm a chord that the bubble pattern
// plays in time with the host (Bubble on). The downbeat mute keeps beat 1 clear for the
// bass and kick in both modes. The main output is the organ through drive, tone and
// chorus; the send output is the dry, band-limited organ for an external spring reverb.
#pragma once

#include "Dsp.h"
#include "Params.h"
#include "Patterns.h"
#include "Voice.h"

#include <atomic>

namespace bo
{
struct Transport
{
    bool hasInfo = false;     // false in hosts that give no position (and in the standalone)
    bool playing = false;
    double bpm = 120.0;
    double ppq = 0.0;         // position in quarter notes at the first sample of the block
    double barStartPpq = -1;  // start of the current bar, or -1 if unknown (bars are then counted from 0)
    int timeSigNum = 4, timeSigDen = 4;
};

struct MidiEvent
{
    enum Type : uint8_t { NoteOn, NoteOff, Sustain, AllOff };
    int offset = 0;     // sample in the block
    Type type = NoteOn;
    int note = 0;
    float value = 0;    // velocity 0..1, or pedal 0/1
};

class Engine
{
public:
    static constexpr int kMaxVoices = 24;

    Engine();
    void prepare (double sampleRate, int maxBlock);
    void reset();

    // Parameter values (plain units, as in the table). Call before process, every block.
    void setParams (const std::array<float, NumParams>& values);

    // events must be sorted by offset. sendL / sendR may be null (no send bus).
    void process (float* outL, float* outR, float* sendL, float* sendR, int n,
                  const Transport&, const MidiEvent* events, int numEvents);

    // ---- read by the editor (any thread)
    std::atomic<int> uiStep { -1 };         // pattern step under the playhead, -1 when the clock is idle
    std::atomic<uint32_t> uiHits { 0 };     // counts every bubble hit
    std::atomic<int> uiLastHitStep { -1 };
    std::atomic<bool> uiMuted { false };    // inside the downbeat mute window
    std::atomic<bool> uiHostClock { false };
    std::atomic<int> uiVoices { 0 };
    std::atomic<int> uiHeld { 0 };          // notes held (or latched by the pedal)

    // for tests
    int activeVoices() const;
    double currentPpq() const { return lastPpq; }
    const std::array<int, kNumSteps>& customSteps() const { return custom; }

private:
    struct Held { int note; float vel; bool key; };
    struct Hit { int offset; long long k; };

    void handle (const MidiEvent&);
    void renderVoices (float* mono, float* send, int from, int to, int n);
    void triggerHit (long long k, double samplesPerBeat);
    Voice& allocate (int note);
    void startSustained (int note, float vel);
    void releaseNote (int note);
    float levelFor (float vel, int stepVal) const;
    double firstHitBeat() const;
    void updateSettings();

    double fs = 48000;
    int maxBlock = 512;
    std::array<float, NumParams> p {};
    std::array<int, kNumSteps> custom {};
    std::array<Voice, kMaxVoices> voices;
    std::vector<Held> held;
    std::vector<Hit> hits;
    std::vector<float> mono, sendMono, muteGain;
    uint32_t order = 0;
    bool pedal = false;
    bool bubble = true;
    bool firstParams = true;

    VoiceSettings vs;
    std::array<float, kNumBars> barsPrev {}, barsNow {};

    double freePpq = 0;
    double lastPpq = 0;
    double ppqPerSample = 0;

    // post chain
    Svf tone, sendHp, sendLp;
    OnePole muteSmooth, outSmooth, sendSmooth;
    std::vector<float> chorusBuf;
    int chorusPos = 0;
    double lfoA = 0, lfoB = 0.31;
};
} // namespace bo
