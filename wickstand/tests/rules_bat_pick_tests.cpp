// Tests of the Drip Bats against the pick and Hot Wick: a spent bat taken,
// a bat knocked back, a swooping bat felled, its mate's shriek and next
// turn, and a felled bat's spark; and of the bats at the end of a run,
// after a fall or a win. They share the helpers in rules_bat_helpers.h with
// the bats' other tests.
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

// The pick and Hot Wick -----------------------------------------------------

TEST_CASE("\"Spent ... Step in, and your pick can take it\", and \"When one "
          "dies, the other shrieks\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    int32_t spent = addBat(world, tuning, Vec2{20.0f, 0.0f}, BatMove::Spent);
    batOf(world, spent).left = 60;
    int32_t mate = addBat(world, tuning, Vec2{0.0f, -150.0f});
    pairUp(world, spent, mate);
    Rng play(3, 2);
    std::vector<Event> events;
    swingPick(world, tuning, play, events);
    CHECK(kindsOf(events) == "Swing CreatureHurt CreatureKilled BatShriek");
    REQUIRE(events.size() == 4u);
    CHECK(events[0].angle == doctest::Approx(0.0f));
    CHECK(events[1].id == spent);
    CHECK(events[1].creature == CreatureKind::DripBat);
    CHECK(events[2].id == spent);
    CHECK(events[2].creature == CreatureKind::DripBat);
    CHECK(events[2].at == Vec2{20.0f, 0.0f});
    // "A crawler or a bat drops 1 spark."
    CHECK(events[2].count == 1);
    // "A bat dies: A shriek, and a longer one from its mate."
    CHECK(events[3].id == mate);
    CHECK(events[3].creature == CreatureKind::DripBat);
    CHECK(events[3].at == Vec2{0.0f, -150.0f});
    // It leaves the world at once, its spark lies where it fell, and it's
    // counted.
    CHECK(batWithId(world, spent) == nullptr);
    REQUIRE(world.sparks.size() == 1u);
    CHECK(distance(sparkAt(world, 0).pos, Vec2{20.0f, 0.0f}) < 0.5f);
    CHECK(sparkAt(world, 0).worth == 1);
    CHECK(world.tally.dripBats == 1);
    CHECK(world.tally.paleCrawlers == 0);
    // Its mate is alone now, and takes the next turn.
    CHECK(batOf(world, mate).mate == 0);
    CHECK(batOf(world, mate).next);
}

TEST_CASE("\"Knocked back by a hit 160\", and a hit in its tell or its "
          "swoop ends a bat's turn") {
    Tuning tuning;
    const BatMove moves[] = {BatMove::Tell, BatMove::Swoop, BatMove::Spent,
                             BatMove::Circling};
    for (BatMove move : moves) {
        CAPTURE(static_cast<int>(move));
        World world = playingWorld(tuning);
        int32_t id = addBat(world, tuning, Vec2{0.0f, 20.0f}, move);
        batOf(world, id).health = 100.0f;
        batOf(world, id).left = 40;
        if (move == BatMove::Swoop) {
            swoopTo(world, id, Vec2{0.0f, -20.0f});
        }
        Rng play(3, 2);
        std::vector<Event> events;
        swingPick(world, tuning, play, events);
        CHECK(kindsOf(events) == "Swing CreatureHurt");
        const Bat& hit = batOf(world, id);
        CHECK(hit.health == doctest::Approx(88.0f));
        CHECK(hit.knock.x == doctest::Approx(0.0f));
        CHECK(hit.knock.y == doctest::Approx(160.0f));
        bool turn = move == BatMove::Tell || move == BatMove::Swoop;
        if (!turn) {
            // A hit at any other time changes nothing else.
            CHECK(hit.move == move);
            CHECK(hit.left == 40);
            continue;
        }
        // Its turn is over, and it's spent at once, for its whole flutter.
        CHECK(hit.move == BatMove::Spent);
        CHECK(hit.left == kSpentSteps);
        // It flutters the way it was knocked, away from the caver.
        for (int32_t step = 0; step < kStepsPerSecond / 2; ++step) {
            REQUIRE(batsOnce(world, tuning, play).empty());
        }
        CHECK(batOf(world, id).pos.y > 30.0f);
        CHECK(std::fabs(batOf(world, id).pos.x) < 0.01f);
        CHECK(batOf(world, id).move == BatMove::Spent);
    }
}

TEST_CASE("A swooping bat the pick kills never reaches the caver, and \"the "
          "other shrieks and takes the next turn, without waiting\"") {
    Tuning tuning = nothingComes();
    World world = playingWorld(tuning);
    world.clock = clockAt(1, 0);
    int32_t swooper = addBat(world, tuning, Vec2{100.0f, 0.0f});
    swoopTo(world, swooper, Vec2{-20.0f, 0.0f});
    // Its mate has far to wait, and another bat's wait ran out long ago.
    int32_t mate = addBat(world, tuning, Vec2{0.0f, -155.0f});
    pairUp(world, swooper, mate);
    int32_t other = addBat(world, tuning, Vec2{0.0f, 155.0f});
    batOf(world, other).turnIn = -500;
    Rng play(5, 2);
    std::vector<Event> events;
    for (int32_t step = 0;
         step < kStepsPerSecond && batWithId(world, swooper) != nullptr;
         ++step) {
        events.clear();
        playStep(world, tuning, play, Steer{}, events);
        REQUIRE(only(events, EventKind::CaverHurt).empty());
    }
    REQUIRE(batWithId(world, swooper) == nullptr);
    CHECK(kindsOf(events) == "Swing CreatureHurt CreatureKilled BatShriek");
    REQUIRE(events.size() == 4u);
    CHECK(events[2].id == swooper);
    CHECK(events[3].id == mate);
    CHECK(world.tally.dripBats == 1);
    CHECK(world.caver.health == 50.0f);

    // In the next step, the mate's tell begins, ahead of the bat that has
    // waited longer, though its own wait had far to go.
    events.clear();
    playStep(world, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) == "BatTell");
    REQUIRE(events.size() == 1u);
    CHECK(events[0].id == mate);
    CHECK_FALSE(batOf(world, mate).next);
}

TEST_CASE("A mate whose partner dies during another bat's turn takes the "
          "turn after it, before any bat that has waited longer") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.reach = 100.0f;
    // A spent bat beside the caver, and its mate with far to wait; another
    // bat in its tell; and one more, whose wait ran out long ago.
    int32_t spent = addBat(world, tuning, Vec2{20.0f, 0.0f}, BatMove::Spent);
    batOf(world, spent).left = 60;
    int32_t mate = addBat(world, tuning, Vec2{0.0f, -125.0f});
    pairUp(world, spent, mate);
    int32_t telling = addBat(world, tuning, Vec2{-125.0f, 0.0f},
                             BatMove::Tell);
    batOf(world, telling).left = 40;
    int32_t waiting = addBat(world, tuning, Vec2{0.0f, 125.0f});
    batOf(world, waiting).turnIn = -500;
    Rng play(3, 2);
    std::vector<Event> events;
    swingPick(world, tuning, play, events);
    REQUIRE(only(events, EventKind::BatShriek).size() == 1u);
    REQUIRE(batWithId(world, spent) == nullptr);

    // The turn the bat in its tell is taking runs its course, and the next
    // is the mate's.
    std::vector<int32_t> tellers;
    for (int32_t step = 0; step < 6 * kStepsPerSecond && tellers.size() < 2;
         ++step) {
        for (const Event& event :
             only(batsOnce(world, tuning, play), EventKind::BatTell)) {
            tellers.push_back(event.id);
        }
        REQUIRE(inTurn(world) <= 1);
    }
    CHECK(tellers == std::vector<int32_t>{mate, waiting});
}

TEST_CASE("Both of a pair felled by one swing: neither is left to shriek") {
    Tuning tuning;
    World world = playingWorld(tuning);
    int32_t a = addBat(world, tuning, Vec2{20.0f, 0.0f}, BatMove::Spent);
    int32_t b = addBat(world, tuning, Vec2{22.0f, 8.0f}, BatMove::Spent);
    pairUp(world, a, b);
    Rng play(3, 2);
    std::vector<Event> events;
    swingPick(world, tuning, play, events);
    CHECK(kindsOf(events) ==
          "Swing CreatureHurt CreatureKilled CreatureHurt CreatureKilled");
    CHECK(world.bats.empty());
    CHECK(world.tally.dripBats == 2);
}

TEST_CASE("The pick swings at the nearest creature, crawler or bat, and "
          "reports its hits by id") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // The bat came out first, and is a little farther off.
    int32_t bat = addBat(world, tuning, Vec2{26.0f, 6.0f}, BatMove::Spent);
    int32_t crawler = addCrawler(world, tuning, Vec2{20.0f, 0.0f}).id;
    Rng play(3, 2);
    std::vector<Event> events;
    swingPick(world, tuning, play, events);
    CHECK(kindsOf(events) ==
          "Swing CreatureHurt CreatureKilled CreatureHurt CreatureKilled");
    REQUIRE(events.size() == 5u);
    // Aimed at the crawler, the nearer.
    CHECK(events[0].angle == doctest::Approx(0.0f));
    CHECK(events[0].count == 2);
    CHECK(events[1].id == bat);
    CHECK(events[3].id == crawler);
    CHECK(world.tally.dripBats == 1);
    CHECK(world.tally.paleCrawlers == 1);

    // A bat nearer than a crawler is the one aimed at.
    World nearer = playingWorld(tuning);
    addCrawler(nearer, tuning, Vec2{25.0f, 0.0f}).health = 1000.0f;
    addBat(nearer, tuning, Vec2{0.0f, 20.0f}, BatMove::Spent);
    events.clear();
    swingPick(nearer, tuning, play, events);
    REQUIRE_FALSE(events.empty());
    CHECK(events[0].angle == doctest::Approx(kPi / 2.0f));
}

TEST_CASE("\"Hot Wick: Creatures in the heart of the light lose 5 health a "
          "second\", Drip Bats too, though a burn doesn't end a turn") {
    Tuning tuning;
    World world = playingWorld(tuning);
    levelOf(world, Upgrade::hot_wick) = 4;
    // With the light reaching 150, its heart reaches 75. A swooping bat in
    // it is burning away, and its mate is far out.
    int32_t swooper = addBat(world, tuning, Vec2{40.0f, 0.0f});
    swoopTo(world, swooper, Vec2{-20.0f, 0.0f});
    batOf(world, swooper).health = 0.1f;
    int32_t mate = addBat(world, tuning, Vec2{0.0f, -155.0f});
    pairUp(world, swooper, mate);
    // A tough one, in its tell in the heart.
    int32_t tough = addBat(world, tuning, Vec2{0.0f, 50.0f}, BatMove::Tell);
    batOf(world, tough).left = 30;
    batOf(world, tough).health = 100.0f;
    Rng play(3, 2);
    std::vector<Event> events;
    burnCrawlers(world, tuning, play, events);
    CHECK(kindsOf(events) ==
          "CreatureHurt CreatureKilled CreatureHurt BatShriek");
    REQUIRE(events.size() == 4u);
    CHECK(events[0].id == swooper);
    CHECK(events[0].by == HurtBy::HotWick);
    CHECK(events[0].creature == CreatureKind::DripBat);
    CHECK(events[1].by == HurtBy::HotWick);
    CHECK(events[2].id == tough);
    CHECK(events[2].amount == doctest::Approx(20.0f / kStepsPerSecond));
    CHECK(events[3].id == mate);
    CHECK(world.tally.dripBats == 1);
    CHECK(batOf(world, tough).move == BatMove::Tell);
    CHECK(batOf(world, tough).left == 30);
    CHECK(batOf(world, tough).knock == Vec2{});
}

TEST_CASE("A bat that falls over a stalagmite drops its spark at the "
          "stalagmite's foot, where it can be gathered") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addStalagmite(world, Vec2{40.0f, 0.0f}, 20.0f);
    // Over the stalagmite, with its edge within the pick's reach.
    addBat(world, tuning, Vec2{35.0f, 0.0f}, BatMove::Spent);
    Rng play(3, 2);
    std::vector<Event> events;
    swingPick(world, tuning, play, events);
    std::vector<Event> kills = only(events, EventKind::CreatureKilled);
    REQUIRE(kills.size() == 1u);
    CHECK(kills[0].at == Vec2{35.0f, 0.0f});
    REQUIRE(world.sparks.size() == 1u);
    // Straight out from the stalagmite's middle, toward where the bat fell,
    // to its edge.
    const Vec2 spark = sparkAt(world, 0).pos;
    CHECK(spark.x == doctest::Approx(20.0f));
    CHECK(std::fabs(spark.y) < 0.001f);
    // And it's gathered, as a spark on the floor beside the caver is.
    std::vector<Event> gathered;
    for (int32_t step = 0; step < kStepsPerSecond; ++step) {
        moveSparks(world, tuning, gathered);
    }
    CHECK(kindsOf(gathered) == "SparkGathered");
}

// The end of a run --------------------------------------------------------

TEST_CASE("After a fall, \"the bats circle overhead\", and none takes a "
          "turn") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.health = 0.0f;
    // The lamp is out, so the edge of the light is at the caver.
    world.lamp.reach = 0.0f;
    int32_t telling = addBat(world, tuning, Vec2{0.0f, -150.0f},
                             BatMove::Tell);
    batOf(world, telling).left = 10;
    int32_t swooping = addBat(world, tuning, Vec2{80.0f, 0.0f});
    swoopTo(world, swooping, Vec2{-20.0f, 0.0f});
    int32_t spent = addBat(world, tuning, Vec2{-30.0f, 10.0f},
                           BatMove::Spent);
    batOf(world, spent).left = 60;
    int32_t circling = addBat(world, tuning, Vec2{0.0f, 150.0f});
    batOf(world, circling).turnIn = -100;
    addBat(world, tuning, Vec2{-250.0f, 0.0f}, BatMove::Arriving);
    Rng play(3, 2);
    for (int32_t step = 0; step < 8 * kStepsPerSecond; ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
        REQUIRE(inTurn(world) == 0);
    }
    REQUIRE(world.bats.size() == 5u);
    for (const Bat& bat : world.bats) {
        CAPTURE(bat.id);
        CHECK(bat.move == BatMove::Circling);
        CHECK(length(bat.pos) >= 10.0f - 0.5f);
        CHECK(length(bat.pos) <= 40.0f + 0.5f);
    }
}

TEST_CASE("After a win, \"every creature flees into the dark and is "
          "gone\", the bats as well") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(10, 0);
    world.lamp.reach = 148.0f;
    int32_t swooping = addBat(world, tuning, Vec2{60.0f, 0.0f});
    swoopTo(world, swooping, Vec2{-20.0f, 0.0f});
    int32_t telling = addBat(world, tuning, Vec2{0.0f, 150.0f},
                             BatMove::Tell);
    batOf(world, telling).left = 10;
    addBat(world, tuning, Vec2{-150.0f, 0.0f});
    Rng play(3, 2);
    // The results come 4.5 seconds after a win, and they're gone by then.
    for (int32_t step = 0; step < stepsFor(4.5f); ++step) {
        REQUIRE(batsOnce(world, tuning, play).empty());
    }
    CHECK(world.bats.empty());
}

TEST_CASE("A run's bats circle overhead once the caver has fallen, and "
          "flee once the run is won, reporting nothing") {
    // Bats the pick can't fell come at 0:01, and the crawlers soon fell a
    // caver with little health.
    Tuning falling;
    falling.firstPairSeconds = 1.0f;
    falling.batHealth = 1000.0f;
    falling.caverHealth = 20.0f;
    falling.crawlerRate = 4.0f;
    Run fell(1234, falling);
    fell.light();
    for (int32_t step = 0;
         step < 90 * kStepsPerSecond && fell.phase() != Phase::Falling;
         ++step) {
        while (fell.offer()) {
            fell.choose(0);
        }
        fell.step(Steer{});
    }
    REQUIRE(fell.phase() == Phase::Falling);
    REQUIRE_FALSE(fell.world().bats.empty());
    fell.takeEvents();
    for (int32_t step = 0; step < stepsFor(2.6f) + 4 * kStepsPerSecond;
         ++step) {
        fell.step(Steer{});
        REQUIRE(inTurn(fell.world()) == 0);
    }
    CHECK(fell.phase() == Phase::Over);
    CHECK(fell.takeEvents().empty());
    for (const Bat& bat : fell.world().bats) {
        CHECK(distance(bat.pos, fell.world().caver.pos) <= 40.0f + 0.5f);
    }

    // Bats come at 0:01 into a run of six seconds, with no crawlers.
    Tuning winning = noCrawlers();
    winning.firstPairSeconds = 1.0f;
    winning.batHealth = 1000.0f;
    winning.runSeconds = 6.0f;
    Run won(77, winning);
    won.light();
    for (int32_t step = 0;
         step < 10 * kStepsPerSecond && won.phase() != Phase::Won; ++step) {
        while (won.offer()) {
            won.choose(0);
        }
        won.step(Steer{});
    }
    REQUIRE(won.phase() == Phase::Won);
    REQUIRE_FALSE(won.world().bats.empty());
    won.takeEvents();
    for (int32_t step = 0; step < stepsFor(4.5f); ++step) {
        won.step(Steer{});
    }
    CHECK(won.world().bats.empty());
    for (const Event& event : won.takeEvents()) {
        CHECK(event.kind == EventKind::SparkGathered);
    }
}
