#include "Patterns.h"
#include <algorithm>
#include <cmath>

namespace bo
{
// Steps are 16ths at Rate Normal: 0 = beat 1, 1 = "e", 2 = "&", 3 = "a", 4 = beat 2 ...
static const PatternInfo kPatterns[kNumPatterns - 1] = {
    { "Offbeat", "Chords on every \"&\": the plain reggae upstroke.",
      { 0,0,2,0, 0,0,2,0, 0,0,2,0, 0,0,2,0 } },
    { "Skank 2 & 4", "One chop on beats 2 and 4, the rocksteady skank.",
      { 0,0,0,0, 2,0,0,0, 0,0,0,0, 2,0,0,0 } },
    { "Double Pulse", "Two 16ths on every \"&\" and \"a\", hard then soft.",
      { 0,0,2,1, 0,0,2,1, 0,0,2,1, 0,0,2,1 } },
    { "Bubble", "The rolling organ shuffle: \"e\", \"&\", \"a\" of every beat.",
      { 0,1,2,1, 0,1,2,1, 0,1,2,1, 0,1,2,1 } },
    { "Steppers", "Hard offbeats with pickups into beats 3 and 1.",
      { 0,0,2,0, 0,0,2,1, 0,0,2,0, 0,0,2,1 } },
    { "Half Drop", "Only the \"&\" of beats 2 and 4, pulsed, for one-drop half time.",
      { 0,0,0,0, 0,0,2,1, 0,0,0,0, 0,0,2,1 } },
};

const PatternInfo& factoryPattern (int index)
{
    return kPatterns[std::clamp (index, 0, kNumPatterns - 2)];
}

const char* patternName (int index)
{
    return index == kCustomPattern ? "Custom" : factoryPattern (index).name;
}

int stepValue (int pattern, int step, const std::array<int, kNumSteps>& custom)
{
    step = ((step % kNumSteps) + kNumSteps) % kNumSteps;
    if (pattern == kCustomPattern) return std::clamp (custom[(size_t) step], 0, 2);
    return factoryPattern (pattern).steps[(size_t) step];
}

double stepBeats (int rate)
{
    return rate <= 0 ? 0.5 : (rate >= 2 ? 0.125 : 0.25);
}

static long long floorDiv2 (long long k) { return k >= 0 ? k / 2 : -((-k + 1) / 2); }

double stepStart (long long k, double stepLen, double swing)
{
    const long long pair = floorDiv2 (k);
    const bool odd = (k - pair * 2) != 0;
    return (double) pair * 2.0 * stepLen + (odd ? std::clamp (swing, 0.5, 0.75) * 2.0 * stepLen : 0.0);
}

double stepLength (long long k, double stepLen, double swing)
{
    return stepStart (k + 1, stepLen, swing) - stepStart (k, stepLen, swing);
}

double muteBeats (int lenChoice)
{
    return lenChoice <= 0 ? 0.125 : (lenChoice >= 2 ? 0.5 : 0.25);
}

bool inMuteWindow (int mode, int lenChoice, double posInBar, double beatsPerBar)
{
    if (mode <= 0 || beatsPerBar <= 0) return false;
    const double len = muteBeats (lenChoice);
    double p = std::fmod (posInBar, beatsPerBar);
    if (p < 0) p += beatsPerBar;
    const double eps = 1e-9;
    if (mode == 3) return std::fmod (p + eps, 1.0) < len;
    if (p + eps < len) return true;
    if (mode == 2)
    {
        const double mid = beatsPerBar * 0.5;
        return p + eps >= mid && p + eps < mid + len;
    }
    return false;
}
} // namespace bo
