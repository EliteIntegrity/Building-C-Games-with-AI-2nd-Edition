// Tests of the caver: how a run starts it, how it walks and faces, and how
// the crawlers that touch it hurt it.
#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>
#include <vector>

#include "base/angles.h"
#include "rules_worlds.h"

namespace {

// Walks the caver for a number of steps, steered the same way each time.
void walkFor(World& world, const Tuning& tuning, int32_t steps,
             Steer steer) {
    for (int32_t i = 0; i < steps; ++i) {
        walkCaver(world, tuning, steer);
    }
}

// Returns how fast the caver is walking.
float speedOf(const World& world) { return length(world.caver.vel); }

} // namespace

TEST_CASE("A run starts the same every time: \"Every run starts with "
          "none\"") {
    Tuning tuning;
    World world = startingWorld(tuning);
    CHECK(world.clock == 0);
    CHECK(world.caver.pos == Vec2{});
    CHECK(world.caver.vel == Vec2{});
    CHECK(world.caver.health == 50.0f);
    CHECK(world.caver.maxHealth == 50.0f);
    CHECK(world.caver.facing == 0.0f);
    CHECK(world.caver.safe == 0);
    CHECK(world.pick.readyIn == 0);
    CHECK(world.pick.backswingIn == 0);
    CHECK(world.lamp.reach == 46.0f);
    CHECK(world.level.number == 1);
    CHECK(world.level.sparks == 0);
    CHECK(world.level.needed == 5);
    CHECK(world.level.owed == 0);
    CHECK_FALSE(world.level.offer.has_value());
    for (int32_t taken : world.upgrades) {
        CHECK(taken == 0);
    }
    CHECK(world.crawlers.empty());
    CHECK(world.sparks.empty());
    CHECK(world.nextId == 1);

    // A run's world on the title is that world.
    Run run(77);
    CHECK(run.world().caver.health == 50.0f);
    CHECK(run.world().level.needed == 5);
    CHECK(run.world().lamp.reach == 46.0f);
    CHECK_FALSE(run.offer().has_value());
}

TEST_CASE("\"Walking: 68 pixels a second, in any direction.\"") {
    Tuning tuning;
    const Steer ways[] = {{100, 0}, {-100, 0}, {0, 100},
                          {0, -100}, {100, 100}, {-100, 100}};
    for (Steer way : ways) {
        CAPTURE(way.x);
        CAPTURE(way.y);
        World world = startingWorld(tuning);
        walkFor(world, tuning, stepsFor(0.5f), way);
        CHECK(speedOf(world) == doctest::Approx(68.0f).epsilon(0.01));
        // Over the next second, it walks 68 pixels the way it's steered.
        Vec2 from = world.caver.pos;
        walkFor(world, tuning, kStepsPerSecond, way);
        Vec2 moved = world.caver.pos - from;
        CHECK(length(moved) == doctest::Approx(68.0f).epsilon(0.01));
        Vec2 wanted = normalized(Vec2{static_cast<float>(way.x),
                                      static_cast<float>(way.y)});
        CHECK(dot(normalized(moved), wanted) > 0.9999f);
    }
}

TEST_CASE("Steering short of 100 walks at that share of the speed") {
    Tuning tuning;
    World world = startingWorld(tuning);
    walkFor(world, tuning, stepsFor(0.5f), Steer{50, 0});
    CHECK(speedOf(world) == doctest::Approx(34.0f).epsilon(0.01));
}

TEST_CASE("\"The caver picks up speed and slows down quickly, but not at "
          "once\"") {
    Tuning tuning;
    World world = startingWorld(tuning);
    walkCaver(world, tuning, Steer{100, 0});
    CHECK(speedOf(world) > 0.0f);
    CHECK(speedOf(world) < 34.0f);
    walkFor(world, tuning, stepsFor(0.25f) - 1, Steer{100, 0});
    CHECK(speedOf(world) > 0.9f * 68.0f);
    walkFor(world, tuning, stepsFor(0.5f), Steer{100, 0});

    // Letting go, it slows, but doesn't stop at once.
    walkCaver(world, tuning, Steer{});
    CHECK(speedOf(world) > 34.0f);
    walkFor(world, tuning, stepsFor(0.25f) - 1, Steer{});
    CHECK(speedOf(world) < 0.1f * 68.0f);
}

TEST_CASE("The caver \"faces the way it's walking\", and keeps facing it "
          "when it stops") {
    Tuning tuning;
    World world = startingWorld(tuning);
    walkCaver(world, tuning, Steer{0, 100});
    CHECK(std::fabs(angleDiff(world.caver.facing, kPi / 2.0f)) < 1e-4f);
    walkFor(world, tuning, 60, Steer{});
    CHECK(std::fabs(angleDiff(world.caver.facing, kPi / 2.0f)) < 1e-4f);
    walkCaver(world, tuning, Steer{-100, 0});
    CHECK(std::fabs(angleDiff(world.caver.facing, kPi)) < 1e-4f);
    walkCaver(world, tuning, Steer{100, -100});
    CHECK(std::fabs(angleDiff(world.caver.facing, -kPi / 4.0f)) < 1e-4f);
}

TEST_CASE("\"Light Boots: You walk 6.8 pixels a second faster\"") {
    Tuning tuning;
    World world = startingWorld(tuning);
    levelOf(world, Upgrade::light_boots) = 4;
    walkFor(world, tuning, stepsFor(0.5f), Steer{0, -100});
    CHECK(speedOf(world) == doctest::Approx(95.2f).epsilon(0.01));
}

TEST_CASE("\"A creature that touches you takes its damage off your health "
          "and knocks you back.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // A crawler whose body overlaps the caver's by a pixel, to its right.
    int32_t id = addCrawler(world, tuning, Vec2{10.0f, 0.0f}).id;
    std::vector<Event> events;
    biteCaver(world, tuning, events);

    REQUIRE(events.size() == 1u);
    const Event& bite = events[0];
    CHECK(bite.kind == EventKind::CaverHurt);
    CHECK(bite.id == id);
    CHECK(bite.creature == CreatureKind::PaleCrawler);
    CHECK(bite.amount == doctest::Approx(4.0f));
    CHECK(bite.left == doctest::Approx(46.0f));
    CHECK(bite.at == Vec2{});
    CHECK(world.caver.health == doctest::Approx(46.0f));
    // The caver is shoved away from the biter, at 110 pixels a second.
    CHECK(world.caver.knock.x == doctest::Approx(-110.0f));
    CHECK(world.caver.knock.y == doctest::Approx(0.0f));
    // "It dips by up to 6% when you're hit."
    CHECK(world.lamp.dip == stepsFor(tuning.dipSeconds));
    // The biter can't climb over the caver: it's pushed out to its edge.
    CHECK(crawlerAt(world, 0).pos.x >= 11.0f - 1e-3f);

    // The shove moves the caver, and dies away within half a second.
    float before = world.caver.pos.x;
    walkFor(world, tuning, 6, Steer{});
    CHECK(world.caver.pos.x < before - 1.0f);
    walkFor(world, tuning, stepsFor(0.5f) - 6, Steer{});
    CHECK(length(world.caver.knock) < 11.0f);
}

TEST_CASE("Only a creature that touches bites, and an elder bites 1.3 "
          "times as hard") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // A gap of a pixel between the bodies is no touch.
    addCrawler(world, tuning, Vec2{0.0f, 12.0f});
    std::vector<Event> events;
    biteCaver(world, tuning, events);
    CHECK(events.empty());
    CHECK(world.caver.health == 50.0f);

    World elder = playingWorld(tuning);
    addCrawler(elder, tuning, Vec2{0.0f, -14.0f}, CreatureKind::ElderCrawler);
    biteCaver(elder, tuning, events);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].creature == CreatureKind::ElderCrawler);
    CHECK(events[0].amount == doctest::Approx(5.2f));
    CHECK(elder.caver.health == doctest::Approx(44.8f));
}

TEST_CASE("\"For 0.8 seconds after that, nothing else can hurt you\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addCrawler(world, tuning, Vec2{10.0f, 0.0f});
    addCrawler(world, tuning, Vec2{-10.0f, 0.0f});
    std::vector<int32_t> biteSteps;
    std::vector<int32_t> biters;
    for (int32_t step = 0; step < 200; ++step) {
        // Both crawlers press against the caver all the while.
        crawlerAt(world, 0).pos = world.caver.pos + Vec2{10.0f, 0.0f};
        crawlerAt(world, 1).pos = world.caver.pos + Vec2{-10.0f, 0.0f};
        walkCaver(world, tuning, Steer{});
        std::vector<Event> events;
        biteCaver(world, tuning, events);
        for (const Event& event : events) {
            biteSteps.push_back(step);
            biters.push_back(event.id);
        }
    }
    // One bite at a time, the lowest id first, 96 steps apart.
    CHECK(biteSteps == std::vector<int32_t>{0, 96, 192});
    CHECK(biters == std::vector<int32_t>{1, 1, 1});
    CHECK(world.caver.health == doctest::Approx(38.0f));
}

TEST_CASE("A bite never takes health below 0, and a fallen caver isn't "
          "bitten") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.health = 3.0f;
    addCrawler(world, tuning, Vec2{0.0f, 10.0f});
    std::vector<Event> events;
    biteCaver(world, tuning, events);
    REQUIRE(events.size() == 1u);
    CHECK(events[0].left == 0.0f);
    CHECK(world.caver.health == 0.0f);

    world.caver.safe = 0;
    events.clear();
    biteCaver(world, tuning, events);
    CHECK(events.empty());
}
