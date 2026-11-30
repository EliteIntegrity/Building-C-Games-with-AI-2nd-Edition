// The sounds' recipes: the voices each named sound is made of, from the
// prototype's where it had one, and what the design adds where it hadn't.
// The drone and the lamp's steady hiss aren't voices but the bed under
// them, in sound/bed.h, though the lamp's sputters are voices.
#pragma once

#include <array>
#include <cstdint>

#include "sound/sound.h"
#include "sound/synth.h"

namespace synth {

// The most voices one recipe is made of.
inline constexpr int32_t kMostRecipeVoices = 6;

// How one sound is to be played: its pitch and loudness, each 1 for the
// recipe's own, and whether it's the big kind, such as an elder's spark.
struct Cue {
    float pitch = 1.0f;
    float volume = 1.0f;
    bool big = false;
};

// The voices of one sound, before they're placed and started.
struct Recipe {
    std::array<Voice, kMostRecipeVoices> voices{};
    int32_t count = 0;

    // Adds a voice to the recipe, if there's room for it.
    void add(const Voice& v);
};

// Returns the voices that make a named sound, played as cued. The drone
// and the lamp's hiss have none, since the bed makes them.
Recipe recipeFor(SoundName name, const Cue& cue);

// Returns one sputter of the lamp's flame, a few quick crackles, louder as
// the oil runs low, with its crackles spread by the numbers given, each
// from 0 to 1.
Recipe sputterOf(float oil, float spread, float pitch);

} // namespace synth
