// Tests of walking around the chamber's rock: how the caver and the
// crawlers stop at its stalagmites and its wall, slide round them, crowd
// against them and flee round them, without ever standing inside either.
// They build small chambers by hand and run one system at a time, and
// share the helpers in rules_chamber_helpers.h with the chamber's other
// tests.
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

// Returns how far a crawler's body is from touching the caver's, which is 0
// or less when they touch.
float gapToCaverOf(const Crawler& crawler, const World& world) {
    return distance(crawler.pos, world.caver.pos) - kCaverSize -
           sizeOfKind(crawler.kind);
}

// Adds crawlers round a point, a number of them spread evenly along a
// circle from one way to another, in degrees.
void ringOfCrawlers(World& world, const Tuning& tuning, Vec2 middle,
                    float radius, int32_t count, float fromDegrees = 0.0f,
                    float toDegrees = 360.0f) {
    const float spread = toDegrees - fromDegrees;
    for (int32_t i = 0; i < count; ++i) {
        float share =
            (static_cast<float>(i) + 0.5f) / static_cast<float>(count);
        float degrees = fromDegrees + spread * share;
        Vec2 way = fromAngle(radians(degrees));
        addCrawler(world, tuning, middle + way * radius);
    }
}

} // namespace

// Walking around the rock --------------------------------------------------

TEST_CASE("Stalagmites \"block the way\": the caver stops at one it walks "
          "straight into") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addStalagmite(world, Vec2{60.0f, 0.0f}, 20.0f);
    for (int32_t step = 0; step < 3 * kStepsPerSecond; ++step) {
        walkCaver(world, tuning, Steer{100, 0});
        REQUIRE(gapToRock(world.chamber, world.caver.pos, kCaverSize) >=
                -kRockSlack);
    }
    // Its edge rests on the stalagmite's: 60 - 20 - 6 = 34.
    CHECK(world.caver.pos.x == doctest::Approx(34.0f).epsilon(0.001));
    CHECK(std::fabs(world.caver.pos.y) < 0.001f);
}

TEST_CASE("The caver slides round a stalagmite it walks into at a slant") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // Its middle lies 8 pixels to one side of the caver's way.
    addStalagmite(world, Vec2{60.0f, 8.0f}, 20.0f);
    for (int32_t step = 0; step < 3 * kStepsPerSecond; ++step) {
        walkCaver(world, tuning, Steer{100, 0});
        REQUIRE(gapToRock(world.chamber, world.caver.pos, kCaverSize) >=
                -kRockSlack);
    }
    // It went round the side away from the stalagmite's middle, and on.
    CHECK(world.caver.pos.x > 90.0f);
    CHECK(world.caver.pos.y < 0.0f);
}

TEST_CASE("The caver stops at the wall, and walks along it when steered "
          "into it at a slant") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.pos = Vec2{1000.0f, 0.0f};
    for (int32_t step = 0; step < 2 * kStepsPerSecond; ++step) {
        walkCaver(world, tuning, Steer{100, 0});
        REQUIRE(gapToWall(world.chamber, world.caver.pos, kCaverSize) >=
                -kRockSlack);
    }
    // Its edge rests on the wall, 1,050 out, so its middle is at 1,044.
    CHECK(world.caver.pos.x == doctest::Approx(1044.0f).epsilon(0.0001));
    CHECK(std::fabs(world.caver.pos.y) < 0.001f);

    // Steered into the wall at a slant, it walks along the wall's foot.
    for (int32_t step = 0; step < 3 * kStepsPerSecond; ++step) {
        walkCaver(world, tuning, Steer{100, 100});
        float gap = gapToWall(world.chamber, world.caver.pos, kCaverSize);
        REQUIRE(gap >= -kRockSlack);
        REQUIRE(gap <= 1.0f);
    }
    CHECK(world.caver.pos.y > 100.0f);
}

TEST_CASE("Whichever way the wall wanders, the caver walking into it stops "
          "at it") {
    Tuning tuning;
    World plain = playingWorld(tuning);
    // A small chamber whose wall wanders by 40 pixels, five times round.
    for (size_t way = 0; way < plain.chamber.wall.reach.size(); ++way) {
        double turn = static_cast<double>(way) * std::numbers::pi / 180.0;
        plain.chamber.wall.reach[way] =
            static_cast<float>(300.0 + 40.0 * std::sin(5.0 * turn));
    }
    for (int32_t way = 0; way < 16; ++way) {
        CAPTURE(way);
        World world = plain;
        const Steer steer = steerAt(22.5f * static_cast<float>(way) + 3.0f);
        for (int32_t step = 0; step < 8 * kStepsPerSecond; ++step) {
            walkCaver(world, tuning, steer);
            REQUIRE(gapToWall(world.chamber, world.caver.pos, kCaverSize) >=
                    -kRockSlack);
        }
        CHECK(gapToWall(world.chamber, world.caver.pos, kCaverSize) < 0.5f);
    }
}

TEST_CASE("A shove never carries the caver into rock") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addStalagmite(world, Vec2{60.0f, 0.0f}, 20.0f);
    // 4 pixels from the stalagmite, and shoved toward it, as by a bite.
    world.caver.pos = Vec2{30.0f, 0.0f};
    world.caver.knock = Vec2{110.0f, 0.0f};
    for (int32_t step = 0; step < kStepsPerSecond; ++step) {
        walkCaver(world, tuning, Steer{});
        REQUIRE(gapToRock(world.chamber, world.caver.pos, kCaverSize) >=
                -kRockSlack);
    }
    CHECK(world.caver.pos.x == doctest::Approx(34.0f).epsilon(0.001));
}

TEST_CASE("The Pale Crawler \"comes straight for you, turning aside around "
          "stalagmites\", and so does an elder") {
    for (CreatureKind kind :
         {CreatureKind::PaleCrawler, CreatureKind::ElderCrawler}) {
        CAPTURE(static_cast<int>(kind));
        Tuning tuning;
        World world = playingWorld(tuning);
        addStalagmite(world, Vec2{100.0f, 0.0f}, 28.0f);
        // Dead behind the stalagmite, seen from the caver.
        addCrawler(world, tuning, Vec2{200.0f, 0.0f}, kind);
        bool arrived = false;
        for (int32_t step = 0; step < 20 * kStepsPerSecond && !arrived;
             ++step) {
            moveCrawlers(world, tuning);
            REQUIRE(tightestCrawler(world) >= -kRockSlack);
            arrived = gapToCaverOf(crawlerAt(world, 0), world) <= 2.0f;
        }
        CHECK(arrived);
    }
}

TEST_CASE("A hit's shove never carries a crawler into rock") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addStalagmite(world, Vec2{100.0f, 0.0f}, 20.0f);
    // One shoved into the stalagmite, and one into the wall, each at the
    // speed of a hit's, from 5 pixels away.
    addCrawler(world, tuning, Vec2{70.0f, 0.0f}).knock = Vec2{120.0f, 0.0f};
    addCrawler(world, tuning, Vec2{0.0f, -1040.0f}).knock =
        Vec2{0.0f, -120.0f};
    float nearestStalagmite = 1e9f;
    float nearestWall = 1e9f;
    for (int32_t step = 0; step < kStepsPerSecond / 2; ++step) {
        moveCrawlers(world, tuning);
        REQUIRE(tightestCrawler(world) >= -kRockSlack);
        nearestStalagmite = std::min(
            nearestStalagmite,
            gapToStalagmites(world.chamber, crawlerAt(world, 0).pos,
                             kPaleSize));
        nearestWall = std::min(
            nearestWall,
            gapToWall(world.chamber, crawlerAt(world, 1).pos, kPaleSize));
    }
    // Each was carried up against what it was shoved into.
    CHECK(nearestStalagmite < 0.5f);
    CHECK(nearestWall < 0.5f);
}

TEST_CASE("A crawler wedged between the caver and a stalagmite is left "
          "overlapping the caver, never inside the rock") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // The gap between the caver's edge and the stalagmite's is 7 pixels,
    // too narrow for a crawler 10 across.
    addStalagmite(world, Vec2{20.0f, 0.0f}, 7.0f);
    addCrawler(world, tuning, Vec2{8.0f, 0.0f});
    std::vector<Event> events;
    biteCaver(world, tuning, events);
    CHECK(events.size() == 1u);
    CHECK(tightestCrawler(world) >= -kRockSlack);
    CHECK(gapToCaverOf(crawlerAt(world, 0), world) < 0.0f);
}

TEST_CASE("Crawlers crowd round a caver standing against a stalagmite, and "
          "none is ever pushed inside it") {
    Tuning tuning;
    // A caver that never falls, so that the crowd keeps pressing in.
    tuning.caverHealth = 1e6f;
    World world = playingWorld(tuning);
    // The caver's edge touches the stalagmite's.
    addStalagmite(world, Vec2{34.0f, 0.0f}, 28.0f);
    ringOfCrawlers(world, tuning, Vec2{}, 120.0f, 40);
    std::vector<Event> events;
    for (int32_t step = 0; step < 8 * kStepsPerSecond; ++step) {
        walkCaver(world, tuning, Steer{});
        REQUIRE(gapToRock(world.chamber, world.caver.pos, kCaverSize) >=
                -kRockSlack);
        moveCrawlers(world, tuning);
        REQUIRE(tightestCrawler(world) >= -kRockSlack);
        biteCaver(world, tuning, events);
        REQUIRE(tightestCrawler(world) >= -kRockSlack);
    }
    // They crowd round it, as many as fit beside the stalagmite, and bite.
    int32_t close = 0;
    for (const Crawler& crawler : world.crawlers) {
        close += gapToCaverOf(crawler, world) <= 4.0f ? 1 : 0;
    }
    CHECK(close >= 3);
    CHECK_FALSE(events.empty());
}

TEST_CASE("Crawlers crowd round a caver at the wall's foot, and none is "
          "ever pushed inside the wall") {
    Tuning tuning;
    tuning.caverHealth = 1e6f;
    World world = playingWorld(tuning);
    world.caver.pos = Vec2{1044.0f, 0.0f};
    // Half a ring of them, on the chamber's side of the caver.
    ringOfCrawlers(world, tuning, world.caver.pos, 120.0f, 30, 100.0f,
                   260.0f);
    std::vector<Event> events;
    for (int32_t step = 0; step < 8 * kStepsPerSecond; ++step) {
        walkCaver(world, tuning, Steer{100, 0});
        REQUIRE(gapToRock(world.chamber, world.caver.pos, kCaverSize) >=
                -kRockSlack);
        moveCrawlers(world, tuning);
        REQUIRE(tightestCrawler(world) >= -kRockSlack);
        biteCaver(world, tuning, events);
        REQUIRE(tightestCrawler(world) >= -kRockSlack);
    }
    // They crowd round it, as many as fit beside the wall.
    int32_t close = 0;
    for (const Crawler& crawler : world.crawlers) {
        close += gapToCaverOf(crawler, world) <= 4.0f ? 1 : 0;
    }
    CHECK(close >= 3);
}

TEST_CASE("After a fall, \"the crawlers close in and wait\", clear of the "
          "rock") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.health = 0.0f;
    addStalagmite(world, Vec2{34.0f, 0.0f}, 28.0f);
    ringOfCrawlers(world, tuning, Vec2{}, 100.0f, 30);
    for (int32_t step = 0; step < 10 * kStepsPerSecond; ++step) {
        moveCrawlers(world, tuning);
        REQUIRE(tightestCrawler(world) >= -kRockSlack);
    }
    // Those nearest wait at its edge, as many as fit beside the stalagmite.
    int32_t waiting = 0;
    for (const Crawler& crawler : world.crawlers) {
        waiting += gapToCaverOf(crawler, world) <= 4.0f ? 1 : 0;
    }
    CHECK(waiting >= 3);
}

TEST_CASE("After a win, a crawler flees round a stalagmite in its way, and "
          "is gone") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(10, 0);
    world.lamp.reach = 148.0f;
    addStalagmite(world, Vec2{60.0f, 0.0f}, 20.0f);
    // Between the caver and the stalagmite, so that it flees straight at
    // it.
    addCrawler(world, tuning, Vec2{30.0f, 0.0f});
    for (int32_t step = 0; step < 6 * kStepsPerSecond; ++step) {
        moveCrawlers(world, tuning);
        REQUIRE(tightestCrawler(world) >= -kRockSlack);
    }
    CHECK(world.crawlers.empty());
}
