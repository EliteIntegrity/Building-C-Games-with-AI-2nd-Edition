// Tests of the Drip Bats in steps of play: a swoop that crosses crawlers,
// a tell or a swoop that the cards hold, and the promise that every swoop
// can be dodged; and of the bats in whole runs. They share the helpers in
// rules_bat_helpers.h with the bats' other tests.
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

// Returns the steady reach at a time on the clock, from the design's words:
// 150 at 0:00, falling evenly to 48 at 10:00.
float steadyAt(int32_t clock) {
    float share =
        static_cast<float>(clock) / static_cast<float>(clockAt(10, 0));
    return 150.0f - 102.0f * share;
}

// Returns the minutes played at a time on the clock.
float minutesAt(int32_t clock) {
    return static_cast<float>(clock) / static_cast<float>(clockAt(1, 0));
}

// Gives a bat the numbers one has as it comes out at a time on the clock,
// from the design's table.
void numbersAt(Bat& bat, int32_t clock) {
    float m = minutesAt(clock);
    bat.health = 6.0f + m;
    bat.speed = 60.0f + 2.0f * m;
    bat.swoopSpeed = 180.0f + 5.0f * m;
    bat.damage = 5.0f + 0.3f * m;
}

// Returns steering at full tilt along a way, an angle in degrees.
Steer steerAt(float degrees) {
    Vec2 way = fromAngle(radians(degrees));
    return Steer{static_cast<int32_t>(std::lround(100.0f * way.x)),
                 static_cast<int32_t>(std::lround(100.0f * way.y))};
}

// Returns steering that wanders, turning every three quarters of a second.
Steer wandering(int32_t step) {
    int32_t turn = step / 90;
    return Steer{(turn * 37) % 201 - 100, (turn * 53) % 201 - 100};
}

// What became of one swoop at the caver.
struct SwoopOutcome {
    bool swooped = false;   // whether the swoop began
    bool ended = false;     // whether it ran its course
    int32_t hits = 0;       // how many times it hurt the caver
    float closest = 1e9f;   // how near the bat's middle came to the caver's
};

// Lets a bat swoop at the caver and says what became of it. The bat hangs
// a distance past the light's edge, and a way round from the caver, in
// degrees, with one step of its tell left and the numbers of a bat that
// came out at a time on the clock. The light is as it is then, or dipped
// by a hurt, and the caver is steered one way all the while, already
// walking at full speed if it's steered at all.
SwoopOutcome swoopAt(const Tuning& tuning, int32_t clock, bool dipped,
                     float past, float degrees, Steer steer) {
    World world = playingWorld(tuning);
    world.clock = clock;
    world.lamp.reach = steadyAt(clock) * (dipped ? 0.94f : 1.0f);
    float away = std::min(world.lamp.reach + past, 160.0f);
    int32_t id = addBat(world, tuning, fromAngle(radians(degrees)) * away,
                        BatMove::Tell);
    Bat& bat = batOf(world, id);
    bat.left = 1;
    numbersAt(bat, clock);
    Vec2 way{static_cast<float>(steer.x), static_cast<float>(steer.y)};
    world.caver.vel = normalized(way) * 68.0f;
    Rng play(3, 2);
    std::vector<Event> events;
    SwoopOutcome outcome;
    for (int32_t step = 0; step < 3 * kStepsPerSecond; ++step) {
        walkCaver(world, tuning, steer);
        moveBats(world, tuning, play, events);
        biteCaver(world, tuning, events);
        const Bat& now = batOf(world, id);
        if (now.move == BatMove::Swoop) {
            outcome.swooped = true;
            outcome.closest = std::min(outcome.closest,
                                       distance(now.pos, world.caver.pos));
        } else if (outcome.swooped) {
            outcome.ended = true;
            break;
        }
    }
    outcome.hits = static_cast<int32_t>(
        only(events, EventKind::CaverHurt).size());
    return outcome;
}

} // namespace

// Meetings in a step of play ------------------------------------------------

TEST_CASE("A swoop that crosses crawlers flies over them: neither stops, "
          "pushes or hurts the other") {
    Tuning tuning = nothingComes();
    World plain = playingWorld(tuning);
    plain.clock = clockAt(1, 0);
    // The pick won't swing, so that nothing but the bat could hurt them.
    plain.pick.readyIn = kNoTurn;
    for (float x : {60.0f, 90.0f, 120.0f}) {
        addCrawler(plain, tuning, Vec2{x, 0.0f});
    }
    // The same world with a bat about to swoop through all three.
    World crossed = plain;
    int32_t id = addBat(crossed, tuning, Vec2{150.0f, 0.0f}, BatMove::Tell);
    batOf(crossed, id).left = 1;
    Rng plainPlay(5, 2);
    Rng crossedPlay(5, 2);
    std::vector<Event> plainEvents;
    std::vector<Event> hurts;
    for (int32_t step = 0; step < kStepsPerSecond && hurts.empty(); ++step) {
        std::vector<Event> events;
        playStep(crossed, tuning, crossedPlay, Steer{}, events);
        playStep(plain, tuning, plainPlay, Steer{}, plainEvents);
        REQUIRE(only(events, EventKind::CreatureHurt).empty());
        REQUIRE(std::fabs(batOf(crossed, id).pos.y) < 0.001f);
        hurts = only(events, EventKind::CaverHurt);
        if (!hurts.empty()) {
            break;
        }
        // Until it reaches the caver, the crawlers walk just as they do
        // without it.
        REQUIRE(crossed.crawlers.size() == plain.crawlers.size());
        for (size_t i = 0; i < plain.crawlers.size(); ++i) {
            REQUIRE(crossed.crawlers[i].pos == plain.crawlers[i].pos);
        }
    }
    // It flew straight through them all, to the caver, and hit it.
    REQUIRE(hurts.size() == 1u);
    CHECK(hurts[0].id == id);
    CHECK(hurts[0].creature == CreatureKind::DripBat);
    CHECK(plainEvents.empty());
}

TEST_CASE("The run held for the cards in the middle of a tell or a swoop "
          "goes on as it was, and \"When the run goes on, nothing can hurt "
          "you for 0.5 seconds\"") {
    Tuning tuning = nothingComes();
    // Returns a world at 1:00 in which the next step brings a level, and in
    // which the pick won't swing.
    auto aboutToLevel = [&tuning]() {
        World world = playingWorld(tuning);
        world.clock = clockAt(1, 0);
        world.pick.readyIn = kNoTurn;
        world.level.sparks = 4;
        addSpark(world, Vec2{0.0f, 2.0f});
        return world;
    };
    Rng play(5, 2);

    // In a tell, with 30 steps of it left.
    World telling = aboutToLevel();
    int32_t teller = addBat(telling, tuning, Vec2{0.0f, -155.0f},
                            BatMove::Tell);
    batOf(telling, teller).left = 30;
    std::vector<Event> events;
    playStep(telling, tuning, play, Steer{}, events);
    REQUIRE(only(events, EventKind::LevelUp).size() == 1u);
    REQUIRE(telling.level.offer.has_value());
    const Bat told = batOf(telling, teller);
    CHECK(told.left == 29);
    events.clear();
    for (int32_t step = 0; step < 100; ++step) {
        playStep(telling, tuning, play, Steer{100, 0}, events);
    }
    CHECK(events.empty());
    CHECK(batOf(telling, teller).pos == told.pos);
    CHECK(batOf(telling, teller).left == 29);
    CHECK(batOf(telling, teller).move == BatMove::Tell);
    takeCard(telling, tuning, play, 0);
    // Its swoop begins once the 29 steps of its tell that were left have
    // gone by.
    int32_t steps = 0;
    while (only(events, EventKind::BatSwoop).empty() &&
           steps < kStepsPerSecond) {
        playStep(telling, tuning, play, Steer{}, events);
        ++steps;
    }
    CHECK(steps == 29);

    // In a swoop, 20 pixels short of touching the caver.
    World swooping = aboutToLevel();
    int32_t swooper = addBat(swooping, tuning, Vec2{30.0f, 0.0f});
    swoopTo(swooping, swooper, Vec2{-20.0f, 0.0f});
    events.clear();
    playStep(swooping, tuning, play, Steer{}, events);
    REQUIRE(swooping.level.offer.has_value());
    REQUIRE(only(events, EventKind::CaverHurt).empty());
    const Vec2 stopped = batOf(swooping, swooper).pos;
    REQUIRE(stopped.x < 30.0f);
    events.clear();
    for (int32_t step = 0; step < 100; ++step) {
        playStep(swooping, tuning, play, Steer{}, events);
    }
    CHECK(events.empty());
    CHECK(batOf(swooping, swooper).pos == stopped);
    takeCard(swooping, tuning, play, 0);
    CHECK(swooping.caver.safe == stepsFor(0.5f));
    // It flies on, through the caver, which is safe, and does no harm.
    for (int32_t step = 0; step < kStepsPerSecond &&
                           batOf(swooping, swooper).move == BatMove::Swoop;
         ++step) {
        playStep(swooping, tuning, play, Steer{}, events);
    }
    CHECK(batOf(swooping, swooper).move == BatMove::Spent);
    CHECK(only(events, EventKind::CaverHurt).empty());
    CHECK(swooping.caver.health == 50.0f);
}

TEST_CASE("\"Every swoop can be dodged. A caver who is walking across a "
          "swoop's path when it begins is always clear of it.\"") {
    Tuning tuning;
    // Times through the run, from the first pair to the last second, when
    // the light is at its smallest and the swoops at their fastest.
    const int32_t clocks[] = {clockAt(0, 45), clockAt(2, 30), clockAt(5, 0),
                              clockAt(7, 30), clockAt(9, 0), clockAt(9, 59)};
    // The ways the caver walks, in degrees round from the way to the bat:
    // straight across its path either way, or a third of a right angle
    // toward the bat or away from it.
    const float ways[] = {90.0f, -90.0f, 60.0f, -60.0f, 120.0f, -120.0f};
    int32_t dodged = 0;
    for (int32_t clock : clocks) {
        CAPTURE(clock);
        // The light as it is then, or dipped by a hurt, as small as it gets.
        for (bool dipped : {false, true}) {
            CAPTURE(dipped);
            // The bat at the near edge of its circle, or at the far edge.
            for (float past : {10.0f, 40.0f}) {
                CAPTURE(past);
                for (int32_t turn = 0; turn < 360; turn += 45) {
                    const float degrees = static_cast<float>(turn);
                    CAPTURE(degrees);
                    // A caver standing still is hit, so the swoop does
                    // reach it.
                    SwoopOutcome still =
                        swoopAt(tuning, clock, dipped, past, degrees, Steer{});
                    REQUIRE(still.swooped);
                    REQUIRE(still.hits == 1);
                    for (float way : ways) {
                        CAPTURE(way);
                        SwoopOutcome walking =
                            swoopAt(tuning, clock, dipped, past, degrees,
                                    steerAt(degrees + way));
                        REQUIRE(walking.swooped);
                        REQUIRE(walking.ended);
                        REQUIRE(walking.hits == 0);
                        REQUIRE(walking.closest > kTouching);
                        ++dodged;
                    }
                }
            }
        }
    }
    CHECK(dodged == 6 * 2 * 2 * 8 * 6);
}

// Whole runs ---------------------------------------------------------------

TEST_CASE("Whole runs: one bat at a time takes its turn, and the bats keep "
          "to their limits, to the wall and to the screen") {
    // No crawlers at the steady rate, so that the run is quick, but the
    // rings and the bats as the design gives them, and a caver hard to
    // fell.
    Tuning tuning;
    tuning.crawlerRate = 0.0f;
    tuning.crawlerRateGrowth = 0.0f;
    tuning.crawlerRateCurve = 0.0f;
    tuning.caverHealth = 1e6f;
    Run run(2026, tuning);
    run.light();
    int32_t choices = 0;
    int32_t firstPair = -1;
    int32_t rings = 0;
    int32_t tells = 0;
    int32_t swoops = 0;
    const int32_t steps = stepsFor(1.1f) + clockAt(3, 10);
    for (int32_t step = 0; step < steps; ++step) {
        while (run.offer()) {
            run.choose(choices++ % 3);
        }
        run.step(wandering(step));
        const World& world = run.world();
        for (const Event& event : run.takeEvents()) {
            if (event.kind == EventKind::BatPair && firstPair < 0) {
                firstPair = world.clock;
                CHECK(event.count == 1);
            }
            rings += event.kind == EventKind::Ring ? 1 : 0;
            tells += event.kind == EventKind::BatTell ? 1 : 0;
            swoops += event.kind == EventKind::BatSwoop ? 1 : 0;
        }
        CAPTURE(world.clock);
        REQUIRE(creaturesIn(world) <= 300u);
        REQUIRE(inTurn(world) <= 1);
        int32_t most = world.clock < clockAt(3, 0) ? 2 : 4;
        REQUIRE(static_cast<int32_t>(world.bats.size()) <= most);
        for (size_t i = 0; i < world.bats.size(); ++i) {
            const Bat& bat = world.bats[i];
            if (i > 0) {
                REQUIRE(world.bats[i - 1].id < bat.id);
            }
            REQUIRE(gapToWall(world.chamber, bat.pos, kBatSize) >=
                    -kRockSlack);
            if (bat.move == BatMove::Circling) {
                REQUIRE(distance(bat.pos, world.caver.pos) <=
                        160.0f + 0.01f);
            }
            for (const Crawler& crawler : world.crawlers) {
                REQUIRE(crawler.id != bat.id);
            }
        }
    }
    // The first pair came at 0:45, or a step or two after if the caver
    // stood where it had to draw its spot again and again.
    CHECK(firstPair >= clockAt(0, 45));
    CHECK(firstPair <= clockAt(0, 45) + 2);
    CHECK(rings == 1);
    CHECK(tells >= 10);
    CHECK(swoops > 0);
    CHECK(swoops <= tells);
}

TEST_CASE("A run's fingerprint takes in its bats, and how long a ring's "
          "crawlers wait") {
    // Two runs alike but for how fast their bats fly.
    Tuning slow = noCrawlers();
    slow.firstPairSeconds = 1.0f;
    Tuning quick = slow;
    quick.batSpeed = 62.0f;
    Run a(8, slow);
    Run b(8, quick);
    for (Run* run : {&a, &b}) {
        run->light();
        for (int32_t step = 0; step < stepsFor(1.1f) + stepsFor(1.5f);
             ++step) {
            run->step(Steer{});
        }
    }
    REQUIRE(a.world().bats.size() == 2u);
    REQUIRE(b.world().bats.size() == 2u);
    CHECK(a.world().caver.pos == b.world().caver.pos);
    CHECK_FALSE(a.world().bats[0].pos == b.world().bats[0].pos);
    CHECK(a.fingerprint() != b.fingerprint());

    // Two runs alike but for how long their rings wait.
    Tuning early = nothingComes();
    early.ringSeconds[0] = 1.0f;
    early.ringCrawlers[0] = 10;
    Tuning later = early;
    later.ringWaitShortest = 1.7f;
    later.ringWaitLongest = 2.1f;
    Run c(8, early);
    Run d(8, later);
    for (Run* run : {&c, &d}) {
        run->light();
        for (int32_t step = 0; step < stepsFor(1.1f) + stepsFor(1.0f) + 1;
             ++step) {
            run->step(Steer{});
        }
    }
    REQUIRE(c.world().crawlers.size() == 10u);
    REQUIRE(d.world().crawlers.size() == 10u);
    CHECK(c.world().crawlers[0].pos == d.world().crawlers[0].pos);
    CHECK(c.world().crawlers[0].wait != d.world().crawlers[0].wait);
    CHECK(c.fingerprint() != d.fingerprint());
}
