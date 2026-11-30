// Tests of the pick: when it swings, what a swing hits, what a hit does,
// and the upgrades that change it. Each builds a small world by hand and
// runs the pick alone, with the caver standing in the middle.
#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>
#include <vector>

#include "base/angles.h"
#include "rules_worlds.h"

namespace {

// A health no swing in these tests can take away, so a crawler stays.
constexpr float kTough = 1000.0f;

// Returns the point at a distance and an angle in degrees from the middle.
Vec2 around(float distance, float degrees) {
    return fromAngle(radians(degrees)) * distance;
}

// Adds a crawler that the pick can't kill, and returns its id.
int32_t addTough(World& world, const Tuning& tuning, Vec2 pos,
                 CreatureKind kind = CreatureKind::PaleCrawler) {
    Crawler& crawler = addCrawler(world, tuning, pos, kind);
    crawler.health = kTough;
    return crawler.id;
}

// Runs the pick for one step, and returns what it reported.
std::vector<Event> swingOnce(World& world, const Tuning& tuning, Rng& play) {
    std::vector<Event> events;
    swingPick(world, tuning, play, events);
    return events;
}

// Runs the pick for a number of steps, and returns the steps on which a
// swing that isn't a backswing began.
std::vector<int32_t> swingSteps(World& world, const Tuning& tuning,
                                int32_t steps) {
    Rng play(3, 2);
    std::vector<int32_t> found;
    for (int32_t step = 0; step < steps; ++step) {
        for (const Event& event : swingOnce(world, tuning, play)) {
            if (event.kind == EventKind::Swing && !event.backswing) {
                found.push_back(step);
            }
        }
    }
    return found;
}

// Returns the steps between each swing and the next.
std::vector<int32_t> gaps(const std::vector<int32_t>& steps) {
    std::vector<int32_t> between;
    for (size_t i = 1; i < steps.size(); ++i) {
        between.push_back(steps[i] - steps[i - 1]);
    }
    return between;
}

// Says whether every gap between swings is the same number of steps.
bool allGapsAre(const std::vector<int32_t>& steps, int32_t gap) {
    for (int32_t between : gaps(steps)) {
        if (between != gap) {
            return false;
        }
    }
    return steps.size() >= 2u;
}

} // namespace

TEST_CASE("\"When nothing is within reach, it waits, ready.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(3, 2);
    // Reach is measured to the body's edge: this one's edge is 32.5 away.
    addTough(world, tuning, Vec2{37.5f, 0.0f});
    for (int32_t step = 0; step < 300; ++step) {
        REQUIRE(swingOnce(world, tuning, play).empty());
    }
    // An edge 31.5 away is within reach, and the waiting pick swings at
    // once.
    crawlerAt(world, 0).pos = Vec2{36.5f, 0.0f};
    std::vector<Event> events = swingOnce(world, tuning, play);
    REQUIRE_FALSE(events.empty());
    const Event& swing = events[0];
    CHECK(swing.kind == EventKind::Swing);
    CHECK_FALSE(swing.backswing);
    CHECK(swing.count == 1);
    CHECK(swing.at == Vec2{});
    CHECK(swing.angle == doctest::Approx(0.0f));
    CHECK(swing.reach == doctest::Approx(32.0f));
    CHECK(swing.arc == doctest::Approx(radians(120.0f)));
}

TEST_CASE("An elder's bigger body comes within reach sooner") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(3, 2);
    // Its middle is 40 away, but its edge is 31.5.
    addTough(world, tuning, Vec2{0.0f, 40.0f}, CreatureKind::ElderCrawler);
    std::vector<Event> events = swingOnce(world, tuning, play);
    REQUIRE_FALSE(events.empty());
    CHECK(events[0].angle == doctest::Approx(kPi / 2.0f));
}

TEST_CASE("\"When it's ready and a creature is within reach, it swings at "
          "the nearest one.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(3, 2);
    int32_t ahead = addTough(world, tuning, Vec2{20.0f, 0.0f});
    int32_t behind = addTough(world, tuning, Vec2{-25.0f, 0.0f});
    std::vector<Event> events = swingOnce(world, tuning, play);
    REQUIRE(events.size() == 2u);
    CHECK(events[0].angle == doctest::Approx(0.0f));
    CHECK(events[0].count == 1);
    CHECK(events[1].kind == EventKind::CreatureHurt);
    CHECK(events[1].id == ahead);
    CHECK(healthOf(world, behind) == kTough);

    // Nearness is to the edge of a body, so a big elder can be nearer than
    // a crawler whose middle is closer.
    World bodies = playingWorld(tuning);
    int32_t pale = addTough(bodies, tuning, Vec2{20.0f, 0.0f});
    int32_t elder = addTough(bodies, tuning, Vec2{0.0f, 22.0f},
                             CreatureKind::ElderCrawler);
    events = swingOnce(bodies, tuning, play);
    REQUIRE(events.size() == 2u);
    CHECK(events[0].angle == doctest::Approx(kPi / 2.0f));
    CHECK(events[1].id == elder);
    CHECK(healthOf(bodies, pale) == kTough);
}

TEST_CASE("\"A swing hits every creature within reach whose body is "
          "inside the arc\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(3, 2);
    int32_t target = addTough(world, tuning, Vec2{20.0f, 0.0f});
    int32_t inside = addTough(world, tuning, around(25.0f, 50.0f));
    // Its middle is 10 degrees past the arc's edge, but part of its body
    // is inside.
    int32_t straddling = addTough(world, tuning, around(25.0f, 70.0f));
    // All of its body is past the arc's edge.
    int32_t outside = addTough(world, tuning, around(25.0f, 85.0f));
    // Inside the arc, but out of reach.
    int32_t far = addTough(world, tuning, Vec2{40.0f, 0.0f});
    std::vector<Event> events = swingOnce(world, tuning, play);
    REQUIRE_FALSE(events.empty());
    CHECK(events[0].count == 3);
    CHECK(only(events, EventKind::CreatureHurt).size() == 3u);
    float struck = kTough - 12.0f;
    CHECK(healthOf(world, target) == struck);
    CHECK(healthOf(world, inside) == struck);
    CHECK(healthOf(world, straddling) == struck);
    CHECK(healthOf(world, outside) == kTough);
    CHECK(healthOf(world, far) == kTough);
}

TEST_CASE("A swing hits \"anything within 3 pixels of touching the caver, "
          "whichever way it is\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(3, 2);
    // The nearest, 1.5 pixels from touching, so the pick aims ahead.
    addTough(world, tuning, Vec2{12.5f, 0.0f});
    // Behind the caver, 2.5 pixels from touching it.
    int32_t near = addTough(world, tuning, Vec2{-13.5f, 0.0f});
    // To one side, outside the arc, 3.5 pixels from touching it.
    int32_t clear = addTough(world, tuning, Vec2{0.0f, -14.5f});
    std::vector<Event> events = swingOnce(world, tuning, play);
    REQUIRE_FALSE(events.empty());
    CHECK(events[0].angle == doctest::Approx(0.0f));
    CHECK(events[0].count == 2);
    CHECK(healthOf(world, near) == kTough - 12.0f);
    CHECK(healthOf(world, clear) == kTough);
}

TEST_CASE("The pick \"Swings every 1.05 seconds\" while something is in "
          "reach") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addTough(world, tuning, Vec2{20.0f, 0.0f});
    std::vector<int32_t> steps = swingSteps(world, tuning, 700);
    REQUIRE(steps.size() == 6u);
    CHECK(steps[0] == 0);
    CHECK(allGapsAre(steps, 126));
}

TEST_CASE("\"Quick Hands: The time between swings is multiplied by "
          "0.85\"") {
    Tuning tuning;
    World one = playingWorld(tuning);
    levelOf(one, Upgrade::quick_hands) = 1;
    addTough(one, tuning, Vec2{20.0f, 0.0f});
    // 1.05 times 0.85 is 0.8925 seconds, or 107 steps.
    CHECK(allGapsAre(swingSteps(one, tuning, 600), 107));

    World five = playingWorld(tuning);
    levelOf(five, Upgrade::quick_hands) = 5;
    addTough(five, tuning, Vec2{20.0f, 0.0f});
    // 1.05 times 0.85 to the fifth is 0.466 seconds, or 56 steps.
    CHECK(allGapsAre(swingSteps(five, tuning, 600), 56));
}

TEST_CASE("\"Heavy Pick: Swings deal 3.6 more damage, 30% of the starting "
          "12\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(3, 2);
    levelOf(world, Upgrade::heavy_pick) = 2;
    addCrawler(world, tuning, Vec2{20.0f, 0.0f}).health = 100.0f;
    std::vector<Event> events = swingOnce(world, tuning, play);
    std::vector<Event> hurts = only(events, EventKind::CreatureHurt);
    REQUIRE(hurts.size() == 1u);
    CHECK(hurts[0].amount == doctest::Approx(19.2f));
    CHECK(hurts[0].left == doctest::Approx(80.8f));
    CHECK(crawlerAt(world, 0).health == doctest::Approx(80.8f));
}

TEST_CASE("\"Wide Swing: The arc is 120 degrees wider, making a full "
          "circle at level 2\"") {
    Tuning tuning;
    Rng play(3, 2);
    CHECK(tuning.mostLevels[static_cast<size_t>(Upgrade::wide_swing)] == 2);
    for (int32_t level : {0, 1, 2}) {
        CAPTURE(level);
        World world = playingWorld(tuning);
        levelOf(world, Upgrade::wide_swing) = level;
        addTough(world, tuning, Vec2{20.0f, 0.0f});
        // Off to one side, 80 degrees round, and straight behind.
        addTough(world, tuning, around(25.0f, 80.0f));
        addTough(world, tuning, Vec2{-25.0f, 0.0f});
        std::vector<Event> events = swingOnce(world, tuning, play);
        REQUIRE_FALSE(events.empty());
        float degrees = 120.0f + 120.0f * static_cast<float>(level);
        CHECK(events[0].arc == doctest::Approx(radians(degrees)));
        CHECK(events[0].count == (level == 0 ? 1 : (level == 1 ? 2 : 3)));
    }
}

TEST_CASE("\"Long Haft: The pick reaches 4.8 pixels farther, 15% of the "
          "starting 32\"") {
    Tuning tuning;
    Rng play(3, 2);
    World plain = playingWorld(tuning);
    addTough(plain, tuning, Vec2{55.0f, 0.0f});
    CHECK(swingOnce(plain, tuning, play).empty());

    // At level 4, the pick reaches 51.2, past this body's edge at 50.
    World haft = playingWorld(tuning);
    levelOf(haft, Upgrade::long_haft) = 4;
    addTough(haft, tuning, Vec2{55.0f, 0.0f});
    std::vector<Event> events = swingOnce(haft, tuning, play);
    REQUIRE_FALSE(events.empty());
    CHECK(events[0].reach == doctest::Approx(51.2f));
    CHECK(events[0].count == 1);
}

TEST_CASE("\"Backswing: Each swing is followed, 0.16 seconds later, by one "
          "behind you\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(3, 2);
    levelOf(world, Upgrade::backswing) = 1;
    int32_t ahead = addTough(world, tuning, Vec2{20.0f, 0.0f});
    int32_t behind = addTough(world, tuning, Vec2{-25.0f, 0.0f});
    std::vector<int32_t> backswingSteps;
    std::vector<Event> backswings;
    for (int32_t step = 0; step < 200; ++step) {
        for (const Event& event : swingOnce(world, tuning, play)) {
            if (event.kind == EventKind::Swing && event.backswing) {
                backswingSteps.push_back(step);
                backswings.push_back(event);
            }
        }
        if (step == 100) {
            // Nothing behind now, but the next backswing still comes.
            REQUIRE(world.crawlers.size() == 2u);
            world.crawlers.erase(world.crawlers.begin() + 1);
        }
    }
    // 0.16 seconds is 19 steps, after the swings at steps 0 and 126.
    CHECK(backswingSteps == std::vector<int32_t>{19, 145});
    REQUIRE(backswings.size() == 2u);
    CHECK(std::fabs(angleDiff(backswings[0].angle, kPi)) < 1e-4f);
    CHECK(backswings[0].count == 1);
    CHECK(backswings[1].count == 0);
    CHECK(healthOf(world, ahead) == kTough - 24.0f);
    CHECK(crawlerWithId(world, behind) == nullptr);
    CHECK(backswings[0].reach == doctest::Approx(32.0f));
    CHECK(backswings[0].arc == doctest::Approx(radians(120.0f)));
}

TEST_CASE("\"Each hit knocks the creature back\": 120 for a crawler, 45 for "
          "an elder") {
    Tuning tuning;
    Rng play(3, 2);
    World world = playingWorld(tuning);
    Crawler& pale = addCrawler(world, tuning, Vec2{20.0f, 0.0f});
    pale.health = kTough;
    // A hit sets the shove afresh, whatever was left of the last one.
    pale.knock = Vec2{-30.0f, 5.0f};
    swingOnce(world, tuning, play);
    CHECK(crawlerAt(world, 0).knock.x == doctest::Approx(120.0f));
    CHECK(crawlerAt(world, 0).knock.y == doctest::Approx(0.0f));

    World elders = playingWorld(tuning);
    addTough(elders, tuning, Vec2{0.0f, -20.0f}, CreatureKind::ElderCrawler);
    swingOnce(elders, tuning, play);
    CHECK(crawlerAt(elders, 0).knock.x == doctest::Approx(0.0f));
    CHECK(crawlerAt(elders, 0).knock.y == doctest::Approx(-45.0f));
}

TEST_CASE("\"Every kill drops a spark where the creature fell, flung a "
          "little way\"") {
    Tuning tuning;
    Rng play(3, 2);
    World world = playingWorld(tuning);
    int32_t id = addCrawler(world, tuning, Vec2{20.0f, 0.0f}).id;
    std::vector<Event> events = swingOnce(world, tuning, play);
    CHECK(kindsOf(events) == "Swing CreatureHurt CreatureKilled");
    REQUIRE(events.size() == 3u);
    CHECK(events[1].id == id);
    CHECK(events[1].by == HurtBy::Pick);
    CHECK(events[1].amount == doctest::Approx(12.0f));
    CHECK(events[1].left == 0.0f);
    CHECK(events[2].id == id);
    CHECK(events[2].creature == CreatureKind::PaleCrawler);
    CHECK(events[2].count == 1);
    CHECK(events[2].at == Vec2{20.0f, 0.0f});
    // It leaves the world at once, and its spark lies where it fell.
    CHECK(world.crawlers.empty());
    REQUIRE(world.sparks.size() == 1u);
    const Spark& spark = sparkAt(world, 0);
    CHECK(distance(spark.pos, Vec2{20.0f, 0.0f}) < 0.5f);
    CHECK(spark.worth == 1);
    CHECK(spark.age == 0);
    CHECK(spark.flying == 0);
    CHECK(length(spark.vel) >= 19.99f);
    CHECK(length(spark.vel) <= 50.01f);
    CHECK(world.tally.paleCrawlers == 1);

    // "An elder drops a big one worth 5."
    World elders = playingWorld(tuning);
    addCrawler(elders, tuning, Vec2{0.0f, 20.0f}, CreatureKind::ElderCrawler)
        .health = 10.0f;
    events = swingOnce(elders, tuning, play);
    std::vector<Event> kills = only(events, EventKind::CreatureKilled);
    REQUIRE(kills.size() == 1u);
    CHECK(kills[0].creature == CreatureKind::ElderCrawler);
    CHECK(kills[0].count == 5);
    REQUIRE(elders.sparks.size() == 1u);
    CHECK(sparkAt(elders, 0).worth == 5);
    CHECK(elders.tally.elderCrawlers == 1);
    CHECK(elders.tally.paleCrawlers == 0);
}

TEST_CASE("A swing that kills two reports each hit and death in the order "
          "of their ids") {
    Tuning tuning;
    Rng play(3, 2);
    World world = playingWorld(tuning);
    // The first to come out is a little farther off, so the pick aims at
    // the second.
    int32_t first = addCrawler(world, tuning, Vec2{18.0f, 10.0f}).id;
    world.crawlers.back().health = 5.0f;
    int32_t second = addCrawler(world, tuning, Vec2{20.0f, 0.0f}).id;
    std::vector<Event> events = swingOnce(world, tuning, play);
    CHECK(kindsOf(events) ==
          "Swing CreatureHurt CreatureKilled CreatureHurt CreatureKilled");
    REQUIRE(events.size() == 5u);
    CHECK(events[0].angle == doctest::Approx(0.0f));
    CHECK(events[0].count == 2);
    CHECK(events[1].id == first);
    CHECK(events[2].id == first);
    CHECK(events[3].id == second);
    CHECK(events[4].id == second);
    CHECK(world.crawlers.empty());
    CHECK(world.sparks.size() == 2u);
    CHECK(world.tally.paleCrawlers == 2);
}
