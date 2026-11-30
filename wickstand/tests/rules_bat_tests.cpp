// Tests of the Drip Bats: how they come out of the dark in pairs, and how
// they circle at the edge of the light. Most build a small world by hand
// and run one system alone. Their turns and swoops are tested in
// rules_bat_swoop_tests.cpp, the pick and the end of a run in
// rules_bat_pick_tests.cpp, and steps of play and whole runs in
// rules_bat_play_tests.cpp, which share the helpers in rules_bat_helpers.h.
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

namespace {

// Brings bats out of the dark at each time on the clock from one to another,
// as steps of play would, and returns the times at which a pair came.
std::vector<int32_t> bringFrom(World& world, const Tuning& tuning, Rng& play,
                               std::vector<Event>& events, int32_t from,
                               int32_t to) {
    std::vector<int32_t> came;
    for (int32_t clock = from; clock <= to; ++clock) {
        world.clock = clock;
        size_t before = events.size();
        bringBats(world, tuning, play, events);
        if (events.size() > before) {
            came.push_back(clock);
        }
    }
    return came;
}

} // namespace

// Coming out of the dark --------------------------------------------------

TEST_CASE("\"The first pair of Drip Bats comes at 0:45\", and a run starts "
          "with none") {
    Tuning tuning;
    World world = playingWorld(tuning);
    CHECK(world.bats.empty());
    CHECK(world.pairDue == clockAt(0, 45));
    CHECK(world.pairs == 0);
    CHECK(world.tally.dripBats == 0);

    Rng play(11, 2);
    std::vector<Event> events;
    CHECK(bringFrom(world, tuning, play, events, 0, clockAt(0, 45) - 1)
              .empty());
    CHECK(world.bats.empty());

    world.clock = clockAt(0, 45);
    bringBats(world, tuning, play, events);
    REQUIRE(world.bats.size() == 2u);
    REQUIRE(events.size() == 1u);
    const Bat& first = world.bats[0];
    const Bat& second = world.bats[1];
    // "The first pair of each run comes with a banner", which this tells
    // the look to show.
    const Event& pair = events[0];
    CHECK(pair.kind == EventKind::BatPair);
    CHECK(pair.count == 1);
    CHECK(pair.id == first.id);
    CHECK(pair.creature == CreatureKind::DripBat);
    CHECK(pair.at == first.pos);
    // Each of the pair is the other's mate, with the next ids in turn.
    CHECK(first.id == 1);
    CHECK(second.id == 2);
    CHECK(world.nextId == 3);
    CHECK(first.mate == second.id);
    CHECK(second.mate == first.id);
    // They come out at one spot, at rest, "40 to 120" past the light's edge
    // at 150, and circle opposite ways round.
    CHECK(second.pos == first.pos);
    CHECK(length(first.pos) >= 190.0f - 0.01f);
    CHECK(length(first.pos) <= 270.0f + 0.01f);
    for (const Bat& bat : world.bats) {
        CHECK(bat.move == BatMove::Arriving);
        CHECK(bat.vel == Vec2{});
        CHECK(bat.knock == Vec2{});
        CHECK(std::fabs(bat.round) == 1.0f);
        CHECK_FALSE(bat.next);
    }
    CHECK(first.round == -second.round);
    // The next pair may come 15 seconds after this one.
    CHECK(world.pairs == 1);
    CHECK(world.pairDue == clockAt(1, 0));
}

TEST_CASE("A bat's numbers come from the minutes played: \"Health 6, +1 a "
          "minute\", \"Speed 60, +2 a minute; swoops at 180, +5 a minute\", "
          "\"Damage 5, +0.3 a minute\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(1, 30);
    world.pairDue = clockAt(1, 30);
    Rng play(11, 2);
    std::vector<Event> events;
    bringBats(world, tuning, play, events);
    REQUIRE(world.bats.size() == 2u);
    for (const Bat& bat : world.bats) {
        CHECK(bat.health == doctest::Approx(7.5f));
        CHECK(bat.speed == doctest::Approx(63.0f));
        CHECK(bat.swoopSpeed == doctest::Approx(187.5f));
        CHECK(bat.damage == doctest::Approx(5.45f));
    }
}

TEST_CASE("\"How many: no more than 2 are out at once at first, then 4 from "
          "3:00, 6 from 6:00 and 8 from 8:00.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    const int32_t clocks[] = {0,
                              clockAt(2, 59),
                              clockAt(3, 0),
                              clockAt(6, 0) - 1,
                              clockAt(6, 0),
                              clockAt(8, 0) - 1,
                              clockAt(8, 0),
                              clockAt(9, 59)};
    const int32_t most[] = {2, 2, 4, 4, 6, 6, 8, 8};
    for (size_t i = 0; i < 8; ++i) {
        CAPTURE(clocks[i]);
        world.clock = clocks[i];
        CHECK(mostBatsAt(world, tuning) == most[i]);
    }

    // Pairs that are never felled fill each new limit as it comes, and
    // never pass it.
    Rng play(11, 2);
    std::vector<Event> events;
    std::vector<int32_t> came;
    for (int32_t clock = 0; clock <= clockAt(9, 0); ++clock) {
        world.clock = clock;
        size_t before = events.size();
        bringBats(world, tuning, play, events);
        if (events.size() > before) {
            came.push_back(clock);
        }
        REQUIRE(static_cast<int32_t>(world.bats.size()) <=
                mostBatsAt(world, tuning));
    }
    CHECK(came == std::vector<int32_t>{clockAt(0, 45), clockAt(3, 0),
                                       clockAt(6, 0), clockAt(8, 0)});
    CHECK(world.bats.size() == 8u);
    REQUIRE(events.size() == 4u);
    for (size_t i = 0; i < 4; ++i) {
        CHECK(events[i].kind == EventKind::BatPair);
        CHECK(events[i].count == static_cast<int32_t>(i) + 1);
    }
}

TEST_CASE("\"A new pair comes whenever there's room for one, but never "
          "sooner than 15 seconds after the last pair.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(11, 2);
    std::vector<Event> events;
    CHECK(bringFrom(world, tuning, play, events, 0, clockAt(0, 50)) ==
          std::vector<int32_t>{clockAt(0, 45)});

    // Both are felled at 0:50, so there's room again, but the next pair
    // comes 15 seconds after the last one came, not after they fell.
    world.bats.clear();
    CHECK(bringFrom(world, tuning, play, events, clockAt(0, 50) + 1,
                    clockAt(1, 10)) == std::vector<int32_t>{clockAt(1, 0)});

    // With one of that pair left, there's room for one more bat, but not
    // for a pair, until 3:00.
    REQUIRE(world.bats.size() == 2u);
    world.bats.pop_back();
    CHECK(bringFrom(world, tuning, play, events, clockAt(1, 10) + 1,
                    clockAt(3, 0)) == std::vector<int32_t>{clockAt(3, 0)});

    // With three out from 3:00, the next pair waits for one more to fall.
    REQUIRE(world.bats.size() == 3u);
    CHECK(bringFrom(world, tuning, play, events, clockAt(3, 0) + 1,
                    clockAt(3, 40))
              .empty());
    world.bats.erase(world.bats.begin());
    CHECK(bringFrom(world, tuning, play, events, clockAt(3, 40) + 1,
                    clockAt(3, 41)) ==
          std::vector<int32_t>{clockAt(3, 40) + 1});
    CHECK(world.bats.size() == 4u);
}

TEST_CASE("A pair comes only when there's room for both under \"No more "
          "than 300 creatures are out at once\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(0, 45);
    for (int32_t i = 0; i < 299; ++i) {
        addCrawler(world, tuning, Vec2{100.0f, 0.0f});
    }
    Rng play(11, 2);
    std::vector<Event> events;
    bringBats(world, tuning, play, events);
    CHECK(world.bats.empty());
    CHECK(events.empty());

    // With one crawler felled, the pair has room, and comes at once.
    world.crawlers.pop_back();
    world.clock += 1;
    bringBats(world, tuning, play, events);
    CHECK(world.bats.size() == 2u);
    CHECK(creaturesIn(world) == 300u);
    // And a crawler due at the steady rate then finds no room.
    world.crawlersDue = 1.5f;
    bringCrawlers(world, tuning, play);
    CHECK(creaturesIn(world) == 300u);
}

TEST_CASE("\"Half the time, a caver on the move meets them coming the other "
          "way\", Drip Bats as well as crawlers") {
    Tuning tuning;
    for (bool moving : {false, true}) {
        CAPTURE(moving);
        World world = playingWorld(tuning);
        world.caver.vel = moving ? Vec2{68.0f, 0.0f} : Vec2{};
        Rng play(11, 2);
        std::vector<Event> events;
        const int32_t pairs = 2000;
        int32_t right = 0;
        for (int32_t i = 0; i < pairs; ++i) {
            world.bats.clear();
            world.pairDue = world.clock;
            bringBats(world, tuning, play, events);
            REQUIRE(world.bats.size() == 2u);
            right += world.bats[0].pos.x > 0.0f ? 1 : 0;
        }
        double share = static_cast<double>(right) / pairs;
        if (moving) {
            // Half come from ahead, and half from anywhere.
            CHECK(share > 0.70);
            CHECK(share < 0.80);
        } else {
            CHECK(share > 0.45);
            CHECK(share < 0.55);
        }
    }
}

TEST_CASE("A pair comes out over a stalagmite if it falls there, since a "
          "bat flies, but never beyond the wall") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // The wall is 150 pixels beyond the caver, inside the band where bats
    // come out, and big stalagmites stand across that band on the
    // chamber's side.
    world.caver.pos = Vec2{900.0f, 0.0f};
    for (int32_t i = 0; i < 7; ++i) {
        float degrees = 90.0f + 30.0f * static_cast<float>(i);
        addStalagmite(world,
                      world.caver.pos + fromAngle(radians(degrees)) * 230.0f,
                      28.0f);
    }
    Rng play(11, 2);
    std::vector<Event> events;
    int32_t overRock = 0;
    for (int32_t i = 0; i < 1000; ++i) {
        world.bats.clear();
        world.pairDue = world.clock;
        bringBats(world, tuning, play, events);
        REQUIRE(world.bats.size() == 2u);
        const Vec2 spot = world.bats[0].pos;
        float away = distance(spot, world.caver.pos);
        REQUIRE(away >= 190.0f - 0.01f);
        REQUIRE(away <= 270.0f + 0.01f);
        REQUIRE(gapToWall(world.chamber, spot, kBatSize) >= -kRockSlack);
        overRock +=
            gapToStalagmites(world.chamber, spot, kBatSize) < 0.0f ? 1 : 0;
    }
    CHECK(overRock > 0);
}

TEST_CASE("A bat left far behind \"comes back out of the dark near you\", "
          "still itself") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(1, 0);
    world.pairDue = clockAt(9, 0);
    // 270 pixels past the light's edge at 150, and its mate 230 past it.
    int32_t lost = addBat(world, tuning, Vec2{0.0f, -420.0f},
                          BatMove::Arriving);
    int32_t stays = addBat(world, tuning, Vec2{0.0f, 380.0f},
                           BatMove::Arriving);
    pairUp(world, lost, stays);
    batOf(world, lost).health = 3.0f;
    Rng play(11, 2);
    std::vector<Event> events;
    bringBats(world, tuning, play, events);
    CHECK(events.empty());
    const Bat& back = batOf(world, lost);
    CHECK(length(back.pos) >= 190.0f - 0.01f);
    CHECK(length(back.pos) <= 270.0f + 0.01f);
    CHECK(back.move == BatMove::Arriving);
    CHECK(back.vel == Vec2{});
    CHECK(back.health == 3.0f);
    CHECK(back.mate == stays);
    CHECK(batOf(world, stays).pos == Vec2{0.0f, 380.0f});
}

// Circling -----------------------------------------------------------------

TEST_CASE("A bat flies in from the dark at its speed, to circle at the edge "
          "of the light") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    // 130 past the light's edge, and so 90 beyond its circle's far edge,
    // 40 past the light's.
    int32_t id = addBat(world, tuning, Vec2{0.0f, -230.0f},
                        BatMove::Arriving);
    Rng play(3, 2);
    int32_t steps = 0;
    while (batOf(world, id).move == BatMove::Arriving &&
           steps < 3 * kStepsPerSecond) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        ++steps;
        // It flies straight in.
        if (batOf(world, id).move == BatMove::Arriving) {
            REQUIRE(std::fabs(batOf(world, id).pos.x) < 0.01f);
        }
    }
    const Bat& bat = batOf(world, id);
    CHECK(bat.move == BatMove::Circling);
    // 90 pixels at its speed of 60 takes a second and a half, and a little
    // more if it took a moment to pick up speed.
    CHECK(steps >= stepsFor(1.5f) - 1);
    CHECK(steps <= stepsFor(2.0f));
    CHECK(length(bat.pos) <= 140.0f + 0.01f);
    CHECK(length(bat.pos) >= 110.0f);
    // The wait for its turn is drawn as it starts to circle: "Each one
    // circles for 2 to 4 seconds between its own swoops."
    CHECK(bat.turnIn >= stepsFor(2.0f) - 1);
    CHECK(bat.turnIn <= stepsFor(4.0f) + 1);
}

TEST_CASE("\"Circling: a bat stays 10 to 40 pixels beyond the light's "
          "edge\", going round the caver, and \"It weaves in and out\"") {
    Tuning tuning;
    // A brighter lamp keeps the bats farther off, and so does the light
    // early in a run.
    for (float reach : {60.0f, 100.0f}) {
        CAPTURE(reach);
        World world = playingWorld(tuning);
        world.lamp.reach = reach;
        int32_t id = addBat(world, tuning, Vec2{reach + 25.0f, 0.0f});
        Rng play(3, 2);
        float nearest = 1e9f;
        float farthest = 0.0f;
        double turned = 0.0;
        float lastAngle = 0.0f;
        for (int32_t step = 0; step < 6 * kStepsPerSecond; ++step) {
            REQUIRE(batsOnce(world, tuning, play).empty());
            const Bat& bat = batOf(world, id);
            REQUIRE(bat.move == BatMove::Circling);
            float away = length(bat.pos);
            REQUIRE(away >= reach + 10.0f - 0.5f);
            REQUIRE(away <= reach + 40.0f + 0.5f);
            nearest = std::min(nearest, away);
            farthest = std::max(farthest, away);
            float angle = angleOf(bat.pos);
            turned += angleDiff(lastAngle, angle);
            lastAngle = angle;
        }
        // It weaves across most of its circle, from 10 to 40 past the edge.
        CHECK(farthest - nearest >= 15.0f);
        // It goes round the way angles grow, the way it circles, at most at
        // its speed of 60 and never far short of it.
        double slowest = 0.75 * 6.0 * 60.0 / (reach + 40.0);
        double fastest = 1.05 * 6.0 * 60.0 / (reach + 10.0);
        CHECK(turned > slowest);
        CHECK(turned < fastest);
    }
}

TEST_CASE("A bat circles \"never more than 160 from you, so it's always on "
          "the screen\", even in a light that reaches farther") {
    Tuning tuning;
    Rng play(3, 2);
    // With the light reaching 190, past 160 less 10, the bats circle 160
    // out, inside it.
    World bright = playingWorld(tuning);
    bright.lamp.reach = 190.0f;
    int32_t inside = addBat(bright, tuning, Vec2{0.0f, 160.0f});
    for (int32_t step = 0; step < 4 * kStepsPerSecond; ++step) {
        REQUIRE(batsOnce(bright, tuning, play).empty());
        float away = length(batOf(bright, inside).pos);
        REQUIRE(away <= 160.0f + 0.01f);
        REQUIRE(away >= 160.0f - 0.5f);
    }

    // A caver in Light Boots walks away faster than a bat flies, and the
    // bat is carried along.
    World walking = playingWorld(tuning);
    walking.lamp.reach = 120.0f;
    levelOf(walking, Upgrade::light_boots) = 4;
    int32_t follower = addBat(walking, tuning, Vec2{-150.0f, 0.0f});
    for (int32_t step = 0; step < 5 * kStepsPerSecond; ++step) {
        walkCaver(walking, tuning, Steer{100, 0});
        REQUIRE(batsOnce(walking, tuning, play).empty());
        REQUIRE(distance(batOf(walking, follower).pos, walking.caver.pos) <=
                160.0f + 0.01f);
    }
    CHECK(walking.caver.pos.x > 400.0f);
}

TEST_CASE("A circling bat \"flies over the stalagmites\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    // A big stalagmite across its circle, a quarter of the way round.
    addStalagmite(world, Vec2{0.0f, 125.0f}, 28.0f);
    int32_t id = addBat(world, tuning, Vec2{125.0f, 0.0f});
    Rng play(3, 2);
    float deepest = 1e9f;
    for (int32_t step = 0; step < 8 * kStepsPerSecond; ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        const Bat& bat = batOf(world, id);
        float away = length(bat.pos);
        REQUIRE(away >= 110.0f - 0.5f);
        REQUIRE(away <= 140.0f + 0.5f);
        deepest = std::min(deepest, gapToStalagmites(world.chamber, bat.pos,
                                                     kBatSize));
    }
    // It went right over it, far inside its edge.
    CHECK(deepest < -10.0f);
}

TEST_CASE("Only the wall stops a bat: one circling a caver by the wall is "
          "never inside it") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.pos = Vec2{1000.0f, 0.0f};
    world.lamp.reach = 100.0f;
    // Below the caver, circling the way angles grow, toward the wall.
    int32_t id = addBat(world, tuning, Vec2{1000.0f, -125.0f});
    Rng play(3, 2);
    float nearestWall = 1e9f;
    for (int32_t step = 0; step < 8 * kStepsPerSecond; ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        float gap = gapToWall(world.chamber, batOf(world, id).pos, kBatSize);
        REQUIRE(gap >= -kRockSlack);
        nearestWall = std::min(nearestWall, gap);
    }
    CHECK(nearestWall < 0.5f);
}
