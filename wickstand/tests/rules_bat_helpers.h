// Helpers that the Drip Bats' files of tests share: a bat's size, how near
// the caver and a bat come when they touch, the steps a tell and a flutter
// take, and moving the bats once. Each file's other helpers are its own.
#pragma once

#include <cstdint>
#include <vector>

#include "rules_worlds.h"

// A Drip Bat's size, from the design's table.
inline constexpr float kBatSize = 4.0f;

// How near the caver's middle and a bat's come when they touch: the
// caver's 6 and the bat's 4.
inline constexpr float kTouching = 6.0f + kBatSize;

// The steps a tell takes: "it stops in the air for 0.6 seconds".
inline constexpr int32_t kTellSteps = 72;

// The steps a flutter takes: "the bat flutters low and slow ... for 1
// second".
inline constexpr int32_t kSpentSteps = 120;

// Moves the bats once, and returns what that reported.
inline std::vector<Event> batsOnce(World& world, const Tuning& tuning,
                                   Rng& play) {
    std::vector<Event> events;
    moveBats(world, tuning, play, events);
    return events;
}
