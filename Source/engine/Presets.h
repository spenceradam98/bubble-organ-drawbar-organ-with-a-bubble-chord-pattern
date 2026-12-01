// Factory presets: a drawbar registration plus the parameters that differ from the defaults.
#pragma once

#include "Params.h"
#include <array>
#include <utility>
#include <vector>

namespace bo
{
struct Preset
{
    const char* name;
    const char* description;
    const char* registration;                    // nine digits 0..8, 16' first
    std::vector<std::pair<int, float>> values;   // other parameters that differ from the defaults
};

const std::vector<Preset>& factoryPresets();

// Full parameter set for a preset: defaults, then the registration, then its values.
// The Custom steps and the free tempo are kept from `current`.
std::array<float, NumParams> presetValues (const Preset&, const std::array<float, NumParams>& current);

std::array<float, NumParams> defaultValues();
} // namespace bo
