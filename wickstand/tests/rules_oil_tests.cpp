// Tests of the lost cavers' oil: walking up to one takes its lamp's oil,
// and the light reaches 20 pixels farther for the rest of the run. Most
// build a small world by hand and run takeOil, the lamp or a step of play
// alone. The last walk a caver up to both lost cavers in whole runs,
// through chambers laid out from seeds.
#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "rules_worlds.h"

namespace {

// Returns the steady reach at a time on the clock, from the design's
// words: 150 at 0:00, falling evenly to 48 at 10:00, and 20 more for each
// Bright Lamp and for each lost caver's oil taken.
float steadyAt(int32_t clock, int32_t brightLamps = 0, int32_t oils = 0) {
    float share = static_cast<float>(clock) / clockAt(10, 0);
    return 150.0f - 102.0f * share +
           20.0f * static_cast<float>(brightLamps + oils);
}

// Lets the caver take what oil it can, and returns what that reported.
std::vector<Event> takeOnce(World& world, const Tuning& tuning) {
    std::vector<Event> events;
    takeOil(world, tuning, events);
    return events;
}

// Returns steering at full tilt from one point toward another, or none if
// the two are all but the same.
Steer steerToward(Vec2 from, Vec2 to) {
    Vec2 way = to - from;
    float away = length(way);
    if (away < 0.5f) {
        return Steer{};
    }
    return Steer{static_cast<int32_t>(std::lround(100.0f * way.x / away)),
                 static_cast<int32_t>(std::lround(100.0f * way.y / away))};
}

// Steps a run along a walk, steering at each step toward the next of its
// points that's 8 pixels or more from the caver, until the oil of the lost
// caver at a place in the chamber's list is taken or a number of steps
// have gone. Returns what the run reported meanwhile.
std::vector<Event> walkAlong(Run& run, const Walk& walk, size_t place,
                             int32_t mostSteps) {
    std::vector<Event> events;
    size_t next = 0;
    for (int32_t step = 0; step < mostSteps; ++step) {
        const World& world = run.world();
        if (world.chamber.lostCavers[place].oilTaken) {
            break;
        }
        while (next + 1 < walk.size() &&
               distance(world.caver.pos, walk[next]) < 8.0f) {
            ++next;
        }
        run.step(steerToward(world.caver.pos, walk[next]));
        for (const Event& event : run.takeEvents()) {
            events.push_back(event);
        }
    }
    return events;
}

} // namespace

TEST_CASE("\"Walk up to one of the lost cavers, and you take it\": once the "
          "caver's middle is within 24 pixels of theirs") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addLostCaver(world, Vec2{100.0f, 0.0f});
    addLostCaver(world, Vec2{-300.0f, 0.0f});
    CHECK(takeOnce(world, tuning).empty());

    // 24.5 pixels away is too far, and 23.5 is near enough.
    world.caver.pos = Vec2{75.5f, 0.0f};
    CHECK(takeOnce(world, tuning).empty());
    CHECK_FALSE(world.chamber.lostCavers[0].oilTaken);
    world.caver.pos = Vec2{76.5f, 0.0f};
    std::vector<Event> events = takeOnce(world, tuning);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].kind == EventKind::OilTaken);
    CHECK(events[0].at == Vec2{100.0f, 0.0f});
    CHECK(events[0].count == 0);
    CHECK(world.chamber.lostCavers[0].oilTaken);
    CHECK_FALSE(world.chamber.lostCavers[1].oilTaken);

    // A lamp's oil is taken once: standing by it longer takes nothing more.
    for (int32_t step = 0; step < 100; ++step) {
        REQUIRE(takeOnce(world, tuning).empty());
    }

    // The other is walked up to on the slant, 23.4 pixels from its middle.
    world.caver.pos = Vec2{-284.0f, -17.0f};
    events = takeOnce(world, tuning);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].kind == EventKind::OilTaken);
    CHECK(events[0].at == Vec2{-300.0f, 0.0f});
    CHECK(events[0].count == 1);
    CHECK(world.chamber.lostCavers[1].oilTaken);
}

TEST_CASE("Two lost cavers within reach at once are both taken, in the "
          "order of the chamber's list") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addLostCaver(world, Vec2{10.0f, 0.0f});
    addLostCaver(world, Vec2{0.0f, -12.0f});
    std::vector<Event> events = takeOnce(world, tuning);
    CHECK(kindsOf(events) == "OilTaken OilTaken");
    REQUIRE(events.size() == 2u);
    CHECK(events[0].count == 0);
    CHECK(events[0].at == Vec2{10.0f, 0.0f});
    CHECK(events[1].count == 1);
    CHECK(events[1].at == Vec2{0.0f, -12.0f});
}

TEST_CASE("Each lost caver's oil taken, \"your light reaches 20 pixels "
          "farther for the rest of the run\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addLostCaver(world, Vec2{300.0f, 0.0f});
    addLostCaver(world, Vec2{-300.0f, 0.0f});
    CHECK(lampReach(world, tuning, Phase::Playing, 0) ==
          doctest::Approx(150.0f));
    world.chamber.lostCavers[0].oilTaken = true;
    CHECK(lampReach(world, tuning, Phase::Playing, 0) ==
          doctest::Approx(170.0f));
    world.chamber.lostCavers[1].oilTaken = true;
    CHECK(lampReach(world, tuning, Phase::Playing, 0) ==
          doctest::Approx(190.0f));

    // It adds to the steady fall over the run, and to Bright Lamp: at 5:00
    // with two of each, 99 + 40 + 40.
    world.clock = clockAt(5, 0);
    levelOf(world, Upgrade::bright_lamp) = 2;
    CHECK(lampReach(world, tuning, Phase::Playing, 0) ==
          doctest::Approx(179.0f));
    CHECK(lampReach(world, tuning, Phase::Playing, 0) ==
          doctest::Approx(steadyAt(world.clock, 2, 2)));

    // It lasts to the end: the lamp goes out from it after a fall, and the
    // light swells 90 wider than it after a win.
    world.clock = clockAt(3, 0);
    CHECK(lampReach(world, tuning, Phase::Falling, 0) ==
          doctest::Approx(steadyAt(clockAt(3, 0), 2, 2)));
    world.clock = clockAt(10, 0);
    CHECK(lampReach(world, tuning, Phase::Won, stepsFor(2.0f)) ==
          doctest::Approx(48.0f + 40.0f + 40.0f + 90.0f));

    // On the title, the lamp is turned down to 46 pixels all the same.
    CHECK(lampReach(world, tuning, Phase::Title, 0) == 46.0f);
}

TEST_CASE("A step of play in which the caver walks up to a lost caver ends "
          "with the light 20 pixels farther") {
    Tuning tuning = noCrawlers();
    World world = playingWorld(tuning);
    addLostCaver(world, Vec2{40.0f, 0.0f});
    Rng play(5, 2);
    std::vector<Event> events;
    for (int32_t step = 0; step < kStepsPerSecond && events.empty();
         ++step) {
        playStep(world, tuning, play, Steer{100, 0}, events);
        if (events.empty()) {
            // Until then, the light is as it would be.
            REQUIRE(world.lamp.reach ==
                    doctest::Approx(steadyAt(world.clock)).epsilon(0.0001));
        }
    }
    CHECK(kindsOf(events) == "OilTaken");
    REQUIRE(events.size() == 1u);
    CHECK(events[0].at == Vec2{40.0f, 0.0f});
    CHECK(events[0].count == 0);
    CHECK(distance(world.caver.pos, Vec2{40.0f, 0.0f}) <= 24.0f);
    CHECK(world.lamp.reach ==
          doctest::Approx(steadyAt(world.clock, 0, 1)).epsilon(0.0001));
    // And so it stays, the steady fall aside.
    for (int32_t step = 0; step < 10 * kStepsPerSecond; ++step) {
        playStep(world, tuning, play, Steer{}, events);
    }
    CHECK(events.size() == 1u);
    CHECK(world.lamp.reach ==
          doctest::Approx(steadyAt(world.clock, 0, 1)).epsilon(0.0001));
}

TEST_CASE("No oil is taken in the step the run is won, nor in the step the "
          "caver falls") {
    Tuning tuning = noCrawlers();
    Rng play(5, 2);
    // "At 10:00 the dark draws back", before anything else can happen.
    World won = playingWorld(tuning);
    won.clock = clockAt(10, 0) - 1;
    addLostCaver(won, Vec2{10.0f, 0.0f});
    std::vector<Event> events;
    playStep(won, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) == "Win");
    CHECK_FALSE(won.chamber.lostCavers[0].oilTaken);

    // "If your health reaches 0 first, the caver falls", and nothing else
    // happens in that step.
    World fell = playingWorld(tuning);
    fell.caver.health = 3.0f;
    addCrawler(fell, tuning, Vec2{10.0f, 0.0f});
    addLostCaver(fell, Vec2{0.0f, 10.0f});
    events.clear();
    playStep(fell, tuning, play, Steer{}, events);
    CHECK(kindsOf(events) == "CaverHurt Fall");
    CHECK_FALSE(fell.chamber.lostCavers[0].oilTaken);
}

TEST_CASE("Whole runs: the caver walks up to both lost cavers, and takes "
          "their oil") {
    // Nothing comes out of the dark, so that nothing stops the walk.
    Tuning tuning = nothingComes();
    for (uint64_t seed = 1; seed <= 6; ++seed) {
        CAPTURE(seed);
        Run run(seed, tuning);
        run.light();
        for (int32_t step = 0; step < stepsFor(1.1f); ++step) {
            run.step(Steer{});
        }
        REQUIRE(run.phase() == Phase::Playing);
        const std::vector<LostCaver> lostCavers =
            run.world().chamber.lostCavers;
        REQUIRE(lostCavers.size() == 2u);
        std::vector<Event> taken;
        for (size_t place = 0; place < 2; ++place) {
            CAPTURE(place);
            if (run.world().chamber.lostCavers[place].oilTaken) {
                // It was taken on the way to the other.
                continue;
            }
            // A way there with 4 pixels to spare from the rock, ending 16
            // pixels from the lost caver's middle.
            std::optional<Walk> walk =
                findWalk(run.world().chamber, tuning, run.world().caver.pos,
                         lostCavers[place].pos, 16.0f, 4.0f);
            REQUIRE(walk.has_value());
            for (const Event& event :
                 walkAlong(run, *walk, place, 60 * kStepsPerSecond)) {
                if (event.kind == EventKind::OilTaken) {
                    taken.push_back(event);
                }
            }
            REQUIRE(run.world().chamber.lostCavers[place].oilTaken);
        }
        // Each lamp's oil was taken once, and reported where its lost caver
        // lies.
        REQUIRE(taken.size() == 2u);
        CHECK(taken[0].count != taken[1].count);
        for (const Event& event : taken) {
            REQUIRE(event.count >= 0);
            REQUIRE(event.count <= 1);
            CHECK(event.at == lostCavers[static_cast<size_t>(event.count)].pos);
        }
        CHECK(run.world().lamp.reach ==
              doctest::Approx(steadyAt(run.world().clock, 0, 2))
                  .epsilon(0.0001));
    }
}
