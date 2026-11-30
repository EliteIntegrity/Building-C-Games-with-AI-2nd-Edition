// Tests of the rings of crawlers: when they come and how many, where they
// gather, how long they wait and how they rush in together, and what
// happens where a ring meets the wall, the stalagmites, the limit of 300
// and the rest of what comes out of the dark. Most build a small world by
// hand and run bringRing or moveCrawlers alone, or a step of play.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "base/angles.h"
#include "rules_worlds.h"

namespace {

// A Pale Crawler's size, from the design's table.
constexpr float kPaleSize = 5.0f;

// Brings a ring out of the dark, if the clock is at a ring's time, and
// returns what that reported.
std::vector<Event> ringOnce(World& world, const Tuning& tuning, Rng& play) {
    std::vector<Event> events;
    bringRing(world, tuning, play, events);
    return events;
}

// Moves the crawlers for a number of steps.
void moveFor(World& world, const Tuning& tuning, int32_t steps) {
    for (int32_t i = 0; i < steps; ++i) {
        moveCrawlers(world, tuning);
    }
}

} // namespace

TEST_CASE("\"At 2:30, 5:00, 7:30 and 9:00, crawlers come out all around "
          "you at once, just beyond the light: 10 of them, then 16, 22 and "
          "28.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(11, 2);
    std::vector<Event> events;
    std::vector<int32_t> clocks;
    std::vector<size_t> sizes;
    // Each time on the clock is met once, as it is in play.
    for (int32_t clock = 1; clock < clockAt(10, 0); ++clock) {
        world.clock = clock;
        size_t before = events.size();
        bringRing(world, tuning, play, events);
        if (events.size() == before) {
            REQUIRE(world.crawlers.empty());
            continue;
        }
        clocks.push_back(clock);
        sizes.push_back(world.crawlers.size());
        world.crawlers.clear();
    }
    CHECK(clocks == std::vector<int32_t>{clockAt(2, 30), clockAt(5, 0),
                                         clockAt(7, 30), clockAt(9, 0)});
    CHECK(sizes == std::vector<size_t>{10, 16, 22, 28});
    REQUIRE(events.size() == 4u);
    for (size_t i = 0; i < 4; ++i) {
        CAPTURE(i);
        CHECK(events[i].kind == EventKind::Ring);
        // Which ring it is, so the last can say "The last minute".
        CHECK(events[i].count == static_cast<int32_t>(i) + 1);
        CHECK(events[i].at == world.caver.pos);
    }
}

TEST_CASE("A ring's crawlers gather \"just beyond the light\", 34 to 44 "
          "pixels past its edge, evenly round the caver") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(9, 0);
    // The steady reach at 9:00.
    world.lamp.reach = 67.2f;
    world.nextId = 50;
    Rng play(11, 2);
    CHECK(kindsOf(ringOnce(world, tuning, play)) == "Ring");
    REQUIRE(world.crawlers.size() == 28u);
    CHECK(world.nextId == 78);
    std::vector<float> angles;
    for (size_t i = 0; i < world.crawlers.size(); ++i) {
        const Crawler& crawler = world.crawlers[i];
        CAPTURE(i);
        CHECK(crawler.id == 50 + static_cast<int32_t>(i));
        CHECK(crawler.kind == CreatureKind::PaleCrawler);
        CHECK(crawler.vel == Vec2{});
        CHECK(crawler.knock == Vec2{});
        float away = length(crawler.pos);
        CHECK(away >= 67.2f + 34.0f - 0.01f);
        CHECK(away <= 67.2f + 44.0f + 0.01f);
        // At 9:00: "Health 9, +2 a minute", "Damage 4, +0.3 a minute", and
        // "Speed 30, +1.4 a minute", each "from 0.9 to 1.12 times its
        // speed".
        CHECK(crawler.health == doctest::Approx(27.0f));
        CHECK(crawler.damage == doctest::Approx(6.7f));
        CHECK(crawler.speed >= 0.9f * 42.6f - 0.001f);
        CHECK(crawler.speed <= 1.12f * 42.6f + 0.001f);
        angles.push_back(angleOf(crawler.pos));
    }
    // Evenly round: each a 28th of a turn from the next, give or take a
    // nudge of up to 2.9 degrees for each of the two.
    std::sort(angles.begin(), angles.end());
    const float even = kTau / 28.0f;
    for (size_t i = 0; i < angles.size(); ++i) {
        float next = i + 1 < angles.size() ? angles[i + 1] : angles[0] + kTau;
        float gap = next - angles[i];
        CAPTURE(i);
        CHECK(gap >= even - radians(5.8f) - 1e-4f);
        CHECK(gap <= even + radians(5.8f) + 1e-4f);
    }
}

TEST_CASE("\"They wait for 1.6 to 2 seconds, a ring of eyes in the dark, and "
          "then rush in together.\"") {
    Tuning tuning;
    // One wait for each ring, drawn afresh, from 1.6 to 2 seconds.
    int32_t shortest = kNoTurn;
    int32_t longest = 0;
    for (uint64_t seed = 1; seed <= 100; ++seed) {
        CAPTURE(seed);
        World world = playingWorld(tuning);
        world.clock = clockAt(2, 30);
        Rng play(seed, 2);
        ringOnce(world, tuning, play);
        REQUIRE(world.crawlers.size() == 10u);
        const int32_t wait = world.crawlers[0].wait;
        for (const Crawler& crawler : world.crawlers) {
            REQUIRE(crawler.wait == wait);
        }
        CHECK(wait >= stepsFor(1.6f) - 1);
        CHECK(wait <= stepsFor(2.0f) + 1);
        shortest = std::min(shortest, wait);
        longest = std::max(longest, wait);
    }
    CHECK(shortest < stepsFor(1.65f));
    CHECK(longest > stepsFor(1.95f));

    // They stand where they gathered while they wait, and all set off in
    // the same step, for the caver.
    World world = playingWorld(tuning);
    world.clock = clockAt(2, 30);
    world.lamp.reach = 127.0f;
    Rng play(11, 2);
    ringOnce(world, tuning, play);
    REQUIRE(world.crawlers.size() == 10u);
    const int32_t wait = world.crawlers[0].wait;
    REQUIRE(wait > 0);
    std::vector<Vec2> gathered;
    for (const Crawler& crawler : world.crawlers) {
        gathered.push_back(crawler.pos);
    }
    for (int32_t step = 0; step < wait; ++step) {
        moveCrawlers(world, tuning);
        for (size_t i = 0; i < gathered.size(); ++i) {
            REQUIRE(world.crawlers[i].pos == gathered[i]);
        }
    }
    for (const Crawler& crawler : world.crawlers) {
        CHECK(crawler.wait == 0);
    }
    moveCrawlers(world, tuning);
    for (size_t i = 0; i < gathered.size(); ++i) {
        CAPTURE(i);
        CHECK(length(world.crawlers[i].pos) < length(gathered[i]));
    }
    moveFor(world, tuning, kStepsPerSecond);
    for (size_t i = 0; i < gathered.size(); ++i) {
        CHECK(length(world.crawlers[i].pos) < length(gathered[i]) - 20.0f);
    }
}

TEST_CASE("A ring that meets the wall comes out all on the open floor round "
          "the caver, still just beyond the light") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // The wall is 60 pixels beyond the caver, and the light reaches 150,
    // so much of the ring would be beyond the wall.
    world.caver.pos = Vec2{990.0f, 0.0f};
    world.clock = clockAt(2, 30);
    Rng play(11, 2);
    CHECK(kindsOf(ringOnce(world, tuning, play)) == "Ring");
    // All 10 come, and none inside the wall.
    REQUIRE(world.crawlers.size() == 10u);
    for (const Crawler& crawler : world.crawlers) {
        CAPTURE(crawler.id);
        CHECK(gapToRock(world.chamber, crawler.pos, kPaleSize) >=
              -kRockSlack);
        float away = distance(crawler.pos, world.caver.pos);
        CHECK(away >= 184.0f - 0.01f);
        CHECK(away <= 194.0f + 0.01f);
    }
}

TEST_CASE("A ring that meets stalagmites comes out clear of them") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(2, 30);
    // Six stalagmites across the band where the ring gathers, 184 to 194
    // pixels out.
    for (int32_t i = 0; i < 6; ++i) {
        float angle = kTau * static_cast<float>(i) / 6.0f;
        addStalagmite(world, fromAngle(angle) * 189.0f, 20.0f);
    }
    Rng play(11, 2);
    for (int32_t ring = 0; ring < 20; ++ring) {
        CAPTURE(ring);
        world.crawlers.clear();
        ringOnce(world, tuning, play);
        REQUIRE(world.crawlers.size() == 10u);
        for (const Crawler& crawler : world.crawlers) {
            CHECK(gapToRock(world.chamber, crawler.pos, kPaleSize) >=
                  -kRockSlack);
            CHECK(length(crawler.pos) >= 184.0f - 0.01f);
            CHECK(length(crawler.pos) <= 194.0f + 0.01f);
        }
    }
}

TEST_CASE("A ring with no open floor round the caver still rumbles, but none "
          "of it comes out") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // A wall so near that all the band where a ring gathers is beyond it.
    world.chamber.wall.reach.fill(170.0f);
    world.clock = clockAt(2, 30);
    Rng play(11, 2);
    CHECK(kindsOf(ringOnce(world, tuning, play)) == "Ring");
    CHECK(world.crawlers.empty());
    CHECK(world.nextId == 1);
}

TEST_CASE("A ring comes out under \"No more than 300 creatures are out at "
          "once\", the bats counted too") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(2, 30);
    for (int32_t i = 0; i < 293; ++i) {
        addCrawler(world, tuning, Vec2{0.0f, 400.0f});
    }
    addBat(world, tuning, Vec2{150.0f, 0.0f});
    addBat(world, tuning, Vec2{-150.0f, 0.0f});
    Rng play(11, 2);
    // Only 5 of the 10 have room, and the rest never come.
    CHECK(kindsOf(ringOnce(world, tuning, play)) == "Ring");
    CHECK(world.crawlers.size() == 298u);
    CHECK(creaturesIn(world) == 300u);
    // With no room at all, the ring still comes, but none of it is out.
    world.clock = clockAt(5, 0);
    std::vector<Event> events = ringOnce(world, tuning, play);
    REQUIRE(kindsOf(events) == "Ring");
    CHECK(events[0].count == 2);
    CHECK(creaturesIn(world) == 300u);
}

TEST_CASE("A ring of no crawlers doesn't come at all") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    world.clock = clockAt(2, 30);
    Rng play(11, 2);
    CHECK(ringOnce(world, tuning, play).empty());
    CHECK(world.crawlers.empty());
}

TEST_CASE("When room is short, a step of play brings out the ring first, "
          "then a pair of bats, and then the crawlers at the steady rate") {
    Tuning tuning;
    tuning.caverHealth = 1e6f;
    World world = playingWorld(tuning);
    world.clock = clockAt(2, 30) - 1;
    world.pick.readyIn = kNoTurn;
    // 290 crawlers far out in the dark, in two rings of their own.
    for (int32_t i = 0; i < 290; ++i) {
        float radius = i % 2 == 0 ? 300.0f : 330.0f;
        float angle = kTau * static_cast<float>(i / 2) / 145.0f;
        addCrawler(world, tuning, fromAngle(angle) * radius);
    }
    // A pair of bats is due, and so is a crawler at the steady rate.
    REQUIRE(world.pairDue <= clockAt(2, 30));
    world.crawlersDue = 0.999f;
    Rng play(5, 2);
    std::vector<Event> events;
    playStep(world, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) == "Ring");
    CHECK(world.crawlers.size() == 300u);
    CHECK(world.bats.empty());

    // Two crawlers fall, and in the next step the pair comes, before any
    // crawler at the rate.
    world.crawlers.erase(world.crawlers.begin(), world.crawlers.begin() + 2);
    world.crawlersDue = 0.999f;
    events.clear();
    playStep(world, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) == "BatPair");
    CHECK(world.bats.size() == 2u);
    CHECK(creaturesIn(world) == 300u);
}

TEST_CASE("A crawler waiting in its ring still bites a caver who walks into "
          "it") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addCrawler(world, tuning, Vec2{10.0f, 0.0f}).wait = 100;
    std::vector<Event> events;
    biteCaver(world, tuning, events);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].kind == EventKind::CaverHurt);
    CHECK(world.caver.health == doctest::Approx(46.0f));
}

TEST_CASE("A wait holds a ring only while the run goes on: after a fall its "
          "crawlers close in, and after a win they flee") {
    Tuning tuning;
    World fallen = playingWorld(tuning);
    fallen.caver.health = 0.0f;
    addCrawler(fallen, tuning, Vec2{180.0f, 0.0f}).wait = 200;
    moveFor(fallen, tuning, kStepsPerSecond);
    CHECK(crawlerAt(fallen, 0).pos.x < 175.0f);

    World won = playingWorld(tuning);
    won.clock = clockAt(10, 0);
    won.lamp.reach = 148.0f;
    addCrawler(won, tuning, Vec2{180.0f, 0.0f}).wait = 200;
    moveFor(won, tuning, kStepsPerSecond);
    CHECK(crawlerAt(won, 0).pos.x > 185.0f);
}
