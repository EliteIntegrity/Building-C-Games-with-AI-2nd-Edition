// Tests of the chamber's layout: how a run lays it out afresh from its
// seed, and the rules its layout keeps over many seeds. They read the
// chamber a run lays out, as the game makes it. How the caver and the
// crawlers walk around its rock is tested in rules_chamber_walk_tests.cpp,
// and creatures coming out of the dark and whole runs in
// rules_chamber_play_tests.cpp, which share rules_chamber_helpers.h.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <numbers>
#include <vector>

#include "base/angles.h"
#include "rules_worlds.h"

namespace {

// How many seeds the layout's rules are checked over.
constexpr uint64_t kSeeds = 300;

// Returns the chamber a run lays out from a seed, with the design's
// numbers.
Chamber chamberOf(uint64_t seed) { return Run(seed).world().chamber; }

} // namespace

// The layout ---------------------------------------------------------------

TEST_CASE("\"The chamber is laid out afresh for each run, from the run's "
          "seed\": the same seed lays out the same chamber") {
    for (uint64_t seed : {1ull, 42ull, 2026ull, 18446744073709551557ull}) {
        CAPTURE(seed);
        const Chamber chamber = chamberOf(seed);
        CHECK(chamberOf(seed) == chamber);
        // It's there on the title, and lighting the lamp and playing on
        // move nothing in it.
        Run run(seed);
        CHECK(run.world().chamber == chamber);
        run.light();
        for (int32_t step = 0; step < 10 * kStepsPerSecond; ++step) {
            run.step(Steer{});
        }
        CHECK(run.world().chamber == chamber);
    }
}

TEST_CASE("A chamber comes from the layout stream alone, the same each "
          "time") {
    Tuning tuning;
    Rng first(77, 1);
    Rng again(77, 1);
    Rng other(77, 2);
    const Chamber chamber = layChamber(tuning, first);
    CHECK(layChamber(tuning, again) == chamber);
    CHECK_FALSE(layChamber(tuning, other) == chamber);
}

TEST_CASE("Another seed lays out another chamber: its wall, its "
          "stalagmites and its lost cavers all differ") {
    std::vector<Chamber> chambers;
    for (uint64_t seed = 1; seed <= 60; ++seed) {
        chambers.push_back(chamberOf(seed));
    }
    for (size_t a = 0; a < chambers.size(); ++a) {
        for (size_t b = a + 1; b < chambers.size(); ++b) {
            CAPTURE(a + 1);
            CAPTURE(b + 1);
            REQUIRE_FALSE(chambers[a].wall == chambers[b].wall);
            REQUIRE_FALSE(chambers[a].stalagmites == chambers[b].stalagmites);
            REQUIRE_FALSE(chambers[a].lostCavers == chambers[b].lostCavers);
        }
    }
}

TEST_CASE("A world built by hand starts in a plain chamber: a round wall "
          "1,050 pixels out, with nothing in it") {
    Tuning tuning;
    const World world = startingWorld(tuning);
    for (float reach : world.chamber.wall.reach) {
        REQUIRE(reach == 1050.0f);
    }
    CHECK(world.chamber.stalagmites.empty());
    CHECK(world.chamber.lostCavers.empty());
    for (int32_t degrees = -720; degrees <= 720; degrees += 15) {
        CAPTURE(degrees);
        float angle = radians(static_cast<float>(degrees));
        CHECK(wallReach(world.chamber.wall, angle) ==
              doctest::Approx(1050.0f));
    }
}

TEST_CASE("The wall's reach along a way blends evenly between the ways "
          "it's held at") {
    Wall wall;
    for (size_t way = 0; way < wall.reach.size(); ++way) {
        wall.reach[way] = 1000.0f + static_cast<float>(way);
    }
    // At a way it's held at, and halfway to the next.
    CHECK(wallReach(wall, 0.0f) == doctest::Approx(1000.0f));
    CHECK(wallReach(wall, radians(10.0f)) == doctest::Approx(1010.0f));
    CHECK(wallReach(wall, radians(10.5f)) == doctest::Approx(1010.5f));
    CHECK(wallReach(wall, radians(90.0f)) == doctest::Approx(1090.0f));
    CHECK(wallReach(wall, kPi) == doctest::Approx(1180.0f));
    // Past the last way, it blends back to the first, 359 pixels in a
    // degree, so rounding in the angle shows more here.
    CHECK(wallReach(wall, radians(359.5f)) ==
          doctest::Approx(1179.5f).epsilon(1e-4));
    // Angles below 0, or past a whole turn, come round to the same ways.
    CHECK(wallReach(wall, -kPi) == doctest::Approx(1180.0f));
    CHECK(wallReach(wall, radians(-0.5f)) ==
          doctest::Approx(1179.5f).epsilon(1e-4));
    CHECK(wallReach(wall, radians(-90.0f)) == doctest::Approx(1270.0f));
    CHECK(wallReach(wall, radians(730.0f)) == doctest::Approx(1010.0f));

    // All the way round a wall that wanders, the rules' reading agrees with
    // the tests' own, to a hundredth of a pixel.
    Wall wandering;
    for (size_t way = 0; way < wandering.reach.size(); ++way) {
        double turn = static_cast<double>(way) * std::numbers::pi / 180.0;
        wandering.reach[way] =
            static_cast<float>(1000.0 + 40.0 * std::sin(7.0 * turn));
    }
    for (int32_t tenth = -7200; tenth <= 7200; ++tenth) {
        float angle = radians(static_cast<float>(tenth) / 10.0f);
        float reach = wallReach(wandering, angle);
        float expected = wallAt(wandering, angle);
        if (std::fabs(reach - expected) > 0.01f) {
            CAPTURE(tenth);
            CAPTURE(expected);
            REQUIRE(std::fabs(reach - expected) <= 0.01f);
        }
    }
}

TEST_CASE("\"It's a round cave about 2,100 pixels across, a little over "
          "three screens wide, and its wall wanders in and out.\"") {
    for (uint64_t seed = 1; seed <= kSeeds; ++seed) {
        CAPTURE(seed);
        const Wall wall = chamberOf(seed).wall;
        float nearest = 1e9f;
        float farthest = 0.0f;
        float steepest = 0.0f;
        double total = 0.0;
        for (size_t way = 0; way < wall.reach.size(); ++way) {
            float reach = wall.reach[way];
            float next = wall.reach[(way + 1) % wall.reach.size()];
            nearest = std::min(nearest, reach);
            farthest = std::max(farthest, reach);
            steepest = std::max(steepest, std::fabs(next - reach));
            total += reach;
        }
        double across = 2.0 * total / static_cast<double>(kWallWays);
        // About 2,100 pixels across, and so a little over three screens of
        // 640 pixels.
        CHECK(across >= 2000.0);
        CHECK(across <= 2200.0);
        // It's round: nowhere is it much nearer or farther than that.
        CHECK(nearest >= 840.0f);
        CHECK(farthest <= 1260.0f);
        // Its wall wanders in and out, and smoothly, by no more than 20
        // pixels from one degree round to the next.
        CHECK(farthest - nearest >= 30.0f);
        CHECK(steepest <= 20.0f);
    }
}

TEST_CASE("\"It holds 48 stalagmites, from 7 to 28 pixels in radius ... "
          "None stands within 120 pixels of the middle, where you "
          "start.\"") {
    int32_t all = 0;
    int32_t small = 0;
    int32_t big = 0;
    float smallest = 1e9f;
    float largest = 0.0f;
    for (uint64_t seed = 1; seed <= kSeeds; ++seed) {
        CAPTURE(seed);
        const Chamber chamber = chamberOf(seed);
        const std::vector<Stalagmite>& stalagmites = chamber.stalagmites;
        REQUIRE(stalagmites.size() == 48u);
        float leastSize = 1e9f;
        float mostSize = 0.0f;
        float nearestMiddle = 1e9f;
        float nearestWall = 1e9f;
        float nearestOther = 1e9f;
        for (size_t i = 0; i < stalagmites.size(); ++i) {
            const Stalagmite& one = stalagmites[i];
            leastSize = std::min(leastSize, one.size);
            mostSize = std::max(mostSize, one.size);
            nearestMiddle = std::min(nearestMiddle, length(one.pos) - one.size);
            nearestWall =
                std::min(nearestWall, gapToWall(chamber, one.pos, one.size));
            for (size_t j = i + 1; j < stalagmites.size(); ++j) {
                const Stalagmite& other = stalagmites[j];
                nearestOther = std::min(nearestOther,
                                        distance(one.pos, other.pos) -
                                            one.size - other.size);
            }
            ++all;
            small += one.size <= 14.0f ? 1 : 0;
            big += one.size >= 18.0f ? 1 : 0;
        }
        CHECK(leastSize >= 7.0f);
        CHECK(mostSize <= 28.0f);
        CHECK(nearestMiddle >= 120.0f - kRockSlack);
        // They leave the floor open, as the prototype's did: 36 pixels
        // between any of them and the wall, and 56 between any two, so that
        // the caver can walk between them.
        CHECK(nearestWall >= 36.0f - kRockSlack);
        CHECK(nearestOther >= 56.0f - kRockSlack);
        smallest = std::min(smallest, leastSize);
        largest = std::max(largest, mostSize);
    }
    // Over many chambers, they come as small as 7 and as big as 28. Most
    // are small, from 7 to 14, and about 18% are big, from 18 to 28.
    CHECK(smallest < 7.5f);
    CHECK(largest > 27.5f);
    CHECK(small + big == all);
    double bigShare = static_cast<double>(big) / static_cast<double>(all);
    CHECK(bigShare > 0.10);
    CHECK(bigShare < 0.25);
}

TEST_CASE("\"The two lost cavers lie between 260 and 760 pixels from the "
          "middle\", on open floor, with their lamps' oil untaken") {
    float nearest = 1e9f;
    float farthest = 0.0f;
    int32_t toTheRight = 0;
    int32_t all = 0;
    for (uint64_t seed = 1; seed <= kSeeds; ++seed) {
        CAPTURE(seed);
        const Chamber chamber = chamberOf(seed);
        REQUIRE(chamber.lostCavers.size() == 2u);
        for (const LostCaver& lost : chamber.lostCavers) {
            float away = length(lost.pos);
            CHECK(away >= 260.0f - kRockSlack);
            CHECK(away <= 760.0f + kRockSlack);
            CHECK_FALSE(lost.oilTaken);
            // Each lies with 24 pixels of open floor all round it.
            CHECK(gapToStalagmites(chamber, lost.pos, 0.0f) >=
                  24.0f - kRockSlack);
            CHECK(gapToWall(chamber, lost.pos, 0.0f) >= 24.0f - kRockSlack);
            nearest = std::min(nearest, away);
            farthest = std::max(farthest, away);
            toTheRight += lost.pos.x > 0.0f ? 1 : 0;
            ++all;
        }
    }
    // Over many chambers, they lie anywhere from 260 to 760 out, and any
    // way round.
    CHECK(nearest < 280.0f);
    CHECK(farthest > 740.0f);
    double rightShare =
        static_cast<double>(toTheRight) / static_cast<double>(all);
    CHECK(rightShare > 0.4);
    CHECK(rightShare < 0.6);
}

TEST_CASE("The two lost cavers lie at least 300 pixels apart, so that each "
          "lamp is a find of its own") {
    float closest = 1e9f;
    for (uint64_t seed = 1; seed <= kSeeds; ++seed) {
        CAPTURE(seed);
        const Chamber chamber = chamberOf(seed);
        REQUIRE(chamber.lostCavers.size() == 2u);
        // Far more than the 48 pixels, twice the 24 that takes a lamp's
        // oil, within which one spot could take both.
        float apart = distance(chamber.lostCavers[0].pos,
                               chamber.lostCavers[1].pos);
        CHECK(apart >= 300.0f - kRockSlack);
        closest = std::min(closest, apart);
    }
    // It's the least they lie apart, and no rule of where they lie: over
    // many chambers, some lie not much more than 300 apart.
    CHECK(closest < 400.0f);
}

TEST_CASE("The caver can always walk up to both lost cavers from the "
          "middle, where it starts") {
    Tuning tuning;
    for (uint64_t seed = 1; seed <= 30; ++seed) {
        CAPTURE(seed);
        const Chamber chamber = chamberOf(seed);
        REQUIRE(chamber.lostCavers.size() == 2u);
        for (size_t place = 0; place < 2; ++place) {
            CAPTURE(place);
            // The caver's middle can come within 23 pixels of the lost
            // caver's, inside the 24 that takes its oil, its body clear of
            // the rock by a pixel all the way.
            const Vec2 lost = chamber.lostCavers[place].pos;
            CHECK(findWalk(chamber, tuning, Vec2{}, lost, 23.0f, 1.0f, 6.0f)
                      .has_value());
        }
    }
}

TEST_CASE("A run's fingerprint takes in its chamber: its wall, its "
          "stalagmites and its lost cavers") {
    // Pairs of runs from the same seed, with numbers that change one part
    // of the chamber and leave the rest as it was.
    Tuning bare;
    bare.stalagmiteCount = 0;
    Tuning bareWall = bare;
    bareWall.wallWaveLowest = 30.0f;
    Tuning one;
    one.stalagmiteCount = 1;
    Tuning oneBigger = one;
    oneBigger.stalagmiteSmallest = 7.5f;
    oneBigger.bigStalagmiteSmallest = 18.5f;
    Tuning design;
    Tuning farther;
    farther.lostNearest = 400.0f;
    const Tuning pairs[][2] = {{bare, bareWall}, {one, oneBigger},
                               {design, farther}};
    for (size_t pair = 0; pair < 3; ++pair) {
        CAPTURE(pair);
        // Now and then a change cascades, as one draw fits where the other
        // didn't, so the seeds where just one part differs are counted.
        int32_t counted = 0;
        for (uint64_t seed = 1; seed <= 20; ++seed) {
            const Run a(seed, pairs[pair][0]);
            const Run b(seed, pairs[pair][1]);
            const Chamber& first = a.world().chamber;
            const Chamber& second = b.world().chamber;
            int32_t parts = 0;
            parts += first.wall == second.wall ? 0 : 1;
            parts += first.stalagmites == second.stalagmites ? 0 : 1;
            parts += first.lostCavers == second.lostCavers ? 0 : 1;
            if (parts == 1) {
                CAPTURE(seed);
                CHECK(a.fingerprint() != b.fingerprint());
                ++counted;
            }
        }
        CHECK(counted >= 10);
    }
}
