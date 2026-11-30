// Tests of the bot's rules, a test or more for each, on screens built by
// hand: what it presses on each screen, the ways each walking rule goes,
// the keys a way is held as, and the card it takes, leaning or not.
#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "bot/bot.h"

namespace {

// Returns a screen of play with the caver in the middle of the chamber,
// at full health under a lamp of the run's start, with the pick's starting
// reach, and nothing else seen.
Sight playing() {
    Sight sight;
    sight.screen = Screen::Play;
    sight.caverSize = 6.0f;
    sight.health = 50;
    sight.mostHealth = 50;
    sight.light = 150.0f;
    sight.reach = 32.0f;
    return sight;
}

// Adds a creature to a screen, with an id by its place among them, so that
// screens built alike name the same creatures alike, and returns it.
Seen& add(Sight& sight, Shape shape, Vec2 at, Wings wings = Wings::Flying) {
    Seen seen;
    seen.id = static_cast<int32_t>(sight.creatures.size()) + 1;
    seen.shape = shape;
    seen.at = at;
    seen.size = shape == Shape::Bat ? 4.0f
                : shape == Shape::Elder ? 8.5f
                                        : 5.0f;
    seen.wings = wings;
    sight.creatures.push_back(seen);
    return sight.creatures.back();
}

// Returns a screen of the cards, with three upgrades on offer.
Sight cards(Card left, Card middle, Card right) {
    Sight sight = playing();
    sight.screen = Screen::Cards;
    sight.cards = {left, middle, right};
    return sight;
}

// Returns the level of one upgrade on a screen, to read or to set.
int32_t& taken(Sight& sight, Card card) {
    return sight.taken[static_cast<size_t>(card)];
}

} // namespace

TEST_CASE("The bot lights the lamp on the title, goes on from the pause "
          "screen, and presses nothing once the run has ended") {
    Sight sight;
    sight.screen = Screen::Title;
    CHECK(decide(sight).press == Command::Confirm);
    sight.screen = Screen::Paused;
    CHECK(decide(sight).press == Command::Confirm);
    sight.screen = Screen::End;
    CHECK(decide(sight) == Orders{});
    CHECK(decide(playing()) == Orders{});
}

TEST_CASE("The same screen always gives the same orders") {
    Sight sight = playing();
    add(sight, Shape::Pale, Vec2{30.0f, 12.0f});
    add(sight, Shape::Elder, Vec2{-60.0f, 25.0f});
    add(sight, Shape::Bat, Vec2{0.0f, -150.0f}, Wings::Hanging);
    sight.sparks.push_back({Vec2{80.0f, 80.0f}, false});
    const Orders first = decide(sight);
    for (int32_t i = 0; i < 10; ++i) {
        CHECK(decide(sight) == first);
    }
}

TEST_CASE("swarm: the bot follows what it's watching a tenth of a second "
          "late, 12 steps, as a person does") {
    CHECK(kSwarmSteps == 12);
    Sight east = playing();
    add(east, Shape::Pale, Vec2{30.0f, 0.0f});
    Sight west = playing();
    add(west, Shape::Pale, Vec2{-30.0f, 0.0f});
    REQUIRE(decide(east) != decide(west));
    Bot bot;
    // Until it has seen a tenth of a second of screens, it does nothing.
    for (int32_t i = 0; i < kSwarmSteps; ++i) {
        CHECK(bot.react(east) == Orders{});
    }
    // Then it acts on each screen that long after it came.
    for (int32_t i = 0; i < kSwarmSteps; ++i) {
        CHECK(bot.react(west) == decide(east));
    }
    CHECK(bot.react(west) == decide(west));
    // A bot given no time at all acts on each screen as it comes.
    Bot quick(Lean{}, 0, 0);
    CHECK(quick.react(east) == decide(east));
    CHECK(quick.react(west) == decide(west));
}

TEST_CASE("reaction: the bot meets a bat's tell a quarter of a second "
          "late, 30 steps, since a person is slow to a surprise") {
    CHECK(kReactionSteps == 30);
    Sight calm = playing();
    add(calm, Shape::Pale, Vec2{0.0f, 80.0f});
    Sight tell = calm;
    add(tell, Shape::Bat, Vec2{0.0f, -150.0f}, Wings::Hanging);
    REQUIRE(decide(tell) != decide(calm));
    Bot bot;
    for (int32_t i = 0; i < kReactionSteps; ++i) {
        bot.react(calm);
    }
    // The bot sees the crawler a tenth of a second late, but goes on as if
    // the bat weren't hanging still until a quarter of a second after it
    // began.
    for (int32_t i = 0; i < kReactionSteps; ++i) {
        CHECK(bot.react(tell) == decide(calm));
    }
    CHECK(bot.react(tell) == decide(tell));
}

TEST_CASE("reaction: the bot meets a bat's swoop a quarter of a second "
          "late too, but a bat that only flies it sees with the rest") {
    Sight calm = playing();
    Sight swoop = calm;
    Seen& bat = add(swoop, Shape::Bat, Vec2{0.0f, -40.0f}, Wings::Swooping);
    bat.way = Vec2{0.0f, 1.0f};
    REQUIRE(decide(swoop) != decide(calm));
    Bot bot;
    for (int32_t i = 0; i < kReactionSteps; ++i) {
        bot.react(calm);
    }
    for (int32_t i = 0; i < kReactionSteps; ++i) {
        CHECK(bot.react(swoop) == decide(calm));
    }
    CHECK(bot.react(swoop) == decide(swoop));
    // A fluttering bat close by is hunted a tenth of a second after it's
    // seen, as a crawler would be.
    Sight flutter = calm;
    add(flutter, Shape::Bat, Vec2{40.0f, 0.0f}, Wings::Fluttering);
    REQUIRE(decide(flutter) != decide(calm));
    Bot late;
    for (int32_t i = 0; i < kReactionSteps; ++i) {
        late.react(calm);
    }
    for (int32_t i = 0; i < kSwarmSteps; ++i) {
        CHECK(late.react(flutter) == decide(calm));
    }
    CHECK(late.react(flutter) == decide(flutter));
}

TEST_CASE("The keys go the nearest of their eight ways to a way, at full "
          "steer, or nowhere for no way") {
    CHECK(keysFor(Vec2{}) == Orders{});
    CHECK(keysFor(Vec2{1.0f, 0.3f}) == Orders{std::nullopt, 100, 0});
    CHECK(keysFor(Vec2{-1.0f, 0.5f}) == Orders{std::nullopt, -100, 100});
    CHECK(keysFor(Vec2{0.2f, -3.0f}) == Orders{std::nullopt, 0, -100});
    CHECK(keysFor(Vec2{-0.01f, -0.01f}) == Orders{std::nullopt, -100, -100});
}

TEST_CASE("dodge: the bot walks across the line of a bat that hangs still, "
          "the side the rest lean, or its left") {
    Sight sight = playing();
    add(sight, Shape::Bat, Vec2{0.0f, -150.0f}, Wings::Hanging);
    // The swoop will come straight down at the caver, so it walks across.
    CHECK(dodge(sight, Vec2{1.0f, 1.0f}) == Vec2{1.0f, 0.0f});
    CHECK(dodge(sight, Vec2{-1.0f, 0.0f}) == Vec2{-1.0f, 0.0f});
    CHECK(dodge(sight, Vec2{}) == Vec2{-1.0f, 0.0f});
    // Whatever else it would do, it doesn't walk along the swoop's line.
    add(sight, Shape::Pale, Vec2{0.0f, 20.0f});
    const Orders orders = decide(sight);
    CHECK(orders.across != 0);
}

TEST_CASE("dodge: the bot walks off the line of a swooping bat, on the side "
          "it's on, and lets one that will miss go by") {
    Sight sight = playing();
    Seen& bat = add(sight, Shape::Bat, Vec2{-100.0f, 4.0f}, Wings::Swooping);
    bat.way = Vec2{1.0f, 0.0f};
    // The bat passes 4 pixels below the caver's middle, so the bot goes up.
    CHECK(dodge(sight, Vec2{}) == Vec2{0.0f, -1.0f});
    CHECK(decide(sight).down == -100);
    // Once it's past, or its line is clear, there's nothing to dodge.
    sight.creatures[0].at = Vec2{40.0f, 4.0f};
    CHECK(dodge(sight, Vec2{}) == Vec2{});
    sight.creatures[0].at = Vec2{-100.0f, 30.0f};
    CHECK(dodge(sight, Vec2{}) == Vec2{});
    // A circling bat does no harm, so it's left alone.
    sight.creatures[0].wings = Wings::Flying;
    sight.creatures[0].at = Vec2{-100.0f, 0.0f};
    CHECK(dodge(sight, Vec2{}) == Vec2{});
}

TEST_CASE("keepClear: the bot walks away from the crawlers close by, the "
          "nearest the hardest, and not from bats") {
    Sight sight = playing();
    add(sight, Shape::Pale, Vec2{30.0f, 0.0f});
    const Vec2 away = keepClear(sight);
    CHECK(away.x < 0.0f);
    CHECK(away.y == 0.0f);
    add(sight, Shape::Pale, Vec2{0.0f, -90.0f});
    const Vec2 both = keepClear(sight);
    CHECK(both.y > 0.0f);
    CHECK(-both.x > both.y);
    Sight bats = playing();
    add(bats, Shape::Bat, Vec2{30.0f, 0.0f});
    add(bats, Shape::Pale, Vec2{200.0f, 0.0f});
    CHECK(keepClear(bats) == Vec2{});
}

TEST_CASE("hunt: while healthy and not crowded, the bot walks at the "
          "nearest crawler out of reach, or at a fluttering bat") {
    Sight sight = playing();
    add(sight, Shape::Pale, Vec2{0.0f, 80.0f});
    add(sight, Shape::Pale, Vec2{150.0f, 0.0f});
    CHECK(hunt(sight) == Vec2{0.0f, 1.0f});
    add(sight, Shape::Bat, Vec2{-60.0f, 0.0f}, Wings::Fluttering);
    CHECK(hunt(sight) == Vec2{-1.0f, 0.0f});
    // At half its health, or in a crowd, it doesn't hunt.
    Sight hurt = sight;
    hurt.health = 25;
    CHECK(hunt(hurt) == Vec2{});
    Sight crowded = sight;
    for (float x : {20.0f, 25.0f, 30.0f, 35.0f}) {
        add(crowded, Shape::Pale, Vec2{x, -30.0f});
    }
    CHECK(hunt(crowded) == Vec2{});
    // A crawler already within the pick's reach needs no walking at.
    Sight near = playing();
    add(near, Shape::Pale, Vec2{0.0f, 20.0f});
    CHECK(hunt(near) == Vec2{});
}

TEST_CASE("hunt: the bot reads the pick's reach from its arc, so a longer "
          "reach leaves a crawler farther off to the pick") {
    // A crawler whose edge is 27 pixels off: out of the starting reach of
    // 32 by more than the bot's room of 10, so it walks at it.
    Sight sight = playing();
    add(sight, Shape::Pale, Vec2{32.0f, 0.0f});
    CHECK(hunt(sight) == Vec2{1.0f, 0.0f});
    // With two levels of Long Haft, the arc reaches 41.6, so the same
    // crawler is within it, and the bot walks at the next one instead.
    Sight longer = sight;
    longer.reach = 41.6f;
    CHECK(hunt(longer) == Vec2{});
    add(longer, Shape::Pale, Vec2{0.0f, -120.0f});
    CHECK(hunt(longer) == Vec2{0.0f, -1.0f});
}

TEST_CASE("gather: with no crawler close, the bot walks to the nearest "
          "spark nearby") {
    Sight sight = playing();
    sight.sparks.push_back({Vec2{0.0f, 200.0f}, false});
    sight.sparks.push_back({Vec2{-100.0f, 0.0f}, true});
    sight.sparks.push_back({Vec2{0.0f, -300.0f}, false});
    const Vec2 way = gather(sight);
    CHECK(way.x < 0.0f);
    CHECK(way.y == 0.0f);
    CHECK(decide(sight) == Orders{std::nullopt, -100, 0});
    add(sight, Shape::Pale, Vec2{40.0f, 0.0f});
    CHECK(gather(sight) == Vec2{});
}

TEST_CASE("homeward: far from the middle of the chamber, the bot walks "
          "back toward it") {
    Sight sight = playing();
    sight.caver = Vec2{400.0f, 0.0f};
    CHECK(homeward(sight) == Vec2{});
    sight.caver = Vec2{0.0f, 700.0f};
    CHECK(homeward(sight).x == 0.0f);
    CHECK(homeward(sight).y < 0.0f);
    CHECK(decide(sight) == Orders{std::nullopt, 0, -100});
}

TEST_CASE("The bot takes a card with the card's own key") {
    Sight sight = cards(Card::heavy_pick, Card::lodestone, Card::hot_wick);
    taken(sight, Card::heavy_pick) = 1;
    taken(sight, Card::lodestone) = 1;
    CHECK(decide(sight).press == Command::Card3);
}

TEST_CASE("fewest: the bot takes the upgrade it has the fewest levels of, "
          "the leftmost of any that tie") {
    Sight sight = cards(Card::quick_hands, Card::bright_lamp, Card::backswing);
    CHECK(chooseCard(sight) == 0);
    taken(sight, Card::quick_hands) = 2;
    CHECK(chooseCard(sight) == 1);
    taken(sight, Card::bright_lamp) = 3;
    taken(sight, Card::backswing) = 1;
    CHECK(chooseCard(sight) == 2);
}

TEST_CASE("mend: at half its health or less, the bot takes Field Dressing, "
          "or else Stout Heart") {
    Sight sight = cards(Card::stout_heart, Card::heavy_pick,
                        Card::field_dressing);
    taken(sight, Card::stout_heart) = 1;
    taken(sight, Card::field_dressing) = 2;
    CHECK(chooseCard(sight) == 1);
    sight.health = 25;
    CHECK(chooseCard(sight) == 2);
    sight.cards[2] = Card::lodestone;
    CHECK(chooseCard(sight) == 0);
}

TEST_CASE("lean: the bot takes the upgrade it leans toward whenever it's "
          "offered, and never one it leans from") {
    Sight sight = cards(Card::wide_swing, Card::quick_hands,
                        Card::field_dressing);
    sight.health = 10;
    taken(sight, Card::quick_hands) = 4;
    const Lean toward{Lean::Way::Take, Card::quick_hands};
    CHECK(chooseCard(sight, toward) == 1);
    const Lean from{Lean::Way::Shun, Card::field_dressing};
    CHECK(chooseCard(sight, from) == 0);
    sight.health = 50;
    const Lean fromWide{Lean::Way::Shun, Card::wide_swing};
    CHECK(chooseCard(sight, fromWide) == 2);
    // A lean toward an upgrade that isn't offered changes nothing.
    const Lean elsewhere{Lean::Way::Take, Card::lodestone};
    CHECK(chooseCard(sight, elsewhere) == chooseCard(sight));
}

TEST_CASE("reaction: the bot sees each bat once, and where its two delays "
          "disagree, as it is in the newer, so a bat seen fluttering away "
          "isn't dodged as it swooped") {
    // A bat close enough to hunt, swooping a quarter of a second ago and
    // fluttering, spent, a tenth of a second ago.
    Sight swoop = playing();
    Seen& swooping =
        add(swoop, Shape::Bat, Vec2{0.0f, -40.0f}, Wings::Swooping);
    swooping.id = 7;
    swooping.way = Vec2{0.0f, 1.0f};
    Sight spent = playing();
    add(spent, Shape::Bat, Vec2{6.0f, 12.0f}, Wings::Fluttering).id = 7;
    const Sight met = metLate(spent, &swoop);
    REQUIRE(met.creatures.size() == 1);
    CHECK(met.creatures[0].wings == Wings::Fluttering);
    CHECK(decide(met) == decide(spent));
    REQUIRE(decide(spent) != decide(swoop));

    // Followed from its tell through its swoop to fluttering, the bot meets
    // the tell and the swoop a quarter of a second late, and the flutter a
    // tenth, and never sees the bat twice.
    std::vector<Sight> screens;
    Sight flying = playing();
    add(flying, Shape::Bat, Vec2{0.0f, -60.0f}).id = 7;
    for (int32_t i = 0; i < 40; ++i) {
        screens.push_back(flying);
    }
    for (int32_t i = 0; i < 72; ++i) {
        Sight tell = playing();
        Seen& bat =
            add(tell, Shape::Bat, Vec2{0.0f, -60.0f}, Wings::Hanging);
        bat.id = 7;
        bat.ring = 1.0f - static_cast<float>(i) / 72.0f;
        screens.push_back(tell);
    }
    for (int32_t i = 0; i < 40; ++i) {
        Sight now = playing();
        Seen& bat = add(now, Shape::Bat,
                        Vec2{0.0f, -60.0f + 1.5f * static_cast<float>(i)},
                        Wings::Swooping);
        bat.id = 7;
        bat.way = Vec2{0.0f, 1.0f};
        screens.push_back(now);
    }
    for (int32_t i = 0; i < 60; ++i) {
        Sight now = playing();
        add(now, Shape::Bat, Vec2{3.0f, 0.1f * static_cast<float>(i)},
            Wings::Fluttering)
            .id = 7;
        screens.push_back(now);
    }
    Bot bot;
    const auto swarm = static_cast<size_t>(kSwarmSteps);
    const auto reaction = static_cast<size_t>(kReactionSteps);
    for (size_t t = 0; t < screens.size(); ++t) {
        const Orders orders = bot.react(screens[t]);
        if (t < reaction) {
            continue;
        }
        const Sight both =
            metLate(screens[t - swarm], &screens[t - reaction]);
        CAPTURE(t);
        CHECK(both.creatures.size() == 1);
        CHECK(orders == decide(both));
    }
}
