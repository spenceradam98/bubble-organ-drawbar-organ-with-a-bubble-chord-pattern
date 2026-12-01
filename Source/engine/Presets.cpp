#include "Presets.h"
#include <string_view>

namespace bo
{
const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> presets = {
        { "Roots Bubble", "The default: full bottom three bars, rolling bubble, beat 1 kept clear.",
          "888000000", {} },
        { "Offbeat Chop", "Bright upstroke on every \"&\" with plenty of click.",
          "868000000", { { Pattern, 0 }, { Click, 0.7f }, { Gate, 0.35f }, { Perc, 0.35f }, { Tone, 0.75f } } },
        { "Rocksteady Skank", "Short chops on 2 and 4, dry and woody.",
          "808000000", { { Pattern, 1 }, { Gate, 0.3f }, { Rate, 0 }, { Drive, 0.1f }, { Chorus, 0.1f } } },
        { "Double Pulse", "Hard-soft 16th pairs on the offbeats.",
          "888400000", { { Pattern, 2 }, { Accent, 0.8f }, { Gate, 0.5f } } },
        { "Steppers Pump", "Offbeats with pickups, driven, for militant steppers.",
          "888600000", { { Pattern, 4 }, { Drive, 0.45f }, { Gate, 0.45f }, { DownMute, 2 }, { Tone, 0.7f } } },
        { "One Drop Hush", "Half-time pulses on the \"&\" of 2 and 4, soft and dark.",
          "008800000", { { Pattern, 5 }, { Tone, 0.35f }, { Click, 0.2f }, { Perc, 0.0f }, { Chorus, 0.35f } } },
        { "Swing Bubble", "Bubble with a lazy 62% swing.",
          "888000000", { { Swing, 0.62f }, { Gate, 0.6f }, { Accent, 0.7f } } },
        { "Hollow Flute", "Soft 8' and 4' only, gentle percussion, for melodica-like lines.",
          "008800000", { { BubbleOn, 0 }, { Perc, 0.25f }, { Click, 0.15f }, { Chorus, 0.45f }, { DownMute, 0 }, { Release, 80 } } },
        { "Full Stops", "All nine bars out, hot and raw, sustained.",
          "888888888", { { BubbleOn, 0 }, { Drive, 0.55f }, { Perc, 0.0f }, { DownMute, 0 }, { Output, -6 } } },
        { "Late Night Lead", "Lead registration with third percussion and chorus.",
          "888000008", { { BubbleOn, 0 }, { PercHarm, 1 }, { Perc, 0.7f }, { PercDecay, 0.6f }, { Chorus, 0.5f }, { DownMute, 0 } } },
        { "Spring Feeder", "Dry main, accents only into the send, for an external spring.",
          "888000000", { { SendAccents, 1 }, { SendLevel, 0 }, { SendLo, 300 }, { SendHi, 3800 }, { Chorus, 0.0f } } },
        { "Percussive Chop", "Second-harmonic percussion does the work; short gate.",
          "800000000", { { Pattern, 0 }, { Perc, 1.0f }, { PercDecay, 0.18f }, { Gate, 0.25f }, { PercHarm, 0 } } },
        { "Dub Tremble", "Double-time bubble, gated tight, for dubwise rolls.",
          "888300000", { { Rate, 2 }, { Gate, 0.4f }, { Accent, 0.9f }, { DownMute, 3 }, { MuteLen, 0 } } },
        { "Rockers Shuffle", "Custom pattern: \"&\" and \"a\" with a ghost on the \"e\".",
          "868400000", { { Pattern, kCustomPattern }, { Swing, 0.56f } } },
        { "Gospel Pad", "Warm sustained pad, all mutes off.",
          "688600300", { { BubbleOn, 0 }, { Perc, 0.0f }, { Click, 0.1f }, { Chorus, 0.6f }, { Release, 250 }, { DownMute, 0 }, { Tone, 0.5f } } },
        { "Grit Bubble", "Overdriven bubble with all the click left in.",
          "888800000", { { Drive, 0.7f }, { Click, 0.85f }, { Tone, 0.8f }, { Output, -4 } } },
    };
    return presets;
}

std::array<float, NumParams> defaultValues()
{
    std::array<float, NumParams> v {};
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = paramDefs()[i].def;
    return v;
}

std::array<float, NumParams> presetValues (const Preset& pr, const std::array<float, NumParams>& current)
{
    auto v = defaultValues();
    for (int i = 0; i < kNumBars && pr.registration[i] != 0; ++i)
        v[(size_t) (Bar16 + i)] = (float) (pr.registration[i] - '0');
    for (const auto& kv : pr.values) v[(size_t) kv.first] = kv.second;
    for (int i = 0; i < kNumSteps; ++i) v[(size_t) (Step1 + i)] = current[(size_t) (Step1 + i)];
    v[Tempo] = current[Tempo];
    // the custom-pattern preset writes its own steps
    if (std::string_view (pr.name) == "Rockers Shuffle")
    {
        static const int st[kNumSteps] = { 0,1,2,2, 0,1,2,2, 0,1,2,2, 0,0,2,2 };
        for (int i = 0; i < kNumSteps; ++i) v[(size_t) (Step1 + i)] = (float) st[i];
    }
    return v;
}
} // namespace bo
