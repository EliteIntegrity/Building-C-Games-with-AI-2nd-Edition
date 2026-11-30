// Helpers that the chamber's files of tests share: the sizes of the caver
// and the crawlers, how near the crawler nearest to standing inside rock
// is to it, and steering at full tilt along a way. Each file's other
// helpers are its own.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "base/angles.h"
#include "rules_worlds.h"

// The caver's size, and a Pale Crawler's and an Elder Crawler's, from the
// design's tables.
inline constexpr float kCaverSize = 6.0f;
inline constexpr float kPaleSize = 5.0f;
inline constexpr float kElderSize = 8.5f;

// Returns a creature's size, from the design's tables.
inline float sizeOfKind(CreatureKind kind) {
    return kind == CreatureKind::ElderCrawler ? kElderSize : kPaleSize;
}

// Returns how far the crawler nearest to standing inside rock is from it:
// below 0 if one is inside, or a great distance if there are no crawlers.
inline float tightestCrawler(const World& world) {
    float tightest = 1e9f;
    for (const Crawler& crawler : world.crawlers) {
        tightest = std::min(tightest,
                            gapToRock(world.chamber, crawler.pos,
                                      sizeOfKind(crawler.kind)));
    }
    return tightest;
}

// Returns steering at full tilt along a way, an angle in degrees.
inline Steer steerAt(float degrees) {
    Vec2 way = fromAngle(radians(degrees));
    return Steer{static_cast<int32_t>(std::lround(100.0f * way.x)),
                 static_cast<int32_t>(std::lround(100.0f * way.y))};
}
