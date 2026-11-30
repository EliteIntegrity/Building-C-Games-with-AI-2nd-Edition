// Tests of the crawlers: when and where they come out of the dark, the
// numbers they come out with, and how they walk, crowd and react to the
// light. Each builds a small world by hand and runs one system alone.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "rules_worlds.h"

namespace {

// Brings crawlers out of the dark for a number of steps, from a time on the
// clock, and returns every one that came out. If the clock moves, it moves
// on before each step's crawlers come, as it does in play. They're taken
// away again each step, so none is brought back and the limit isn't met.
std::vector<Crawler> comeOut(World world, const Tuning& tuning,
                             int32_t steps, bool clockMoves = true) {
    Rng play(11, 2);
    std::vector<Crawler> out;
    for (int32_t i = 0; i < steps; ++i) {
        if (clockMoves) {
            ++world.clock;
        }
        bringCrawlers(world, tuning, play);
        out.insert(out.end(), world.crawlers.begin(), world.crawlers.end());
        world.crawlers.clear();
    }
    return out;
}

// Returns a world in play at a time on the clock.
World worldAt(const Tuning& tuning, int32_t clock) {
    World world = playingWorld(tuning);
    world.clock = clock;
    return world;
}

// Returns how many crawlers the design's rate brings out over a number of
// steps after a time on the clock, worked out from the design's own words.
double designedCount(int32_t from, int32_t steps) {
    double total = 0.0;
    for (int32_t i = 1; i <= steps; ++i) {
        double m = static_cast<double>(from + i) / (60.0 * kStepsPerSecond);
        double rate = 0.8 + 0.34 * m + 0.022 * m * m;
        if (from + i >= clockAt(9, 0)) {
            rate *= 1.25;
        }
        total += rate / kStepsPerSecond;
    }
    return total;
}

// Returns the share of crawlers that came out on the side of the caver,
// which stands in the middle, that x points to.
double shareToTheRight(const std::vector<Crawler>& crawlers) {
    int32_t right = 0;
    for (const Crawler& crawler : crawlers) {
        right += crawler.pos.x > 0.0f ? 1 : 0;
    }
    return static_cast<double>(right) / static_cast<double>(crawlers.size());
}

// Returns the share of crawlers that are elders.
double elderShare(const std::vector<Crawler>& crawlers) {
    int32_t elders = 0;
    for (const Crawler& crawler : crawlers) {
        elders += crawler.kind == CreatureKind::ElderCrawler ? 1 : 0;
    }
    return static_cast<double>(elders) / static_cast<double>(crawlers.size());
}

// Returns the design's numbers with one or two crawlers coming out every
// step, to gather many of them quickly.
Tuning everyStep() {
    Tuning tuning;
    tuning.crawlerRate = 1.5f * static_cast<float>(kStepsPerSecond);
    tuning.crawlerRateGrowth = 0.0f;
    tuning.crawlerRateCurve = 0.0f;
    return tuning;
}

// Moves the crawlers for a number of steps.
void moveFor(World& world, const Tuning& tuning, int32_t steps) {
    for (int32_t i = 0; i < steps; ++i) {
        moveCrawlers(world, tuning);
    }
}

} // namespace

TEST_CASE("Crawlers \"come out at 0.8 + 0.34m + 0.022m² a second ... "
          "That's 0.8 a second at the start, 3 at 5:00 and 6.4 by "
          "10:00.\"") {
    Tuning tuning;
    const int32_t tenSeconds = 10 * kStepsPerSecond;
    // The ten seconds from 0:00, around 5:00, and up to 10:00, when they
    // come a quarter faster.
    const int32_t starts[] = {0, clockAt(4, 55), clockAt(9, 50)};
    for (int32_t start : starts) {
        CAPTURE(start);
        double count = static_cast<double>(
            comeOut(worldAt(tuning, start), tuning, tenSeconds).size());
        CHECK(std::fabs(count - designedCount(start, tenSeconds)) <= 1.0);
    }
    CHECK(comeOut(worldAt(tuning, 0), tuning, tenSeconds).size() == 8u);
}

TEST_CASE("\"From 9:00, crawlers come out a quarter faster.\"") {
    Tuning tuning;
    const int32_t tenSeconds = 10 * kStepsPerSecond;
    double before = static_cast<double>(
        comeOut(worldAt(tuning, clockAt(8, 50)), tuning, tenSeconds).size());
    double after = static_cast<double>(
        comeOut(worldAt(tuning, clockAt(9, 0)), tuning, tenSeconds).size());
    CHECK(std::fabs(before - designedCount(clockAt(8, 50), tenSeconds)) <=
          1.0);
    CHECK(std::fabs(after - designedCount(clockAt(9, 0), tenSeconds)) <= 1.0);
    CHECK(after > 1.2 * before);
}

TEST_CASE("Nothing comes out while the rate is 0") {
    Tuning tuning = noCrawlers();
    CHECK(comeOut(worldAt(tuning, 0), tuning, 6000).empty());
}

TEST_CASE("\"Every creature comes out of the dark just beyond the edge of "
          "the light: a crawler 14 to 70 pixels past it.\"") {
    Tuning tuning = everyStep();
    std::vector<Crawler> out = comeOut(worldAt(tuning, 0), tuning, 2000,
                                       false);
    REQUIRE(out.size() >= 2900u);
    float nearest = 1e9f;
    float farthest = 0.0f;
    for (const Crawler& crawler : out) {
        float away = length(crawler.pos);
        nearest = std::min(nearest, away);
        farthest = std::max(farthest, away);
    }
    CHECK(nearest >= 164.0f - 0.01f);
    CHECK(farthest <= 220.0f + 0.01f);
    CHECK(nearest < 167.0f);
    CHECK(farthest > 217.0f);
    // A caver standing still meets them from every side alike.
    CHECK(shareToTheRight(out) > 0.45);
    CHECK(shareToTheRight(out) < 0.55);
}

TEST_CASE("\"Half the time, a caver on the move meets them coming the "
          "other way\"") {
    Tuning tuning = everyStep();
    World world = worldAt(tuning, 0);
    world.caver.vel = Vec2{68.0f, 0.0f};
    std::vector<Crawler> out = comeOut(world, tuning, 2000, false);
    // Half come from ahead, and half from anywhere, so three in four come
    // from the side the caver walks toward.
    CHECK(shareToTheRight(out) > 0.70);
    CHECK(shareToTheRight(out) < 0.80);
}

TEST_CASE("A crawler's numbers come from the minutes played: \"at 1:30 "
          "it's 3 more\"") {
    Tuning tuning = everyStep();
    std::vector<Crawler> out =
        comeOut(worldAt(tuning, clockAt(1, 30)), tuning, 1000, false);
    REQUIRE_FALSE(out.empty());
    float slowest = 1e9f;
    float fastest = 0.0f;
    for (const Crawler& crawler : out) {
        REQUIRE(crawler.kind == CreatureKind::PaleCrawler);
        // "Health 9, +2 a minute", "Damage 4, +0.3 a minute"
        CHECK(crawler.health == doctest::Approx(12.0f));
        CHECK(crawler.damage == doctest::Approx(4.45f));
        CHECK(crawler.vel == Vec2{});
        CHECK(crawler.knock == Vec2{});
        slowest = std::min(slowest, crawler.speed);
        fastest = std::max(fastest, crawler.speed);
    }
    // "Speed 30, +1.4 a minute", and "from 0.9 to 1.12 times its speed"
    CHECK(slowest >= 0.9f * 32.1f - 0.001f);
    CHECK(fastest <= 1.12f * 32.1f + 0.001f);
    CHECK(slowest < 0.92f * 32.1f);
    CHECK(fastest > 1.10f * 32.1f);
}

TEST_CASE("\"Elders appear from 3:30. Their share of the crawlers rises "
          "evenly to 8%, about 1 in 12, by 7:30.\"") {
    Tuning tuning = everyStep();
    std::vector<Crawler> early =
        comeOut(worldAt(tuning, clockAt(3, 29)), tuning, 4000, false);
    CHECK(elderShare(early) == 0.0);
    std::vector<Crawler> midway =
        comeOut(worldAt(tuning, clockAt(5, 30)), tuning, 5000, false);
    CHECK(elderShare(midway) > 0.03);
    CHECK(elderShare(midway) < 0.05);
    for (int32_t minute : {7, 9}) {
        CAPTURE(minute);
        std::vector<Crawler> late =
            comeOut(worldAt(tuning, clockAt(minute, 30)), tuning, 5000,
                    false);
        CHECK(elderShare(late) > 0.065);
        CHECK(elderShare(late) < 0.095);
    }
}

TEST_CASE("An elder's numbers are a crawler's, as the design's table "
          "scales them") {
    Tuning tuning = everyStep();
    std::vector<Crawler> out =
        comeOut(worldAt(tuning, clockAt(7, 30)), tuning, 3000, false);
    int32_t elders = 0;
    for (const Crawler& crawler : out) {
        if (crawler.kind != CreatureKind::ElderCrawler) {
            continue;
        }
        ++elders;
        // At 7:30 a crawler has 24 health, 6.25 damage and a speed of 40.5.
        CHECK(crawler.health == doctest::Approx(108.0f));
        CHECK(crawler.damage == doctest::Approx(8.125f));
        CHECK(crawler.speed >= 0.9f * 28.35f - 0.001f);
        CHECK(crawler.speed <= 1.12f * 28.35f + 0.001f);
    }
    CHECK(elders > 100);
}

TEST_CASE("\"Every creature keeps one id for its whole life\", and no two "
          "share one") {
    Tuning tuning = everyStep();
    World world = worldAt(tuning, 0);
    world.nextId = 40;
    std::vector<Crawler> out = comeOut(world, tuning, 100, false);
    REQUIRE(out.size() >= 100u);
    for (size_t i = 0; i < out.size(); ++i) {
        CHECK(out[i].id == 40 + static_cast<int32_t>(i));
    }
}

TEST_CASE("\"No more than 300 creatures are out at once.\"") {
    Tuning tuning = everyStep();
    World world = worldAt(tuning, 0);
    Rng play(11, 2);
    for (int32_t i = 0; i < 300; ++i) {
        addCrawler(world, tuning, Vec2{100.0f, 0.0f});
    }
    for (int32_t step = 0; step < 600; ++step) {
        bringCrawlers(world, tuning, play);
        REQUIRE(world.crawlers.size() == 300u);
    }
    // The crawlers due while 300 were out never come: with room again,
    // they come at the rate, one or two a step here, and not all at once.
    world.crawlers.resize(200);
    bringCrawlers(world, tuning, play);
    CHECK(world.crawlers.size() >= 201u);
    CHECK(world.crawlers.size() <= 202u);
    CHECK(crawlerAt(world, 200).id == 301);
}

TEST_CASE("\"A creature left more than 240 pixels beyond the light's edge "
          "comes back out of the dark near you, a few at a time.\"") {
    Tuning tuning = noCrawlers();
    World world = worldAt(tuning, clockAt(2, 0));
    Rng play(11, 2);
    // Ten crawlers 260 pixels past the edge, and one 230 past it.
    for (int32_t i = 0; i < 10; ++i) {
        addCrawler(world, tuning, Vec2{0.0f, -410.0f - static_cast<float>(i)})
            .health = 5.0f + static_cast<float>(i);
    }
    int32_t staying = addCrawler(world, tuning, Vec2{380.0f, 0.0f}).id;
    bringCrawlers(world, tuning, play);
    int32_t back = 0;
    for (const Crawler& crawler : world.crawlers) {
        back += length(crawler.pos) < 300.0f ? 1 : 0;
    }
    CHECK(back >= 1);
    CHECK(back <= tuning.returnsPerStep);
    for (int32_t step = 0; step < 10; ++step) {
        bringCrawlers(world, tuning, play);
    }
    // Each comes back where a new one would come out, as itself.
    REQUIRE(world.crawlers.size() == 11u);
    for (int32_t i = 0; i < 10; ++i) {
        const Crawler& crawler = world.crawlers[static_cast<size_t>(i)];
        CHECK(crawler.id == i + 1);
        CHECK(crawler.health == 5.0f + static_cast<float>(i));
        CHECK(length(crawler.pos) >= 164.0f - 0.01f);
        CHECK(length(crawler.pos) <= 220.0f + 0.01f);
    }
    const Crawler* stayed = crawlerWithId(world, staying);
    REQUIRE(stayed != nullptr);
    CHECK(stayed->pos == Vec2{380.0f, 0.0f});
}

TEST_CASE("The Pale Crawler \"comes straight for you\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addCrawler(world, tuning, Vec2{300.0f, 0.0f});
    addCrawler(world, tuning, Vec2{-100.0f, -100.0f});
    moveFor(world, tuning, kStepsPerSecond);
    CHECK(crawlerAt(world, 0).pos.x < 290.0f);
    CHECK(crawlerAt(world, 0).pos.y == doctest::Approx(0.0f));
    Vec2 second = crawlerAt(world, 1).pos;
    CHECK(second.x > -95.0f);
    CHECK(second.x == doctest::Approx(second.y));
}

TEST_CASE("\"Crawlers hurry through the dark at 1.35 times their speed, and "
          "creep at 0.8 times it in the light.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // One deep in the dark, one well inside the light's reach of 150.
    addCrawler(world, tuning, Vec2{300.0f, 0.0f});
    addCrawler(world, tuning, Vec2{0.0f, 100.0f});
    moveFor(world, tuning, 2 * kStepsPerSecond);
    Vec2 dark = crawlerAt(world, 0).pos;
    Vec2 light = crawlerAt(world, 1).pos;
    moveFor(world, tuning, kStepsPerSecond / 4);
    float hurried = distance(dark, crawlerAt(world, 0).pos);
    float crept = distance(light, crawlerAt(world, 1).pos);
    CHECK(hurried == doctest::Approx(1.35f * 30.0f / 4.0f).epsilon(0.05));
    CHECK(crept == doctest::Approx(0.8f * 30.0f / 4.0f).epsilon(0.05));
}

TEST_CASE("A crawler is in the light by its middle, so one whose body "
          "overlaps the light's edge still hurries") {
    Tuning tuning;
    World world = playingWorld(tuning);
    // With the light reaching 150, this one's middle is 2 pixels past its
    // edge, though its body, 5 from its middle to its edge, reaches 3
    // pixels into the light. The other's middle is 2 pixels inside it.
    addCrawler(world, tuning, Vec2{152.0f, 0.0f});
    addCrawler(world, tuning, Vec2{-148.0f, 0.0f});
    // Each is held where it is for two seconds, so its walking settles on
    // the pace it takes there.
    for (int32_t step = 0; step < 2 * kStepsPerSecond; ++step) {
        moveCrawlers(world, tuning);
        crawlerAt(world, 0).pos = Vec2{152.0f, 0.0f};
        crawlerAt(world, 1).pos = Vec2{-148.0f, 0.0f};
    }
    // "Crawlers hurry through the dark at 1.35 times their speed, and creep
    // at 0.8 times it in the light."
    CHECK(length(crawlerAt(world, 0).vel) ==
          doctest::Approx(1.35f * 30.0f).epsilon(0.01));
    CHECK(length(crawlerAt(world, 1).vel) ==
          doctest::Approx(0.8f * 30.0f).epsilon(0.01));
}

TEST_CASE("\"Each one is a little faster or slower than the next\", and "
          "walks at its own speed") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addCrawler(world, tuning, Vec2{400.0f, 0.0f}).speed = 27.0f;
    addCrawler(world, tuning, Vec2{-400.0f, 0.0f}).speed = 33.6f;
    moveFor(world, tuning, 2 * kStepsPerSecond);
    float slow = 400.0f - crawlerAt(world, 0).pos.x;
    float fast = crawlerAt(world, 1).pos.x + 400.0f;
    CHECK(fast / slow == doctest::Approx(33.6f / 27.0f).epsilon(0.02));
}

TEST_CASE("A hit's shove \"dies away in a fraction of a second\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Crawler& crawler = addCrawler(world, tuning, Vec2{20.0f, 0.0f});
    crawler.knock = Vec2{120.0f, 0.0f};
    moveFor(world, tuning, 6);
    // The shove carries it away from the caver at first.
    CHECK(crawlerAt(world, 0).pos.x > 23.0f);
    moveFor(world, tuning, kStepsPerSecond / 2 - 6);
    CHECK(length(crawlerAt(world, 0).knock) < 12.0f);
}

TEST_CASE("\"Crawlers crowd around you instead of climbing over each "
          "other\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addCrawler(world, tuning, Vec2{400.0f, 0.0f});
    addCrawler(world, tuning, Vec2{400.0f, 0.0f});
    moveCrawlers(world, tuning);
    CHECK(distance(crawlerAt(world, 0).pos, crawlerAt(world, 1).pos) > 1.0f);
    moveFor(world, tuning, kStepsPerSecond);
    CHECK(distance(crawlerAt(world, 0).pos, crawlerAt(world, 1).pos) >=
          0.9f * 10.0f - 0.5f);
}

TEST_CASE("The elder \"shoulders smaller crawlers aside\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    addCrawler(world, tuning, Vec2{400.0f, 0.0f}, CreatureKind::ElderCrawler);
    addCrawler(world, tuning, Vec2{400.0f, 3.0f});
    moveCrawlers(world, tuning);
    float elderMoved = distance(crawlerAt(world, 0).pos, Vec2{400.0f, 0.0f});
    float paleMoved = distance(crawlerAt(world, 1).pos, Vec2{400.0f, 3.0f});
    CHECK(paleMoved > 1.5f * elderMoved);
}

TEST_CASE("After a fall, \"the crawlers close in and wait\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.health = 0.0f;
    addCrawler(world, tuning, Vec2{100.0f, 0.0f});
    moveFor(world, tuning, 10 * kStepsPerSecond);
    float gap = distance(crawlerAt(world, 0).pos, world.caver.pos) - 11.0f;
    CHECK(gap >= -0.01f);
    CHECK(gap <= 4.0f);
}

TEST_CASE("After a win, \"every creature flees into the dark and is "
          "gone\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(10, 0);
    world.lamp.reach = 148.0f;
    int32_t pale = addCrawler(world, tuning, Vec2{20.0f, 0.0f}).id;
    addCrawler(world, tuning, Vec2{-60.0f, 30.0f}, CreatureKind::ElderCrawler);
    moveFor(world, tuning, kStepsPerSecond / 2);
    REQUIRE(world.crawlers.size() == 2u);
    CHECK(crawlerAt(world, 0).pos.x > 20.0f);
    CHECK(length(crawlerAt(world, 1).pos) > length(Vec2{-60.0f, 30.0f}));
    // The results come 4.5 seconds after a win, and a crawler that was by
    // the caver is gone by then. A slow elder takes a little longer.
    moveFor(world, tuning, 4 * kStepsPerSecond);
    CHECK(crawlerWithId(world, pale) == nullptr);
    moveFor(world, tuning, 4 * kStepsPerSecond);
    CHECK(world.crawlers.empty());
}
