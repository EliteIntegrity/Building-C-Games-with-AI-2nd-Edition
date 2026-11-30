// Tests of the pick's arc as the screen shows it: that it reaches, sweeps
// and doubles behind as the rules' own stats make the pick at every level
// of the upgrades that change it, and that it's aimed where the pick's next
// swing goes, at exact reach and in a tie between kinds too, with its twin
// where that swing's Backswing follows, not where one already waiting
// goes, in worlds built by hand with the rules' tests' helpers and checked
// against the rules' own swing.
#include <doctest/doctest.h>

#include <cmath>
#include <cstdint>
#include <vector>

#include "base/angles.h"
#include "flow/arc.h"
#include "look/signs.h"
#include "rules_worlds.h"

namespace {

// Says whether two angles are the same way, give or take a little.
bool sameWay(float a, float b) { return std::fabs(angleDiff(a, b)) < 1e-4f; }

// Swings the pick for one step, and returns the swings it made, the first
// swing's and any backswing's.
std::vector<Event> swingsOf(World& world, const Tuning& tuning, Rng& play) {
    std::vector<Event> events;
    swingPick(world, tuning, play, events);
    std::vector<Event> swings;
    for (const Event& event : events) {
        if (event.kind == EventKind::Swing) {
            swings.push_back(event);
        }
    }
    return swings;
}

} // namespace

TEST_CASE("The pick's arc reaches, sweeps and doubles behind as the rules "
          "make the pick, at every level of Long Haft, Wide Swing and "
          "Backswing") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    const int32_t mostHaft =
        tuning.mostLevels[static_cast<size_t>(Upgrade::long_haft)];
    const int32_t mostWide =
        tuning.mostLevels[static_cast<size_t>(Upgrade::wide_swing)];
    for (int32_t haft = 0; haft <= mostHaft; ++haft) {
        for (int32_t wide = 0; wide <= mostWide; ++wide) {
            for (int32_t back = 0; back <= 1; ++back) {
                levelOf(world, Upgrade::long_haft) = haft;
                levelOf(world, Upgrade::wide_swing) = wide;
                levelOf(world, Upgrade::backswing) = back;
                const Stats stats = statsFor(world, tuning);
                const PickArc arc = pickArc(world, tuning);
                CAPTURE(haft);
                CAPTURE(wide);
                CAPTURE(back);
                CHECK(arc.reach == stats.reach);
                CHECK(arc.arc == stats.arc);
                CHECK(arc.backswing == stats.backswing);
            }
        }
    }
    // At its most, Wide Swing makes a full circle, and no more.
    CHECK(pickArc(world, tuning).arc == kTau);
}

TEST_CASE("Wide Swing widens the pick's arc by 120 degrees a level, so "
          "that it's round at the second, its most, or at the first with "
          "Backswing") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    CHECK(tuning.mostLevels[static_cast<size_t>(Upgrade::wide_swing)] == 2);
    levelOf(world, Upgrade::wide_swing) = 1;
    const PickArc one = pickArc(world, tuning);
    CHECK(one.arc == doctest::Approx(radians(240.0f)));
    CHECK_FALSE(signs::spansOf(one).closed);
    // Backswing's twin behind, 240 degrees wide too, meets it: one ring.
    levelOf(world, Upgrade::backswing) = 1;
    CHECK(signs::spansOf(pickArc(world, tuning)).closed);
    levelOf(world, Upgrade::backswing) = 0;
    levelOf(world, Upgrade::wide_swing) = 2;
    const PickArc two = pickArc(world, tuning);
    CHECK(two.arc == kTau);
    CHECK(signs::spansOf(two).closed);
}

TEST_CASE("The pick's arc faces the way the caver does while nothing is "
          "within reach, and is around the caver") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.pos = Vec2{100.0f, -40.0f};
    world.caver.facing = 2.0f;
    // A crawler well out of reach, and a bat just out of it.
    addCrawler(world, tuning, world.caver.pos + Vec2{0.0f, 90.0f});
    addBat(world, tuning,
           world.caver.pos + Vec2{tuning.pickReach + tuning.batSize + 1.0f,
                                  0.0f});
    const PickArc arc = pickArc(world, tuning);
    CHECK(arc.at == world.caver.pos);
    CHECK(arc.aim == world.caver.facing);
}

TEST_CASE("The pick's arc is aimed at the creature whose edge is nearest "
          "within reach, crawler, elder or bat") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.facing = 0.0f;
    // A Pale Crawler whose edge is 20 off, below the caver.
    addCrawler(world, tuning, Vec2{0.0f, 25.0f});
    CHECK(sameWay(pickArc(world, tuning).aim, kPi / 2.0f));
    // An elder whose middle is farther off, but whose edge is nearer, at
    // 19.5, since it's bigger.
    addCrawler(world, tuning, Vec2{-28.0f, 0.0f}, CreatureKind::ElderCrawler);
    CHECK(sameWay(pickArc(world, tuning).aim, kPi));
    // A bat whose edge is 16 off, above the caver, is nearer still.
    addBat(world, tuning, Vec2{0.0f, -20.0f});
    CHECK(sameWay(pickArc(world, tuning).aim, -kPi / 2.0f));
}

TEST_CASE("The pick swings the way its arc was aimed, as far and as wide") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    levelOf(world, Upgrade::long_haft) = 2;
    levelOf(world, Upgrade::wide_swing) = 1;
    addCrawler(world, tuning, Vec2{-30.0f, 18.0f}).health = 1000.0f;
    addCrawler(world, tuning, Vec2{20.0f, -30.0f}).health = 1000.0f;
    const PickArc arc = pickArc(world, tuning);
    Rng play(3, 2);
    std::vector<Event> events;
    swingPick(world, tuning, play, events);
    bool swung = false;
    for (const Event& event : events) {
        if (event.kind != EventKind::Swing) {
            continue;
        }
        swung = true;
        CHECK(sameWay(event.angle, arc.aim));
        CHECK(event.reach == arc.reach);
        CHECK(event.arc == arc.arc);
    }
    CHECK(swung);
}

TEST_CASE("The pick's arc is aimed at a creature whose edge is at the "
          "pick's very reach, as the pick swings at it, and not one a hair "
          "beyond") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.facing = kPi;
    REQUIRE(tuning.pickReach == 32.0f);
    // A Pale Crawler's middle 37 pixels off and its edge, at 5, 32 off: at
    // the pick's reach exactly, as the rules work it out.
    const int32_t at = addCrawler(world, tuning, Vec2{0.0f, 37.0f}).id;
    crawlerAt(world, 0).health = 1000.0f;
    REQUIRE(distance(crawlerAt(world, 0).pos, world.caver.pos) -
                tuning.paleSize ==
            statsFor(world, tuning).reach);
    const PickArc arc = pickArc(world, tuning);
    CHECK(sameWay(arc.aim, kPi / 2.0f));
    Rng play(3, 2);
    const std::vector<Event> swings = swingsOf(world, tuning, play);
    REQUIRE(swings.size() == 1);
    CHECK(sameWay(swings[0].angle, arc.aim));
    CHECK(at > 0);
    // A hair farther, and neither the pick nor the arc reaches it.
    World beyond = playingWorld(tuning);
    beyond.caver.facing = kPi;
    addCrawler(beyond, tuning,
               Vec2{0.0f, std::nextafter(37.0f, 100.0f)});
    CHECK(pickArc(beyond, tuning).aim == kPi);
    Rng again(3, 2);
    CHECK(swingsOf(beyond, tuning, again).empty());
}

TEST_CASE("In a tie between kinds, the pick's arc is aimed at the creature "
          "with the lower id, a bat before a crawler, as the pick swings") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    // A bat, the lower id, whose edge is 20 off above the caver, and a
    // crawler, the higher, whose edge is 20 off to its right.
    const int32_t bat = addBat(world, tuning, Vec2{0.0f, -24.0f});
    batOf(world, bat).health = 1000.0f;
    const int32_t crawler = addCrawler(world, tuning, Vec2{25.0f, 0.0f}).id;
    crawlerAt(world, 0).health = 1000.0f;
    REQUIRE(bat < crawler);
    const PickArc arc = pickArc(world, tuning);
    CHECK(sameWay(arc.aim, -kPi / 2.0f));
    Rng play(3, 2);
    const std::vector<Event> swings = swingsOf(world, tuning, play);
    REQUIRE(swings.size() == 1);
    CHECK(sameWay(swings[0].angle, arc.aim));
}

TEST_CASE("The arc's twin shows where the next swing's Backswing will "
          "follow, not a Backswing already waiting from the last swing") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    levelOf(world, Upgrade::backswing) = 1;
    addCrawler(world, tuning, Vec2{25.0f, 0.0f}).health = 1000.0f;
    Rng play(3, 2);
    // The pick swings to the right, and its Backswing waits to follow to
    // the left.
    std::vector<Event> swings = swingsOf(world, tuning, play);
    REQUIRE(swings.size() == 1);
    REQUIRE(sameWay(swings[0].angle, 0.0f));
    REQUIRE(world.pick.backswingIn > 0);
    // While it waits, the crawler goes below the caver, and the arc turns
    // to it, with its twin above, where the next swing's Backswing will go.
    crawlerAt(world, 0).pos = Vec2{0.0f, 25.0f};
    const PickArc arc = pickArc(world, tuning);
    CHECK(sameWay(arc.aim, kPi / 2.0f));
    const signs::Spans spans = signs::spansOf(arc);
    REQUIRE(spans.count == 2);
    const float twin = (spans.spans[1].from + spans.spans[1].to) / 2.0f;
    CHECK(sameWay(twin, -kPi / 2.0f));
    // But the Backswing that was waiting goes where the last swing left
    // it, to the left, which the arc doesn't show.
    std::vector<Event> back;
    for (int32_t i = 0; i < stepsFor(tuning.backswingSeconds) && back.empty();
         ++i) {
        back = swingsOf(world, tuning, play);
    }
    REQUIRE(back.size() == 1);
    CHECK(back[0].backswing);
    CHECK(sameWay(back[0].angle, kPi));
    CHECK_FALSE(sameWay(back[0].angle, twin));
}
