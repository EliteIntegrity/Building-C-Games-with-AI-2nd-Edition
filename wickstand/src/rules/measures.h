// The measures the systems share, as rules/systems.h sets them out: times
// turned into steps, each kind of creature's size, shove and spark, the gap
// between a body and the caver's, how a run's end is told from the world
// alone, when a bat is taking its turn, and the wall, which is all of the
// rock that stops a bat. It also raises an upgrade a level, as a card and
// the dev screen's gift both do. The chamber's rock as the caver and the
// crawlers meet it is measured in rules/chamber.h. Like the systems, these
// are the rules' own.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "base/vec2.h"
#include "rules/chamber.h"
#include "rules/run.h"
#include "rules/tuning.h"
#include "rules/world.h"

// The length of steering that walks the caver at full speed.
inline constexpr float kFullSteer = 100.0f;

// How many fixed steps a minute of the run takes.
inline constexpr float kStepsPerMinute = 60.0f * kStepsPerSecond;

// Returns how many fixed steps a length of time takes, to the nearest one.
inline int32_t stepsIn(float seconds) {
    return static_cast<int32_t>(std::round(seconds * kStepsPerSecond));
}

// Returns the time a number of steps takes, in seconds.
inline float secondsIn(int32_t steps) {
    return static_cast<float>(steps) / static_cast<float>(kStepsPerSecond);
}

// Returns how far along a countdown or a stage is, from 0 to 1: steps
// taken out of a whole. A stage that takes no steps is always over.
inline float progress(int32_t steps, int32_t whole) {
    if (whole <= 0) {
        return 1.0f;
    }
    float share = static_cast<float>(steps) / static_cast<float>(whole);
    return share < 0.0f ? 0.0f : (share > 1.0f ? 1.0f : share);
}

// Says whether the run is won, which it is once the clock has reached the
// run's length.
inline bool isWon(const World& world, const Tuning& tuning) {
    return world.clock >= stepsIn(tuning.runSeconds);
}

// Says whether the caver has fallen, which it has when its health is 0.
inline bool hasFallen(const World& world) {
    return world.caver.health <= 0.0f;
}

// Returns how many levels of one upgrade the caver has taken.
inline int32_t levelIn(const World& world, Upgrade upgrade) {
    return world.upgrades[static_cast<size_t>(upgrade)];
}

// Raises an upgrade a level, whatever its most levels: Stout Heart also
// raises the caver's most health and heals it, and Field Dressing heals it,
// never above its most. Taking a card does this, and so does the dev
// screen's giveUpgrade in rules/run.h.
inline void raiseUpgrade(World& world, const Tuning& tuning,
                         Upgrade upgrade) {
    ++world.upgrades[static_cast<size_t>(upgrade)];
    Caver& caver = world.caver;
    if (upgrade == Upgrade::stout_heart) {
        caver.maxHealth += tuning.stoutHeartHealth;
        caver.health =
            std::min(caver.maxHealth, caver.health + tuning.stoutHeartHealth);
    } else if (upgrade == Upgrade::field_dressing) {
        caver.health = std::min(caver.maxHealth,
                                caver.health + tuning.fieldDressingHealth);
    }
}

// Returns a kind of creature's size, from its middle to its edge.
inline float sizeOf(CreatureKind kind, const Tuning& tuning) {
    switch (kind) {
    case CreatureKind::ElderCrawler:
        return tuning.elderSize;
    case CreatureKind::DripBat:
        return tuning.batSize;
    case CreatureKind::PaleCrawler:
        break;
    }
    return tuning.paleSize;
}

// Returns the speed of the shove a hit gives a kind of creature.
inline float knockOf(CreatureKind kind, const Tuning& tuning) {
    switch (kind) {
    case CreatureKind::ElderCrawler:
        return tuning.elderKnock;
    case CreatureKind::DripBat:
        return tuning.batKnock;
    case CreatureKind::PaleCrawler:
        break;
    }
    return tuning.paleKnock;
}

// Returns what the spark a kind of creature drops is worth.
inline int32_t worthOf(CreatureKind kind, const Tuning& tuning) {
    switch (kind) {
    case CreatureKind::ElderCrawler:
        return tuning.elderSparks;
    case CreatureKind::DripBat:
        return tuning.batSparks;
    case CreatureKind::PaleCrawler:
        break;
    }
    return tuning.paleSparks;
}

// Returns the way from one point to another, one long, or the way along x
// if the two are the same point.
inline Vec2 wayFrom(Vec2 from, Vec2 to) {
    Vec2 way = normalized(to - from);
    return way == Vec2{} ? Vec2{1.0f, 0.0f} : way;
}

// Returns the gap between a body of a size at a point and the caver's
// body, which is 0 or less when they touch.
inline float gapToCaver(Vec2 pos, float size, const World& world,
                        const Tuning& tuning) {
    return distance(pos, world.caver.pos) - tuning.caverSize - size;
}

// Returns the gap between a crawler's body and the caver's, which is 0 or
// less when they touch.
inline float gapToCaver(const Crawler& crawler, const World& world,
                        const Tuning& tuning) {
    return gapToCaver(crawler.pos, sizeOf(crawler.kind, tuning), world,
                      tuning);
}

// Returns the gap between a bat's body and the caver's, which is 0 or less
// when they touch.
inline float gapToCaver(const Bat& bat, const World& world,
                        const Tuning& tuning) {
    return gapToCaver(bat.pos, tuning.batSize, world, tuning);
}

// Says whether a bat is taking its turn, which it is while it's in its
// tell or its swoop.
inline bool takingTurn(const Bat& bat) {
    return bat.move == BatMove::Tell || bat.move == BatMove::Swoop;
}

// Makes a bat spent, fluttering low and slow along a way, a way one long,
// at spentSpeed, for spentSeconds.
inline void spendBat(Bat& bat, Vec2 way, const Tuning& tuning) {
    bat.move = BatMove::Spent;
    bat.left = stepsIn(tuning.spentSeconds);
    bat.vel = way * tuning.spentSpeed;
}

// Says whether a body of a size at a point stands inside a chamber's wall,
// which it does when its middle is farther from the chamber's middle than
// the wall's reach along the way out to it, less its size. The wall is all
// of the rock that stops a bat.
inline bool inWall(const Chamber& chamber, Vec2 pos, float size) {
    return length(pos) > wallReach(chamber.wall, angleOf(pos)) - size;
}

// Returns where a body of a size at a point is pushed back inside a
// chamber's wall to: straight back toward the chamber's middle, to the
// wall's edge, or the same point if it's clear of the wall. Stalagmites
// are open air to it, as they are to a bat.
inline Vec2 insideWall(const Chamber& chamber, Vec2 pos, float size) {
    float out = length(pos);
    float limit = wallReach(chamber.wall, angleOf(pos)) - size;
    if (out <= limit || out <= 0.0f) {
        return pos;
    }
    return pos * (std::max(limit, 0.0f) / out);
}

// Pushes every crawler that overlaps the caver back out to its edge, so
// that none can climb over it. One that this pushes into rock is pushed
// back out of the rock, so that it's left overlapping the caver rather than
// inside rock.
inline void pushOutOfCaver(World& world, const Tuning& tuning,
                           const Rock& rock) {
    const Vec2 middle = world.caver.pos;
    for (Crawler& crawler : world.crawlers) {
        float size = sizeOf(crawler.kind, tuning);
        float edge = tuning.caverSize + size;
        if (distanceSq(crawler.pos, middle) < edge * edge) {
            crawler.pos = middle + wayFrom(middle, crawler.pos) * edge;
            crawler.pos = rock.pushOut(crawler.pos, size);
        }
    }
}
