// Tests of the Drip Bats' turns: how only one at a time takes its turn,
// each after its own wait, with a tell, and then the swoop, through where
// the caver stood and on, to the wall or over the rock, and how it hurts
// only then. Most build a small world by hand and run one system alone.
// They share the helpers in rules_bat_helpers.h with the bats' other tests.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "base/angles.h"
#include "rules_bat_helpers.h"
#include "rules_worlds.h"

// Taking turns -------------------------------------------------------------

TEST_CASE("\"The tell: when a bat's turn comes, it stops in the air for 0.6 "
          "seconds ... and it squeaks every time.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    int32_t id = addBat(world, tuning, Vec2{125.0f, 0.0f});
    // Its wait runs out in 30 steps.
    batOf(world, id).turnIn = 30;
    Rng play(3, 2);
    std::vector<Event> events;
    int32_t told = 0;
    for (int32_t step = 1; step <= 40 && told == 0; ++step) {
        events = batsOnce(world, tuning, play);
        told = events.empty() ? 0 : step;
    }
    CHECK(told == 30);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].kind == EventKind::BatTell);
    CHECK(events[0].id == id);
    CHECK(events[0].creature == CreatureKind::DripBat);
    const Vec2 hung = batOf(world, id).pos;
    CHECK(events[0].at == hung);
    CHECK(batOf(world, id).move == BatMove::Tell);
    CHECK(batOf(world, id).left == kTellSteps);

    // It hangs still all through its tell, and its swoop begins in the
    // 72nd step after, from where it hangs.
    for (int32_t step = 1; step < kTellSteps; ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        REQUIRE(batOf(world, id).move == BatMove::Tell);
        REQUIRE(batOf(world, id).pos == hung);
    }
    events = batsOnce(world, tuning, play);
    CHECK(kindsOf(events) == "BatSwoop");
    CHECK(batOf(world, id).move == BatMove::Swoop);
    CHECK(batOf(world, id).pos == hung);
}

TEST_CASE("\"Bats take turns. Only one bat is in its tell or its swoop at a "
          "time.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    // Both waits are over, and the second bat's ran out the longer ago, so
    // its turn comes first, though its id is the higher.
    int32_t first = addBat(world, tuning, Vec2{125.0f, 0.0f});
    int32_t second = addBat(world, tuning, Vec2{-125.0f, 0.0f});
    batOf(world, first).turnIn = 0;
    batOf(world, second).turnIn = -50;
    Rng play(3, 2);
    std::vector<Event> events = batsOnce(world, tuning, play);
    REQUIRE(kindsOf(events) == "BatTell");
    CHECK(events[0].id == second);

    // While its turn goes on, the other circles and waits.
    bool spent = false;
    for (int32_t step = 0; step < 5 * kStepsPerSecond && !spent; ++step) {
        events = batsOnce(world, tuning, play);
        REQUIRE(inTurn(world) <= 1);
        spent = batOf(world, second).move == BatMove::Spent;
        if (!spent) {
            REQUIRE(batOf(world, first).move == BatMove::Circling);
            for (const Event& event : events) {
                REQUIRE(event.id == second);
            }
        }
    }
    REQUIRE(spent);
    // The turn passes in the step the swoop ends.
    CHECK(kindsOf(events) == "BatTell");
    REQUIRE(events.size() == 1u);
    CHECK(events[0].id == first);
    CHECK(inTurn(world) == 1);
}

TEST_CASE("\"Each one circles for 2 to 4 seconds between its own "
          "swoops.\"") {
    Tuning tuning;
    int32_t shortest = kNoTurn;
    int32_t longest = 0;
    for (uint64_t seed = 1; seed <= 100; ++seed) {
        CAPTURE(seed);
        World world = playingWorld(tuning);
        world.lamp.reach = 100.0f;
        // Arriving, but already at the edge of the light, so that it starts
        // to circle at once.
        int32_t id = addBat(world, tuning, Vec2{0.0f, 125.0f},
                            BatMove::Arriving);
        Rng play(seed, 2);
        REQUIRE(batsOnce(world, tuning, play).empty());
        REQUIRE(batOf(world, id).move == BatMove::Circling);
        std::vector<Event> events;
        int32_t circled = 0;
        while (events.empty() && circled < 5 * kStepsPerSecond) {
            events = batsOnce(world, tuning, play);
            ++circled;
        }
        REQUIRE(kindsOf(events) == "BatTell");
        CHECK(circled >= stepsFor(2.0f) - 1);
        CHECK(circled <= stepsFor(4.0f) + 1);
        shortest = std::min(shortest, circled);
        longest = std::max(longest, circled);
    }
    // Over many waits, they come as short as 2 seconds and as long as 4.
    CHECK(shortest < stepsFor(2.2f));
    CHECK(longest > stepsFor(3.8f));
}

// The swoop ----------------------------------------------------------------

TEST_CASE("\"The swoop: then it swoops in a straight line, through the spot "
          "where you stood as it began, and on for 20 pixels past it. If it "
          "touches you on the way, it hits you.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    int32_t id = addBat(world, tuning, Vec2{100.0f, 0.0f}, BatMove::Tell);
    batOf(world, id).left = 1;
    Rng play(3, 2);
    std::vector<Event> events = batsOnce(world, tuning, play);
    REQUIRE(kindsOf(events) == "BatSwoop");
    CHECK(events[0].id == id);
    CHECK(events[0].creature == CreatureKind::DripBat);
    CHECK(events[0].at == Vec2{100.0f, 0.0f});
    CHECK(std::fabs(angleDiff(events[0].angle, kPi)) < 1e-4f);
    CHECK(events[0].reach == doctest::Approx(120.0f));
    CHECK(batOf(world, id).swoopEnd.x == doctest::Approx(-20.0f));
    CHECK(std::fabs(batOf(world, id).swoopEnd.y) < 0.001f);

    // It flies along the line at its swoop speed of 180, a pixel and a half
    // a step, hitting the caver once on the way.
    std::vector<Event> hurts;
    float hurtGap = 0.0f;
    float lastX = 100.0f;
    int32_t steps = 0;
    while (batOf(world, id).move == BatMove::Swoop &&
           steps < 2 * kStepsPerSecond) {
        ++steps;
        events = batsOnce(world, tuning, play);
        biteCaver(world, tuning, events);
        const Bat& bat = batOf(world, id);
        REQUIRE(std::fabs(bat.pos.y) < 0.001f);
        REQUIRE(lastX - bat.pos.x <= 1.5f + 0.01f);
        lastX = bat.pos.x;
        for (const Event& event : only(events, EventKind::CaverHurt)) {
            hurts.push_back(event);
            hurtGap = length(bat.pos) - kTouching;
        }
    }
    CHECK(steps >= 79);
    CHECK(steps <= 81);
    REQUIRE(hurts.size() == 1u);
    CHECK(hurts[0].id == id);
    CHECK(hurts[0].creature == CreatureKind::DripBat);
    CHECK(hurts[0].at == Vec2{});
    CHECK(hurts[0].amount == doctest::Approx(5.0f));
    CHECK(hurts[0].left == doctest::Approx(45.0f));
    // It hit as it touched, and not before.
    CHECK(hurtGap <= 0.0f);
    CHECK(hurtGap > -1.6f);
    CHECK(world.caver.health == doctest::Approx(45.0f));
    // "A creature that touches you takes its damage off your health and
    // knocks you back. For 0.8 seconds after that, nothing else can hurt
    // you", and the light dips.
    CHECK(world.caver.knock.x == doctest::Approx(-110.0f));
    CHECK(world.caver.safe == stepsFor(0.8f));
    CHECK(world.lamp.dip == stepsFor(tuning.dipSeconds));

    // "Spent: after a swoop, whether it hit or missed, the bat flutters low
    // and slow, at 15 pixels a second, for 1 second." It flutters on the
    // way it swooped.
    CHECK(batOf(world, id).move == BatMove::Spent);
    CHECK(batOf(world, id).pos.x == doctest::Approx(-20.0f));
    const Vec2 spentAt = batOf(world, id).pos;
    for (int32_t step = 1; step < kSpentSteps; ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        REQUIRE(batOf(world, id).move == BatMove::Spent);
    }
    REQUIRE(batsOnce(world, tuning, play).empty());
    CHECK(batOf(world, id).move == BatMove::Arriving);
    Vec2 fluttered = batOf(world, id).pos - spentAt;
    CHECK(fluttered.x == doctest::Approx(-15.0f).epsilon(0.02));
    CHECK(std::fabs(fluttered.y) < 0.01f);

    // "Then it climbs back to the edge of the light", straight out from
    // the caver, 75 pixels at its speed of 60.
    int32_t climbed = 0;
    while (batOf(world, id).move == BatMove::Arriving &&
           climbed < 3 * kStepsPerSecond) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        ++climbed;
        if (batOf(world, id).move == BatMove::Arriving) {
            REQUIRE(std::fabs(batOf(world, id).pos.y) < 0.01f);
        }
    }
    CHECK(batOf(world, id).move == BatMove::Circling);
    CHECK(length(batOf(world, id).pos) >= 110.0f - 0.01f);
    CHECK(climbed >= stepsFor(1.25f) - 2);
    CHECK(climbed <= stepsFor(2.0f));
}

TEST_CASE("A swoop aims at where the caver stands as it begins, and keeps "
          "its line whatever the caver does then") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    // Nothing hurts the caver, so nothing shoves it.
    world.caver.safe = kNoTurn;
    const Vec2 from{0.0f, -130.0f};
    int32_t id = addBat(world, tuning, from, BatMove::Tell);
    batOf(world, id).left = kTellSteps;
    Rng play(3, 2);
    // The caver walks right all through the tell.
    std::vector<Event> events;
    for (int32_t step = 0; step < kTellSteps && events.empty(); ++step) {
        walkCaver(world, tuning, Steer{100, 0});
        events = batsOnce(world, tuning, play);
    }
    REQUIRE(kindsOf(events) == "BatSwoop");
    const Vec2 stood = world.caver.pos;
    REQUIRE(stood.x > 30.0f);
    const Vec2 way = normalized(stood - from);
    CHECK(std::fabs(angleDiff(events[0].angle, angleOf(way))) < 1e-4f);
    CHECK(events[0].reach == doctest::Approx(distance(from, stood) + 20.0f));

    // Then the caver walks back the other way, and the swoop keeps to its
    // line, to its end 20 pixels past where the caver stood.
    for (int32_t step = 0; step < 2 * kStepsPerSecond &&
                           batOf(world, id).move == BatMove::Swoop;
         ++step) {
        walkCaver(world, tuning, Steer{-100, 0});
        REQUIRE(batsOnce(world, tuning, play).empty());
        Vec2 off = batOf(world, id).pos - from;
        REQUIRE(std::fabs(off.x * way.y - off.y * way.x) < 0.01f);
    }
    CHECK(batOf(world, id).move == BatMove::Spent);
    CHECK(distance(batOf(world, id).pos, stood + way * 20.0f) < 0.05f);
}

TEST_CASE("\"A swoop that reaches the chamber wall ends there.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    // The caver stands 14 pixels from the wall, which is 1,050 out, and so
    // 20 pixels past it would put the bat, 4 across, inside the wall.
    world.caver.pos = Vec2{1030.0f, 0.0f};
    world.caver.safe = kNoTurn;
    int32_t id = addBat(world, tuning, Vec2{880.0f, 0.0f}, BatMove::Tell);
    batOf(world, id).left = 1;
    Rng play(3, 2);
    std::vector<Event> events = batsOnce(world, tuning, play);
    REQUIRE(kindsOf(events) == "BatSwoop");
    // It ends where the bat's edge meets the wall: 1,046 out, to half a
    // pixel.
    CHECK(events[0].reach == doctest::Approx(166.0f).epsilon(0.003));
    CHECK(batOf(world, id).swoopEnd.x ==
          doctest::Approx(1046.0f).epsilon(0.0005));
    for (int32_t step = 0; step < 2 * kStepsPerSecond &&
                           batOf(world, id).move == BatMove::Swoop;
         ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        REQUIRE(gapToWall(world.chamber, batOf(world, id).pos, kBatSize) >=
                -kRockSlack);
    }
    CHECK(batOf(world, id).move == BatMove::Spent);
    CHECK(batOf(world, id).pos.x == doctest::Approx(1046.0f).epsilon(0.0005));
    // Spent there, it flutters against the wall, but never into it.
    for (int32_t step = 0; step < kSpentSteps; ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        REQUIRE(gapToWall(world.chamber, batOf(world, id).pos, kBatSize) >=
                -kRockSlack);
    }
}

TEST_CASE("A swoop that crosses a stalagmite flies straight on over it") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    world.caver.safe = kNoTurn;
    addStalagmite(world, Vec2{75.0f, 0.0f}, 20.0f);
    int32_t id = addBat(world, tuning, Vec2{150.0f, 0.0f}, BatMove::Tell);
    batOf(world, id).left = 1;
    Rng play(3, 2);
    std::vector<Event> events = batsOnce(world, tuning, play);
    REQUIRE(kindsOf(events) == "BatSwoop");
    CHECK(events[0].reach == doctest::Approx(170.0f));
    float deepest = 1e9f;
    for (int32_t step = 0; step < 2 * kStepsPerSecond &&
                           batOf(world, id).move == BatMove::Swoop;
         ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        const Vec2 pos = batOf(world, id).pos;
        REQUIRE(std::fabs(pos.y) < 0.001f);
        deepest =
            std::min(deepest, gapToStalagmites(world.chamber, pos, kBatSize));
    }
    // It flew right through the stalagmite's middle, to its end.
    CHECK(deepest < -20.0f);
    CHECK(batOf(world, id).move == BatMove::Spent);
    CHECK(batOf(world, id).pos.x == doctest::Approx(-20.0f));
}

TEST_CASE("\"Only the swoop hurts. A bat that brushes you at any other time "
          "does no harm.\"") {
    Tuning tuning;
    const BatMove harmless[] = {BatMove::Arriving, BatMove::Circling,
                                BatMove::Tell, BatMove::Spent};
    for (BatMove move : harmless) {
        CAPTURE(static_cast<int>(move));
        World world = playingWorld(tuning);
        addBat(world, tuning, Vec2{8.0f, 0.0f}, move);
        std::vector<Event> events;
        biteCaver(world, tuning, events);
        CHECK(events.empty());
        CHECK(world.caver.health == 50.0f);
        // Nor is it pushed off the caver, as a crawler would be.
        CHECK(world.bats[0].pos == Vec2{8.0f, 0.0f});
    }
    World world = playingWorld(tuning);
    int32_t id = addBat(world, tuning, Vec2{8.0f, 0.0f});
    swoopTo(world, id, Vec2{-20.0f, 0.0f});
    std::vector<Event> events;
    biteCaver(world, tuning, events);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].kind == EventKind::CaverHurt);
    CHECK(events[0].id == id);
    CHECK(world.bats[0].pos == Vec2{8.0f, 0.0f});
}

TEST_CASE("A bite and a swoop that meet the caver in one step: the lowest "
          "id hurts it, and then it's safe from the other") {
    Tuning tuning;
    // The crawler came out first.
    World bitten = playingWorld(tuning);
    int32_t crawler = addCrawler(bitten, tuning, Vec2{10.0f, 0.0f}).id;
    int32_t later = addBat(bitten, tuning, Vec2{0.0f, -9.0f});
    swoopTo(bitten, later, Vec2{0.0f, 30.0f});
    std::vector<Event> events;
    biteCaver(bitten, tuning, events);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].id == crawler);
    CHECK(events[0].creature == CreatureKind::PaleCrawler);
    CHECK(bitten.caver.health == doctest::Approx(46.0f));

    // The bat came out first.
    World hit = playingWorld(tuning);
    int32_t bat = addBat(hit, tuning, Vec2{0.0f, -9.0f});
    swoopTo(hit, bat, Vec2{0.0f, 30.0f});
    addCrawler(hit, tuning, Vec2{10.0f, 0.0f});
    events.clear();
    biteCaver(hit, tuning, events);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].id == bat);
    CHECK(events[0].creature == CreatureKind::DripBat);
    CHECK(events[0].amount == doctest::Approx(5.0f));
    CHECK(hit.caver.health == doctest::Approx(45.0f));
    // The caver is shoved away from the bat.
    CHECK(hit.caver.knock.x == doctest::Approx(0.0f));
    CHECK(hit.caver.knock.y == doctest::Approx(110.0f));
}
