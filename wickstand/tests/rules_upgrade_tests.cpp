// Tests of the upgrades: what their levels make of the caver, the offer of
// three cards and its rules, taking a card, and the upgrades that work by
// themselves as the run goes on.
#include <doctest/doctest.h>

#include <array>
#include <cstdint>
#include <set>
#include <vector>

#include "base/angles.h"
#include "rules_worlds.h"

namespace {

// Every upgrade but Field Dressing, which is only a stand-in.
constexpr Upgrade kRealUpgrades[] = {
    Upgrade::quick_hands, Upgrade::heavy_pick,  Upgrade::bright_lamp,
    Upgrade::wide_swing,  Upgrade::long_haft,   Upgrade::light_boots,
    Upgrade::stout_heart, Upgrade::lodestone,   Upgrade::hot_wick,
    Upgrade::backswing,   Upgrade::second_wind};

// Sets every upgrade but the ones named to its most levels.
void fillAllBut(World& world, const Tuning& tuning,
                const std::vector<Upgrade>& left) {
    for (Upgrade upgrade : kRealUpgrades) {
        bool keep = false;
        for (Upgrade open : left) {
            keep = keep || open == upgrade;
        }
        if (!keep) {
            levelOf(world, upgrade) =
                tuning.mostLevels[static_cast<size_t>(upgrade)];
        }
    }
}

// Returns a world with one level owed and a card offer waiting.
World offering(const Tuning& tuning, Offer offer, int32_t owed = 1) {
    World world = playingWorld(tuning);
    world.level.number = 1 + owed;
    world.level.owed = owed;
    world.level.offer = offer;
    return world;
}

// The offer most of these tests hold out.
constexpr Offer kOffer{Upgrade::quick_hands, Upgrade::bright_lamp,
                       Upgrade::stout_heart};

} // namespace

TEST_CASE("A caver with no upgrades has the pick and the numbers it "
          "\"starts like this\"") {
    Tuning tuning;
    Stats stats = statsFor(startingWorld(tuning), tuning);
    CHECK(stats.swingSeconds == doctest::Approx(1.05f));
    CHECK(stats.damage == doctest::Approx(12.0f));
    CHECK(stats.reach == doctest::Approx(32.0f));
    CHECK(stats.arc == doctest::Approx(radians(120.0f)));
    CHECK(stats.walkSpeed == doctest::Approx(68.0f));
    CHECK(stats.gatherRange == doctest::Approx(30.0f));
    CHECK(stats.lampBonus == 0.0f);
    CHECK(stats.burn == 0.0f);
    CHECK(stats.heal == 0.0f);
    CHECK_FALSE(stats.backswing);
}

TEST_CASE("Each upgrade's levels add up as the design's table says") {
    Tuning tuning;
    World world = startingWorld(tuning);
    levelOf(world, Upgrade::quick_hands) = 2;
    levelOf(world, Upgrade::heavy_pick) = 5;
    levelOf(world, Upgrade::bright_lamp) = 3;
    levelOf(world, Upgrade::wide_swing) = 2;
    levelOf(world, Upgrade::long_haft) = 4;
    levelOf(world, Upgrade::light_boots) = 4;
    levelOf(world, Upgrade::lodestone) = 4;
    levelOf(world, Upgrade::hot_wick) = 4;
    levelOf(world, Upgrade::backswing) = 1;
    levelOf(world, Upgrade::second_wind) = 3;
    Stats stats = statsFor(world, tuning);
    CHECK(stats.swingSeconds == doctest::Approx(1.05f * 0.85f * 0.85f));
    CHECK(stats.damage == doctest::Approx(30.0f));
    CHECK(stats.lampBonus == doctest::Approx(60.0f));
    CHECK(stats.arc == doctest::Approx(kTau));
    CHECK(stats.reach == doctest::Approx(51.2f));
    CHECK(stats.walkSpeed == doctest::Approx(95.2f));
    CHECK(stats.gatherRange == doctest::Approx(90.0f));
    CHECK(stats.burn == doctest::Approx(20.0f));
    CHECK(stats.backswing);
    // 1 health every 4 seconds for each of the 3 levels.
    CHECK(stats.heal == doctest::Approx(0.75f));
}

TEST_CASE("\"The offer: three different upgrades, drawn at random, never "
          "one already at its most levels.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    levelOf(world, Upgrade::quick_hands) = 5;
    levelOf(world, Upgrade::long_haft) = 4;
    levelOf(world, Upgrade::backswing) = 1;
    levelOf(world, Upgrade::heavy_pick) = 4;
    Rng play(21, 2);
    std::set<Upgrade> seen;
    for (int32_t i = 0; i < 2000; ++i) {
        Offer offer = drawOffer(world, tuning, play);
        REQUIRE(offer[0] != offer[1]);
        REQUIRE(offer[0] != offer[2]);
        REQUIRE(offer[1] != offer[2]);
        REQUIRE_FALSE(holds(offer, Upgrade::quick_hands));
        REQUIRE_FALSE(holds(offer, Upgrade::long_haft));
        REQUIRE_FALSE(holds(offer, Upgrade::backswing));
        REQUIRE_FALSE(holds(offer, Upgrade::field_dressing));
        seen.insert(offer.begin(), offer.end());
    }
    // Every other upgrade comes up, Heavy Pick's last level among them.
    CHECK(seen.size() == 8u);
    CHECK(seen.count(Upgrade::heavy_pick) == 1u);
}

TEST_CASE("\"If fewer than three upgrades are left, Field Dressing fills "
          "the gap.\"") {
    Tuning tuning;
    Rng play(21, 2);
    World two = playingWorld(tuning);
    fillAllBut(two, tuning, {Upgrade::lodestone, Upgrade::wide_swing});
    for (int32_t i = 0; i < 200; ++i) {
        Offer offer = drawOffer(two, tuning, play);
        REQUIRE(holds(offer, Upgrade::lodestone));
        REQUIRE(holds(offer, Upgrade::wide_swing));
        REQUIRE(offer[2] == Upgrade::field_dressing);
    }

    World one = playingWorld(tuning);
    fillAllBut(one, tuning, {Upgrade::second_wind});
    Offer last = drawOffer(one, tuning, play);
    CHECK(last == Offer{Upgrade::second_wind, Upgrade::field_dressing,
                        Upgrade::field_dressing});

    World none = playingWorld(tuning);
    fillAllBut(none, tuning, {});
    Offer dressings = drawOffer(none, tuning, play);
    CHECK(dressings == Offer{Upgrade::field_dressing,
                             Upgrade::field_dressing,
                             Upgrade::field_dressing});
}

TEST_CASE("\"While your health is below 35%, the third card is always "
          "Field Dressing.\"") {
    Tuning tuning;
    Rng play(21, 2);
    World low = playingWorld(tuning);
    low.caver.health = 17.0f;
    for (int32_t i = 0; i < 500; ++i) {
        Offer offer = drawOffer(low, tuning, play);
        REQUIRE(offer[2] == Upgrade::field_dressing);
        REQUIRE(offer[0] != Upgrade::field_dressing);
        REQUIRE(offer[1] != Upgrade::field_dressing);
        REQUIRE(offer[0] != offer[1]);
    }
    World fine = playingWorld(tuning);
    fine.caver.health = 18.0f;
    for (int32_t i = 0; i < 500; ++i) {
        REQUIRE_FALSE(holds(drawOffer(fine, tuning, play),
                            Upgrade::field_dressing));
    }
    // It's 35% of the most health, which Stout Heart raises.
    World stout = playingWorld(tuning);
    levelOf(stout, Upgrade::stout_heart) = 2;
    stout.caver.maxHealth = 70.0f;
    stout.caver.health = 24.0f;
    CHECK(drawOffer(stout, tuning, play)[2] == Upgrade::field_dressing);
    stout.caver.health = 25.0f;
    CHECK_FALSE(holds(drawOffer(stout, tuning, play),
                      Upgrade::field_dressing));
}

TEST_CASE("\"One marked 3 comes up three times as often as one marked "
          "1.\"") {
    Tuning tuning;
    World world = playingWorld(tuning);
    Rng play(21, 2);
    std::array<int32_t, kUpgradeCount> first{};
    std::array<int32_t, kUpgradeCount> anywhere{};
    for (int32_t i = 0; i < 40000; ++i) {
        Offer offer = drawOffer(world, tuning, play);
        ++first[static_cast<size_t>(offer[0])];
        for (Upgrade upgrade : offer) {
            ++anywhere[static_cast<size_t>(upgrade)];
        }
    }
    // Returns how many times an upgrade was counted, as a fraction.
    auto count = [](const std::array<int32_t, kUpgradeCount>& counts,
                    Upgrade upgrade) {
        return static_cast<double>(counts[static_cast<size_t>(upgrade)]);
    };
    // The first card is drawn from them all, so it follows the weights
    // exactly: Quick Hands is marked 3, Wide Swing 2 and Backswing 1.
    double backswing = count(first, Upgrade::backswing);
    double quick = count(first, Upgrade::quick_hands) / backswing;
    double wide = count(first, Upgrade::wide_swing) / backswing;
    CHECK(quick > 2.6);
    CHECK(quick < 3.4);
    CHECK(wide > 1.7);
    CHECK(wide < 2.3);
    // The later cards are drawn from what's left, so across a whole offer
    // the gap narrows a little, but stays wide.
    CHECK(count(anywhere, Upgrade::quick_hands) >
          2.4 * count(anywhere, Upgrade::backswing));
}

TEST_CASE("Taking a card raises its upgrade a level, and \"When the run "
          "goes on, nothing can hurt you for 0.5 seconds.\"") {
    Tuning tuning;
    Rng play(21, 2);
    World world = offering(tuning, kOffer);
    takeCard(world, tuning, play, 1);
    CHECK(levelOf(world, Upgrade::bright_lamp) == 1);
    CHECK(levelOf(world, Upgrade::quick_hands) == 0);
    CHECK(world.level.owed == 0);
    CHECK_FALSE(world.level.offer.has_value());
    // "When the run goes on, nothing can hurt you for 0.5 seconds."
    CHECK(world.caver.safe == 60);

    // A longer safe time left from a bite isn't cut short.
    World bitten = offering(tuning, kOffer);
    bitten.caver.safe = 90;
    takeCard(bitten, tuning, play, 0);
    CHECK(bitten.caver.safe == 90);
}

TEST_CASE("\"Stout Heart: Your health can go 10 higher, and you heal 10 "
          "now.\"") {
    Tuning tuning;
    Rng play(21, 2);
    World world = offering(tuning, kOffer);
    world.caver.health = 30.0f;
    takeCard(world, tuning, play, 2);
    CHECK(levelOf(world, Upgrade::stout_heart) == 1);
    CHECK(world.caver.maxHealth == doctest::Approx(60.0f));
    CHECK(world.caver.health == doctest::Approx(40.0f));
}

TEST_CASE("\"Field Dressing: You heal 20 now\", never above the most") {
    Tuning tuning;
    Rng play(21, 2);
    const Offer dressing{Upgrade::heavy_pick, Upgrade::lodestone,
                         Upgrade::field_dressing};
    World low = offering(tuning, dressing);
    low.caver.health = 10.0f;
    takeCard(low, tuning, play, 2);
    CHECK(low.caver.health == doctest::Approx(30.0f));
    CHECK(levelOf(low, Upgrade::field_dressing) == 1);

    World high = offering(tuning, dressing);
    high.caver.health = 40.0f;
    takeCard(high, tuning, play, 2);
    CHECK(high.caver.health == doctest::Approx(50.0f));
}

TEST_CASE("\"If you went up more than one level at once, a new offer "
          "follows each choice.\"") {
    Tuning tuning;
    Rng play(21, 2);
    const Offer withBackswing{Upgrade::backswing, Upgrade::hot_wick,
                              Upgrade::lodestone};
    World world = offering(tuning, withBackswing, 2);
    takeCard(world, tuning, play, 0);
    CHECK(levelOf(world, Upgrade::backswing) == 1);
    CHECK(world.level.owed == 1);
    REQUIRE(world.level.offer.has_value());
    // The new offer is drawn now, so Backswing, at its most, isn't in it.
    CHECK_FALSE(holds(*world.level.offer, Upgrade::backswing));
    // The run isn't going on yet, so no safe time has begun.
    CHECK(world.caver.safe == 0);
    takeCard(world, tuning, play, 1);
    CHECK(world.level.owed == 0);
    CHECK_FALSE(world.level.offer.has_value());
    CHECK(world.caver.safe == 60);
}

TEST_CASE("The offer after a Field Dressing looks at the health it "
          "healed") {
    Tuning tuning;
    Rng play(21, 2);
    World world = offering(tuning,
                           Offer{Upgrade::heavy_pick, Upgrade::lodestone,
                                 Upgrade::field_dressing},
                           2);
    world.caver.health = 10.0f;
    takeCard(world, tuning, play, 2);
    // At 30 of 50, the caver is no longer below 35%.
    REQUIRE(world.level.offer.has_value());
    CHECK_FALSE(holds(*world.level.offer, Upgrade::field_dressing));
}

TEST_CASE("A card that isn't there takes nothing") {
    Tuning tuning;
    Rng play(21, 2);
    World world = offering(tuning, kOffer);
    for (int32_t place : {-1, 3, 99}) {
        takeCard(world, tuning, play, place);
    }
    CHECK(world.level.owed == 1);
    CHECK(world.level.offer == kOffer);
    for (int32_t taken : world.upgrades) {
        CHECK(taken == 0);
    }
    // With no offer waiting, nothing changes either.
    World waiting = playingWorld(tuning);
    takeCard(waiting, tuning, play, 0);
    CHECK(waiting.caver.safe == 0);
    for (int32_t taken : waiting.upgrades) {
        CHECK(taken == 0);
    }
}

TEST_CASE("\"Hot Wick: Creatures in the heart of the light lose 5 health a "
          "second\"") {
    Tuning tuning;
    Rng play(21, 2);
    World world = playingWorld(tuning);
    levelOf(world, Upgrade::hot_wick) = 1;
    // With the light reaching 150, its heart reaches 75.
    int32_t inside = addCrawler(world, tuning, Vec2{70.0f, 0.0f}).id;
    int32_t outside = addCrawler(world, tuning, Vec2{0.0f, 80.0f}).id;
    std::vector<Event> events;
    for (int32_t step = 0; step < kStepsPerSecond; ++step) {
        burnCrawlers(world, tuning, play, events);
    }
    CHECK(healthOf(world, inside) ==
          doctest::Approx(4.0f).epsilon(0.01));
    CHECK(healthOf(world, outside) == 9.0f);
    REQUIRE(events.size() == static_cast<size_t>(kStepsPerSecond));
    CHECK(events[0].kind == EventKind::CreatureHurt);
    CHECK(events[0].by == HurtBy::HotWick);
    CHECK(events[0].id == inside);

    // At level 4, 20 a second, and a crawler that burns away dies.
    World hot = playingWorld(tuning);
    levelOf(hot, Upgrade::hot_wick) = 4;
    addCrawler(hot, tuning, Vec2{-30.0f, 0.0f}).health = 0.1f;
    events.clear();
    burnCrawlers(hot, tuning, play, events);
    CHECK(kindsOf(events) == "CreatureHurt CreatureKilled");
    REQUIRE(events.size() == 2u);
    CHECK(events[0].amount == doctest::Approx(20.0f / kStepsPerSecond));
    CHECK(events[1].by == HurtBy::HotWick);
    CHECK(hot.crawlers.empty());
    CHECK(hot.sparks.size() == 1u);
    CHECK(hot.tally.paleCrawlers == 1);

    // Without it, nothing burns.
    World cold = playingWorld(tuning);
    addCrawler(cold, tuning, Vec2{-30.0f, 0.0f});
    events.clear();
    burnCrawlers(cold, tuning, play, events);
    CHECK(events.empty());
}

TEST_CASE("\"Second Wind: You heal 1 health every 4 seconds\" for each "
          "level") {
    Tuning tuning;
    for (int32_t level : {1, 3}) {
        CAPTURE(level);
        World world = playingWorld(tuning);
        levelOf(world, Upgrade::second_wind) = level;
        world.caver.health = 30.0f;
        for (int32_t step = 0; step < 2 * kStepsPerSecond; ++step) {
            healCaver(world, tuning);
        }
        // It heals a little each step, not in a lump every 4 seconds.
        float half = 30.0f + 0.5f * static_cast<float>(level);
        CHECK(world.caver.health == doctest::Approx(half).epsilon(0.001));
        for (int32_t step = 0; step < 2 * kStepsPerSecond; ++step) {
            healCaver(world, tuning);
        }
        float whole = 30.0f + static_cast<float>(level);
        CHECK(world.caver.health == doctest::Approx(whole).epsilon(0.001));
    }
    World full = playingWorld(tuning);
    levelOf(full, Upgrade::second_wind) = 3;
    full.caver.health = 49.9f;
    for (int32_t step = 0; step < 4 * kStepsPerSecond; ++step) {
        healCaver(full, tuning);
    }
    CHECK(full.caver.health == 50.0f);
}
