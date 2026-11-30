// Tests of the sparks: how they fly to the caver and are gathered, how they
// go out, and the levels they buy. Each builds a small world by hand and
// runs the sparks alone, with the caver standing in the middle.
#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

#include "rules_worlds.h"

namespace {

// Moves the sparks for a number of steps, and returns what they reported.
std::vector<Event> sparksFor(World& world, const Tuning& tuning,
                             int32_t steps) {
    std::vector<Event> events;
    for (int32_t i = 0; i < steps; ++i) {
        moveSparks(world, tuning, events);
    }
    return events;
}

// Gathers one spark of a worth at once, by dropping it on the caver, and
// returns what that reported.
std::vector<Event> gatherOne(World& world, const Tuning& tuning,
                             int32_t worth = 1) {
    addSpark(world, world.caver.pos + Vec2{0.0f, 3.0f}, worth);
    return sparksFor(world, tuning, 1);
}

} // namespace

TEST_CASE("\"A spark within 30 pixels of you flies to you, faster and "
          "faster, and it's gathered when it reaches you.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addSpark(world, Vec2{29.0f, 0.0f});
    std::vector<Event> events;
    float lastStride = 0.0f;
    int32_t steps = 0;
    while (events.empty() && steps < kStepsPerSecond / 2) {
        Vec2 from = sparkAt(world, 0).pos;
        moveSparks(world, tuning, events);
        ++steps;
        if (!world.sparks.empty()) {
            const Spark& spark = sparkAt(world, 0);
            float stride = distance(from, spark.pos);
            CHECK(spark.flying > 0);
            CHECK(spark.pos.x < from.x);
            CHECK(stride >= lastStride - 1e-4f);
            lastStride = stride;
        }
    }
    // It's gathered within half a second.
    REQUIRE(events.size() == 1u);
    CHECK(events[0].kind == EventKind::SparkGathered);
    CHECK(events[0].count == 1);
    CHECK(events[0].at == world.caver.pos);
    CHECK(world.sparks.empty());
    CHECK(world.level.sparks == 1);
    CHECK(world.tally.sparks == 1);
}

TEST_CASE("A spark lying farther than 30 pixels off stays where it lies") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addSpark(world, Vec2{0.0f, 31.0f});
    CHECK(sparksFor(world, tuning, 5 * kStepsPerSecond).empty());
    REQUIRE(world.sparks.size() == 1u);
    CHECK(sparkAt(world, 0).pos == Vec2{0.0f, 31.0f});
    CHECK(sparkAt(world, 0).flying == 0);
}

TEST_CASE("\"Lodestone: Sparks fly to you from 15 pixels farther, half the "
          "starting 30\"") {
    Tuning tuning;
    World plain = playingWorld(tuning);
    addSpark(plain, Vec2{-44.0f, 0.0f});
    sparksFor(plain, tuning, kStepsPerSecond);
    CHECK(plain.sparks.size() == 1u);

    World lodestone = playingWorld(tuning);
    levelOf(lodestone, Upgrade::lodestone) = 1;
    addSpark(lodestone, Vec2{-44.0f, 0.0f});
    CHECK(sparksFor(lodestone, tuning, kStepsPerSecond).size() == 1u);
    CHECK(lodestone.sparks.empty());
}

TEST_CASE("A spark flying to the caver keeps flying, even as the caver "
          "walks off") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addSpark(world, Vec2{25.0f, 0.0f});
    sparksFor(world, tuning, 1);
    REQUIRE(world.sparks.size() == 1u);
    REQUIRE(sparkAt(world, 0).flying > 0);
    world.caver.pos = Vec2{-100.0f, 0.0f};
    std::vector<Event> events = sparksFor(world, tuning, 2 * kStepsPerSecond);
    CHECK(events.size() == 1u);
    CHECK(world.sparks.empty());
}

TEST_CASE("A spark is \"flung a little way\" as it falls, and slows to "
          "rest") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addSpark(world, Vec2{300.0f, 0.0f}).vel = Vec2{50.0f, 0.0f};
    sparksFor(world, tuning, 2 * kStepsPerSecond);
    REQUIRE(world.sparks.size() == 1u);
    CHECK(length(sparkAt(world, 0).vel) < 0.5f);
    CHECK(sparkAt(world, 0).pos.x > 300.0f);
    CHECK(sparkAt(world, 0).pos.x < 320.0f);
}

TEST_CASE("\"A spark that isn't gathered sputters for 6 seconds and goes "
          "out, 45 seconds after it fell.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addSpark(world, Vec2{300.0f, 0.0f});
    CHECK(sparksFor(world, tuning, 45 * kStepsPerSecond - 1).empty());
    REQUIRE(world.sparks.size() == 1u);
    CHECK(sparkAt(world, 0).age == 45 * kStepsPerSecond - 1);
    // Going out isn't gathering, so nothing is reported.
    CHECK(sparksFor(world, tuning, 1).empty());
    CHECK(world.sparks.empty());
    CHECK(world.tally.sparks == 0);
}

TEST_CASE("Levels cost \"5, 8, 12, 16, 21, 26, 32 and so on\"") {
    Tuning tuning;
    const int32_t costs[] = {5, 8, 12, 16, 21, 26, 32};
    for (int32_t level = 1; level <= 7; ++level) {
        CAPTURE(level);
        CHECK(sparksToNextLevel(level, tuning) == costs[level - 1]);
    }
    // 5 + 3 x 12 + 12 x 12 / 4 at level 13, about where a run ends.
    CHECK(sparksToNextLevel(13, tuning) == 77);
}

TEST_CASE("\"Gathered sparks fill the spark bar, and a full bar is a new "
          "level.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    std::vector<int32_t> gatheredAtEachLevel;
    for (int32_t gathered = 1; gathered <= 120; ++gathered) {
        std::vector<Event> events = gatherOne(world, tuning);
        REQUIRE(events.size() >= 1u);
        CHECK(events[0].kind == EventKind::SparkGathered);
        for (const Event& event : only(events, EventKind::LevelUp)) {
            gatheredAtEachLevel.push_back(gathered);
            CHECK(event.count == world.level.number);
            CHECK(event.at == world.caver.pos);
        }
    }
    CHECK(gatheredAtEachLevel ==
          std::vector<int32_t>{5, 13, 25, 41, 62, 88, 120});
    CHECK(world.level.number == 8);
    CHECK(world.level.sparks == 0);
    CHECK(world.level.needed == 38);
    // With no run to hold, the levels' cards are owed.
    CHECK(world.level.owed == 7);
    CHECK(world.tally.sparks == 120);
}

TEST_CASE("A new level keeps the sparks left over, and \"flares 40 pixels "
          "wider\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.level.sparks = 4;
    std::vector<Event> events = gatherOne(world, tuning, 5);
    CHECK(kindsOf(events) == "SparkGathered LevelUp");
    CHECK(world.level.number == 2);
    CHECK(world.level.sparks == 4);
    CHECK(world.level.needed == 8);
    CHECK(world.level.owed == 1);
    CHECK(world.lamp.flare == stepsFor(tuning.flareSeconds));
}

TEST_CASE("Two big sparks at once can buy two levels, each reported after "
          "its spark") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.level.sparks = 4;
    addSpark(world, Vec2{0.0f, 2.0f}, 5);
    addSpark(world, Vec2{2.0f, 0.0f}, 5);
    std::vector<Event> events = sparksFor(world, tuning, 1);
    CHECK(kindsOf(events) == "SparkGathered LevelUp SparkGathered LevelUp");
    std::vector<Event> levels = only(events, EventKind::LevelUp);
    REQUIRE(levels.size() == 2u);
    CHECK(levels[0].count == 2);
    CHECK(levels[1].count == 3);
    CHECK(world.level.number == 3);
    CHECK(world.level.sparks == 1);
    CHECK(world.level.needed == 12);
    CHECK(world.level.owed == 2);
}

TEST_CASE("\"When the run is won, every spark that's left flies to "
          "you.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(10, 0);
    world.level.sparks = 4;
    addSpark(world, Vec2{2000.0f, 0.0f});
    addSpark(world, Vec2{0.0f, -900.0f}, 5);
    // The results come 4.5 seconds after a win.
    std::vector<Event> events =
        sparksFor(world, tuning, 4 * kStepsPerSecond + kStepsPerSecond / 2);
    CHECK(kindsOf(events) == "SparkGathered SparkGathered");
    CHECK(world.sparks.empty());
    CHECK(world.tally.sparks == 6);
    // The run is over, so no level begins.
    CHECK(world.level.number == 1);
    CHECK(world.level.sparks == 4);
    CHECK(world.level.owed == 0);
}
