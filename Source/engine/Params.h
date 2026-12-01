// The parameter table: the single source of truth for the engine, the plugin's
// AudioProcessorValueTreeState, the presets and the editor.
#pragma once

namespace bo
{
enum class Kind { Float, Choice, Bool, Int };

struct ParamDef
{
    const char* id;
    const char* name;
    Kind kind;
    float min, max, def;
    float centre;          // value at 12 o'clock for skewed ranges (0 = linear)
    const char* unit;
    const char* choices;   // '|' separated, for Choice
};

// X(enumName, id, display name, kind, min, max, default, centre, unit, choices)
// Drawbars are 0..8 like an organ's (8 = full, each notch about 3 dB).
// Custom steps: 0 rest, 1 soft, 2 hard.
#define BO_PARAMS(X) \
    X (Bar16,       "bar_16",       "Drawbar 16'",      Int,    0, 8, 8, 0, "", "") \
    X (Bar513,      "bar_513",      "Drawbar 5 1/3'",   Int,    0, 8, 8, 0, "", "") \
    X (Bar8,        "bar_8",        "Drawbar 8'",       Int,    0, 8, 8, 0, "", "") \
    X (Bar4,        "bar_4",        "Drawbar 4'",       Int,    0, 8, 0, 0, "", "") \
    X (Bar223,      "bar_223",      "Drawbar 2 2/3'",   Int,    0, 8, 0, 0, "", "") \
    X (Bar2,        "bar_2",        "Drawbar 2'",       Int,    0, 8, 0, 0, "", "") \
    X (Bar135,      "bar_135",      "Drawbar 1 3/5'",   Int,    0, 8, 0, 0, "", "") \
    X (Bar113,      "bar_113",      "Drawbar 1 1/3'",   Int,    0, 8, 0, 0, "", "") \
    X (Bar1,        "bar_1",        "Drawbar 1'",       Int,    0, 8, 0, 0, "", "") \
    X (Click,       "click",        "Key Click",        Float,  0, 1, 0.45f, 0, "", "") \
    X (Perc,        "perc",         "Percussion",       Float,  0, 1, 0.5f, 0, "", "") \
    X (PercHarm,    "perc_harm",    "Perc Harmonic",    Choice, 0, 1, 1, 0, "", "2nd|3rd") \
    X (PercDecay,   "perc_decay",   "Perc Decay",       Float, 0.05f, 1.5f, 0.25f, 0.3f, "s", "") \
    X (BubbleOn,    "bubble_on",    "Bubble",           Bool,   0, 1, 1, 0, "", "") \
    X (Pattern,     "pattern",      "Pattern",          Choice, 0, 6, 3, 0, "", "Offbeat|Skank 2 & 4|Double Pulse|Bubble|Steppers|Half Drop|Custom") \
    X (Rate,        "rate",         "Rate",             Choice, 0, 2, 1, 0, "", "Half|Normal|Double") \
    X (Gate,        "gate",         "Gate",             Float, 0.1f, 1.0f, 0.55f, 0, "", "") \
    X (Swing,       "swing",        "Swing",            Float, 0.5f, 0.75f, 0.5f, 0, "%", "") \
    X (Accent,      "accent",       "Accent",           Float,  0, 1, 0.6f, 0, "", "") \
    X (DownMute,    "down_mute",    "Downbeat Mute",    Choice, 0, 3, 1, 0, "", "Off|Beat 1|Beats 1 & 3|Every beat") \
    X (MuteLen,     "mute_len",     "Mute Length",      Choice, 0, 2, 1, 0, "", "1/32|1/16|1/8") \
    X (Velocity,    "velocity",     "Velocity",         Float,  0, 1, 0.3f, 0, "", "") \
    X (Release,     "release",      "Release",          Float,  2, 600, 30, 60, "ms", "") \
    X (Drive,       "drive",        "Drive",            Float,  0, 1, 0.2f, 0, "", "") \
    X (Tone,        "tone",         "Tone",             Float,  0, 1, 0.6f, 0, "", "") \
    X (Chorus,      "chorus",       "Chorus",           Float,  0, 1, 0.25f, 0, "", "") \
    X (SendLevel,   "send_level",   "Spring Send",      Float, -48, 6, -6, 0, "dB", "") \
    X (SendLo,      "send_lo",      "Send Low Cut",     Float, 40, 800, 220, 200, "Hz", "") \
    X (SendHi,      "send_hi",      "Send High Cut",    Float, 1500, 12000, 4500, 4500, "Hz", "") \
    X (SendAccents, "send_accents", "Send Accents Only", Bool,   0, 1, 0, 0, "", "") \
    X (Output,      "output",       "Output",           Float, -24, 12, 0, 0, "dB", "") \
    X (Tempo,       "tempo",        "Free Tempo",       Float, 60, 180, 75, 0, "bpm", "") \
    X (Step1,  "step_1",  "Step 1",  Int, 0, 2, 0, 0, "", "") \
    X (Step2,  "step_2",  "Step 2",  Int, 0, 2, 0, 0, "", "") \
    X (Step3,  "step_3",  "Step 3",  Int, 0, 2, 2, 0, "", "") \
    X (Step4,  "step_4",  "Step 4",  Int, 0, 2, 1, 0, "", "") \
    X (Step5,  "step_5",  "Step 5",  Int, 0, 2, 0, 0, "", "") \
    X (Step6,  "step_6",  "Step 6",  Int, 0, 2, 0, 0, "", "") \
    X (Step7,  "step_7",  "Step 7",  Int, 0, 2, 2, 0, "", "") \
    X (Step8,  "step_8",  "Step 8",  Int, 0, 2, 1, 0, "", "") \
    X (Step9,  "step_9",  "Step 9",  Int, 0, 2, 0, 0, "", "") \
    X (Step10, "step_10", "Step 10", Int, 0, 2, 0, 0, "", "") \
    X (Step11, "step_11", "Step 11", Int, 0, 2, 2, 0, "", "") \
    X (Step12, "step_12", "Step 12", Int, 0, 2, 1, 0, "", "") \
    X (Step13, "step_13", "Step 13", Int, 0, 2, 0, 0, "", "") \
    X (Step14, "step_14", "Step 14", Int, 0, 2, 0, 0, "", "") \
    X (Step15, "step_15", "Step 15", Int, 0, 2, 2, 0, "", "") \
    X (Step16, "step_16", "Step 16", Int, 0, 2, 1, 0, "", "")

enum P : int
{
#define BO_ENUM(e, ...) e,
    BO_PARAMS (BO_ENUM)
#undef BO_ENUM
    NumParams
};

constexpr int kNumBars = 9;
constexpr int kNumSteps = 16;
constexpr int kNumPatterns = 7;
constexpr int kCustomPattern = 6;

inline const ParamDef* paramDefs()
{
#define BO_DEF(e, id, name, kind, mn, mx, df, ct, unit, ch) ParamDef { id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (ct), unit, ch },
    static const ParamDef defs[NumParams] = { BO_PARAMS (BO_DEF) };
#undef BO_DEF
    return defs;
}

int paramIndex (const char* id);   // index for an id string, or -1
} // namespace bo
