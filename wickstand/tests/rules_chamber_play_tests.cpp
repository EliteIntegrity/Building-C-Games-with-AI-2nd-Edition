// Tests of the chamber in play: crawlers coming out of the dark clear of
// its rock and inside its wall, and whole runs in which nothing ever
// stands inside a stalagmite or the wall. They share the helpers in
// rules_chamber_helpers.h with the chamber's other tests.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <numbers>
#include <vector>

#include "base/angles.h"
#include "rules_chamber_helpers.h"
#include "rules_worlds.h"

namespace {

// Returns steering at full tilt from one point toward another.
Steer steerToward(Vec2 from, Vec2 to) {
    Vec2 way = normalized(to - from);
    return Steer{static_cast<int32_t>(std::lround(100.0f * way.x)),
                 static_cast<int32_t>(std::lround(100.0f * way.y))};
}

// Returns the design's numbers with one or two crawlers coming out every
// step, to gather many of them quickly.
Tuning everyStep() {
    Tuning tuning;
    tuning.crawlerRate = 1.5f * static_cast<float>(kStepsPerSecond);
    tuning.crawlerRateGrowth = 0.0f;
    tuning.crawlerRateCurve = 0.0f;
    return tuning;
}

// Brings crawlers out of the dark for a number of steps, with the clock
// standing still, and returns every one that came out. They're taken away
// again each step, so that none is brought back and the limit isn't met.
std::vector<Crawler> bringOut(World world, const Tuning& tuning,
                              int32_t steps) {
    Rng play(11, 2);
    std::vector<Crawler> out;
    for (int32_t i = 0; i < steps; ++i) {
        bringCrawlers(world, tuning, play);
        out.insert(out.end(), world.crawlers.begin(), world.crawlers.end());
        world.crawlers.clear();
    }
    return out;
}

// Adds a ring of big stalagmites, a number of them evenly round the
// middle, across the band where crawlers come out around a caver standing
// there in the light of 0:00.
void ringOfStalagmites(World& world, int32_t count) {
    for (int32_t i = 0; i < count; ++i) {
        float angle = kTau * static_cast<float>(i) / static_cast<float>(count);
        addStalagmite(world, fromAngle(angle) * 192.0f, 28.0f);
    }
}

// Returns the stalagmite whose edge is nearest a point, if there are any.
const Stalagmite* nearestStalagmite(const Chamber& chamber, Vec2 at) {
    const Stalagmite* nearest = nullptr;
    float nearestGap = 0.0f;
    for (const Stalagmite& stalagmite : chamber.stalagmites) {
        float gap = distance(at, stalagmite.pos) - stalagmite.size;
        if (!nearest || gap < nearestGap) {
            nearest = &stalagmite;
            nearestGap = gap;
        }
    }
    return nearest;
}

// The ways a whole run below is steered.
enum class Walking : uint8_t {
    ToTheWall,       // out to the wall, then along it, pressed against it
    AtAStalagmite,   // to the nearest stalagmite, then pressed against it
    Wandering,       // turning every three quarters of a second
};

// Returns the steering for a step of a whole run, as one of the ways of
// walking, from how the world stands.
Steer steeringFor(Walking walking, const World& world, int32_t step) {
    const Vec2 at = world.caver.pos;
    switch (walking) {
    case Walking::ToTheWall: {
        if (gapToWall(world.chamber, at, kCaverSize) > 3.0f) {
            return steerAt(17.0f);
        }
        Vec2 out = normalized(at);
        Vec2 along = perp(out);
        return steerToward(Vec2{}, along + out * 0.5f);
    }
    case Walking::AtAStalagmite: {
        const Stalagmite* nearest = nearestStalagmite(world.chamber, at);
        return nearest ? steerToward(at, nearest->pos) : Steer{};
    }
    case Walking::Wandering: {
        int32_t turn = step / 90;
        return Steer{(turn * 37) % 201 - 100, (turn * 53) % 201 - 100};
    }
    }
    return Steer{};
}

} // namespace

// Coming out of the dark --------------------------------------------------

TEST_CASE("No crawler comes out of the dark inside a stalagmite, and each "
          "still comes \"14 to 70 pixels past\" the light's edge") {
    Tuning tuning = everyStep();
    World world = playingWorld(tuning);
    // Big stalagmites, across the band where they come out.
    ringOfStalagmites(world, 12);
    std::vector<Crawler> out = bringOut(world, tuning, 1500);
    REQUIRE(out.size() >= 2000u);
    float nearest = 1e9f;
    float farthest = 0.0f;
    float tightest = 1e9f;
    for (const Crawler& crawler : out) {
        float away = length(crawler.pos);
        nearest = std::min(nearest, away);
        farthest = std::max(farthest, away);
        tightest = std::min(tightest,
                            gapToStalagmites(world.chamber, crawler.pos,
                                             sizeOfKind(crawler.kind)));
    }
    CHECK(tightest >= -kRockSlack);
    CHECK(nearest >= 164.0f - 0.01f);
    CHECK(farthest <= 220.0f + 0.01f);
}

TEST_CASE("No crawler comes out beyond the wall, near which the caver "
          "stands") {
    Tuning tuning = everyStep();
    World world = playingWorld(tuning);
    // The light reaches 150, and the wall is 100 beyond the caver.
    world.caver.pos = Vec2{950.0f, 0.0f};
    std::vector<Crawler> out = bringOut(world, tuning, 1500);
    REQUIRE(out.size() >= 2000u);
    float nearest = 1e9f;
    float farthest = 0.0f;
    float tightest = 1e9f;
    for (const Crawler& crawler : out) {
        float away = distance(crawler.pos, world.caver.pos);
        nearest = std::min(nearest, away);
        farthest = std::max(farthest, away);
        tightest = std::min(tightest, gapToWall(world.chamber, crawler.pos,
                                                sizeOfKind(crawler.kind)));
    }
    CHECK(tightest >= -kRockSlack);
    CHECK(nearest >= 164.0f - 0.01f);
    CHECK(farthest <= 220.0f + 0.01f);
}

TEST_CASE("A crawler left far behind comes back out of the dark clear of "
          "the rock") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    world.clock = clockAt(2, 0);
    ringOfStalagmites(world, 12);
    // Ten crawlers 260 pixels past the light's edge.
    for (int32_t i = 0; i < 10; ++i) {
        addCrawler(world, tuning,
                   Vec2{0.0f, -410.0f - static_cast<float>(i)});
    }
    Rng play(11, 2);
    for (int32_t step = 0; step < 10; ++step) {
        bringCrawlers(world, tuning, play);
    }
    REQUIRE(world.crawlers.size() == 10u);
    for (const Crawler& crawler : world.crawlers) {
        CAPTURE(crawler.id);
        CHECK(length(crawler.pos) >= 164.0f - 0.01f);
        CHECK(length(crawler.pos) <= 220.0f + 0.01f);
        CHECK(gapToRock(world.chamber, crawler.pos, kPaleSize) >= -kRockSlack);
    }
}

TEST_CASE("A crawler that can find no spot clear of the rock doesn't come "
          "out") {
    Tuning tuning = everyStep();
    World world = playingWorld(tuning);
    // A wall so near that the light reaches past it all the way round.
    world.chamber.wall.reach.fill(100.0f);
    Rng play(11, 2);
    for (int32_t step = 0; step < 600; ++step) {
        bringCrawlers(world, tuning, play);
    }
    CHECK(world.crawlers.empty());
    CHECK(world.nextId == 1);
}

// Whole runs -------------------------------------------------------------

TEST_CASE("Whole runs: nothing ever stands inside a stalagmite or the "
          "wall") {
    // A caver hard to fell, so that each run goes on the whole time, and
    // the crowd keeps pressing in.
    Tuning tuning;
    tuning.caverHealth = 1000.0f;
    // Each way of walking, in a chamber of its own.
    const Walking ways[] = {Walking::ToTheWall, Walking::AtAStalagmite,
                            Walking::Wandering};
    const uint64_t seeds[] = {3, 1234, 2026};
    for (size_t way = 0; way < 3; ++way) {
        const Walking walking = ways[way];
        CAPTURE(way);
        Run run(seeds[way], tuning);
        run.light();
        int32_t choices = 0;
        float leastWall = 1e9f;
        float leastStalagmite = 1e9f;
        for (int32_t step = 0; step < 30 * kStepsPerSecond; ++step) {
            while (run.offer()) {
                run.choose(choices++ % 3);
            }
            run.step(steeringFor(walking, run.world(), step));
            const World& world = run.world();
            CAPTURE(step);
            REQUIRE(gapToRock(world.chamber, world.caver.pos, kCaverSize) >=
                    -kRockSlack);
            REQUIRE(tightestCrawler(world) >= -kRockSlack);
            leastWall = std::min(
                leastWall,
                gapToWall(world.chamber, world.caver.pos, kCaverSize));
            leastStalagmite = std::min(
                leastStalagmite,
                gapToStalagmites(world.chamber, world.caver.pos, kCaverSize));
        }
        // Each way of walking took the caver where it meant to go.
        if (walking == Walking::ToTheWall) {
            CHECK(leastWall < 0.5f);
        }
        if (walking == Walking::AtAStalagmite) {
            CHECK(leastStalagmite < 0.5f);
        }
    }
}
