// Bubble patterns: 16-step tables, the step clock (rate + swing) and the downbeat mute
// window. Pure functions of musical time, so the engine, the MIDI export and the tests
// all agree on where every hit lands, whatever the block size.
#pragma once

#include "Params.h"
#include <array>

namespace bo
{
struct PatternInfo
{
    const char* name;
    const char* description;
    std::array<int, kNumSteps> steps;   // 0 rest, 1 soft, 2 hard
};

// The six factory patterns (index 0..5). Index kCustomPattern uses the Step params.
const PatternInfo& factoryPattern (int index);
const char* patternName (int index);

// Step level 0..2 of pattern `pattern` at step 0..15, with `custom` for the Custom pattern.
int stepValue (int pattern, int step, const std::array<int, kNumSteps>& custom);

// Length of one step in beats for a Rate choice (0 Half = 1/8, 1 Normal = 1/16, 2 Double = 1/32).
double stepBeats (int rate);

// Start of absolute step k (k may be negative) in beats. Swing 0.5..0.75 delays odd steps:
// a pair of steps spans 2 x stepBeats, and the odd one starts at swing x that span.
double stepStart (long long k, double stepLen, double swing);

// Length in beats of absolute step k (the time until the next step starts).
double stepLength (long long k, double stepLen, double swing);

// Downbeat mute window. mode 0 Off, 1 Beat 1, 2 Beats 1 & 3 (beat 1 and the middle of the
// bar), 3 every beat. lenChoice 0 = 1/32, 1 = 1/16, 2 = 1/8. posInBar and beatsPerBar in beats.
double muteBeats (int lenChoice);
bool inMuteWindow (int mode, int lenChoice, double posInBar, double beatsPerBar);
} // namespace bo
