// Tests of the lamp's reach, as the creatures know it: its fall over the
// ten minutes, the upgrade that widens it, the flare and the dip, and how
// it changes at a run's start and end.
#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "rules_worlds.h"

namespace {

// Returns the steady reach at a time on the clock, from the design's words:
// 150 at 0:00, falling evenly to 48 at 10:00, and 20 more for each Bright
// Lamp.
float steadyAt(int32_t clock, int32_t brightLamps = 0) {
    float share = static_cast<float>(clock) / clockAt(10, 0);
    return 150.0f - 102.0f * share + 20.0f * static_cast<float>(brightLamps);
}

// Returns the lamp's reach while playing, for a world at a time on the
// clock.
float playingReach(const World& world, const Tuning& tuning) {
    return lampReach(world, tuning, Phase::Playing, 0);
}

} // namespace

TEST_CASE("\"Its reach starts at 150 pixels and falls steadily to 48 at "
          "10:00.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    const float reaches[] = {150.0f, 124.5f, 99.0f, 73.5f, 48.0f};
    for (int32_t quarter = 0; quarter <= 4; ++quarter) {
        CAPTURE(quarter);
        world.clock = quarter * clockAt(2, 30);
        CHECK(playingReach(world, tuning) ==
              doctest::Approx(reaches[quarter]).epsilon(0.0001));
    }
}

TEST_CASE("\"The Bright Lamp upgrade makes it reach 20 pixels farther for "
          "each level.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(5, 0);
    levelOf(world, Upgrade::bright_lamp) = 2;
    CHECK(playingReach(world, tuning) == doctest::Approx(139.0f));
}

TEST_CASE("\"It flares 40 pixels wider when you go up a level, fading over "
          "about a second.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.flare = stepsFor(1.0f);
    CHECK(playingReach(world, tuning) == doctest::Approx(190.0f));
    world.lamp.flare = stepsFor(0.5f);
    CHECK(playingReach(world, tuning) == doctest::Approx(170.0f));
    world.lamp.flare = 0;
    CHECK(playingReach(world, tuning) == doctest::Approx(150.0f));
}

TEST_CASE("\"It dips by up to 6% when you're hit.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.lamp.dip = stepsFor(tuning.dipSeconds);
    CHECK(playingReach(world, tuning) == doctest::Approx(141.0f));
    world.lamp.dip = stepsFor(tuning.dipSeconds) / 2;
    CHECK(playingReach(world, tuning) == doctest::Approx(145.5f));
    // A flare and a dip together: the dip takes its share of the flare too.
    world.lamp.flare = stepsFor(1.0f);
    world.lamp.dip = stepsFor(tuning.dipSeconds);
    CHECK(playingReach(world, tuning) == doctest::Approx(190.0f * 0.94f));
}

TEST_CASE("\"On the title, the lamp is turned down to 46 pixels.\"") {
    Tuning tuning;
    World world = startingWorld(tuning);
    CHECK(lampReach(world, tuning, Phase::Title, 0) == 46.0f);
    CHECK(lampReach(world, tuning, Phase::Title, 5000) == 46.0f);
}

TEST_CASE("Lighting the lamp: \"The flame flares up over 1.1 seconds, "
          "overshooting a little before it settles\"") {
    Tuning tuning;
    World world = startingWorld(tuning);
    const int32_t lighting = stepsFor(1.1f);
    CHECK(lampReach(world, tuning, Phase::Lighting, 0) ==
          doctest::Approx(46.0f));
    float highest = 0.0f;
    for (int32_t step = 0; step <= lighting; ++step) {
        float reach = lampReach(world, tuning, Phase::Lighting, step);
        CHECK(reach >= 46.0f - 0.001f);
        highest = std::max(highest, reach);
    }
    CHECK(highest > 151.0f);
    CHECK(highest < 166.0f);
    CHECK(lampReach(world, tuning, Phase::Lighting, lighting) ==
          doctest::Approx(150.0f));
}

TEST_CASE("\"When the caver falls, the lamp rolls away and goes out over "
          "2.6 seconds.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(3, 0);
    levelOf(world, Upgrade::bright_lamp) = 1;
    world.caver.health = 0.0f;
    // It goes out from the steady reach, with no flare or dip in it.
    world.lamp.flare = stepsFor(1.0f);
    world.lamp.dip = stepsFor(tuning.dipSeconds);
    float steady = steadyAt(clockAt(3, 0), 1);
    CHECK(lampReach(world, tuning, Phase::Falling, 0) ==
          doctest::Approx(steady));
    float last = steady;
    const int32_t out = stepsFor(2.6f);
    for (int32_t step = 1; step <= out; ++step) {
        float reach = lampReach(world, tuning, Phase::Falling, step);
        REQUIRE(reach <= last + 0.001f);
        last = reach;
    }
    CHECK(last == doctest::Approx(0.0f));
    // It goes out over the 2.6 seconds, not all at once.
    float midway = lampReach(world, tuning, Phase::Falling, out / 2);
    CHECK(midway > 0.1f * steady);
    CHECK(midway < 0.9f * steady);
    CHECK(lampReach(world, tuning, Phase::Over, 0) == 0.0f);
    CHECK(lampReach(world, tuning, Phase::Over, 900) == 0.0f);
}

TEST_CASE("\"When the run is won, the light swells 90 pixels wider over 2 "
          "seconds.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(10, 0);
    CHECK(lampReach(world, tuning, Phase::Won, 0) == doctest::Approx(48.0f));
    float last = 48.0f;
    for (int32_t step = 1; step <= stepsFor(2.0f); ++step) {
        float reach = lampReach(world, tuning, Phase::Won, step);
        REQUIRE(reach >= last - 0.001f);
        last = reach;
    }
    CHECK(last == doctest::Approx(138.0f));
    CHECK(lampReach(world, tuning, Phase::Won, stepsFor(5.0f)) ==
          doctest::Approx(138.0f));
    // It swells over the 2 seconds, not all at once.
    float midway = lampReach(world, tuning, Phase::Won, stepsFor(1.0f));
    CHECK(midway > 48.0f + 9.0f);
    CHECK(midway < 138.0f - 9.0f);
}

TEST_CASE("A step of play that brings a new level ends with the full "
          "flare, which then fades over a second") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    world.level.sparks = 4;
    addSpark(world, Vec2{0.0f, 2.0f});
    Rng play(5, 2);
    std::vector<Event> events;
    playStep(world, tuning, play, Steer{}, events);
    REQUIRE(only(events, EventKind::LevelUp).size() == 1u);
    CHECK(world.lamp.reach ==
          doctest::Approx(steadyAt(world.clock) + 40.0f).epsilon(0.0001));
    // While the cards wait, the run is held, and the flare stays full.
    playStep(world, tuning, play, Steer{}, events);
    CHECK(world.lamp.reach ==
          doctest::Approx(steadyAt(world.clock) + 40.0f).epsilon(0.0001));
    // The card taken may be Bright Lamp, which widens the steady reach.
    takeCard(world, tuning, play, 0);
    for (int32_t step = 0; step < stepsFor(1.0f); ++step) {
        playStep(world, tuning, play, Steer{}, events);
    }
    float steady = steadyAt(world.clock, levelOf(world, Upgrade::bright_lamp));
    CHECK(world.lamp.reach == doctest::Approx(steady).epsilon(0.0001));
}

TEST_CASE("A step of play in which the caver is bitten ends with the "
          "light dipped by 6%") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    world.clock = clockAt(1, 0);
    addCrawler(world, tuning, Vec2{9.5f, 0.0f}).health = 1000.0f;
    Rng play(5, 2);
    std::vector<Event> events;
    playStep(world, tuning, play, Steer{}, events);
    REQUIRE(only(events, EventKind::CaverHurt).size() == 1u);
    CHECK(world.lamp.reach ==
          doctest::Approx(steadyAt(world.clock) * 0.94f).epsilon(0.0001));
}
