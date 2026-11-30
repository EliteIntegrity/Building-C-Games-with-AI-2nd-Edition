// Chapter 7's tests of the lamp and the View: the Light burning down, the
// Bright, the Dim and the Dark, and what the player can see in each. The
// Dark's extra damage arrives in Chapter 11, so no test here counts the
// damage an enemy deals in the Dark
#include <cstddef>   // std::size_t, for counting
#include <optional>  // std::nullopt, for what an intention leaves out
#include <string>    // std::string, for ids and describe()
#include <vector>    // std::vector, for decks, piles and events
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

TEST_CASE("The lamp's numbers are the design's")
{
    CHECK(MAX_LIGHT == 10);
    CHECK(BRIGHT_LIGHT == 4);
    CHECK(FightSetup{}.light == 6);
    CHECK(firstFight().light == 6);
}

TEST_CASE("The Light burns down by 1 as each turn after the first starts")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith({}, {"dummy"}));
    CHECK(fight.state().light == 6);
    CHECK(fight.visibility() == Visibility::Bright);
    CHECK(lastEvent(fight, EventKind::LightChanged) == nullptr);

    // With no help, the fight goes Dim on turn 4 and Dark on turn 7, and
    // the Light stays at 0 after that
    const std::vector<int> lights = {5, 4, 3, 2, 1, 0, 0};
    const std::vector<Visibility> seen = {
        Visibility::Bright, Visibility::Bright, Visibility::Dim,
        Visibility::Dim,    Visibility::Dim,    Visibility::Dark,
        Visibility::Dark};
    for (std::size_t i = 0; i < lights.size(); ++i)
    {
        CAPTURE(i);
        const std::vector<Event> events = choose(fight, Choice::endTurn());
        CHECK(fight.state().turn == static_cast<int>(i) + 2);
        CHECK(fight.state().light == lights[i]);
        CHECK(fight.visibility() == seen[i]);
        CHECK(amountsOf(events, EventKind::LightChanged) ==
              (i < 6 ? std::vector<int>{-1} : std::vector<int>{}));
    }
}

TEST_CASE("Visibility goes by the Light: Bright from 4, Dim to 1, Dark at 0")
{
    const Catalog catalog = testCatalog();
    const std::vector<Visibility> seen = {
        Visibility::Dark,   Visibility::Dim,    Visibility::Dim,
        Visibility::Dim,    Visibility::Bright, Visibility::Bright,
        Visibility::Bright, Visibility::Bright, Visibility::Bright,
        Visibility::Bright, Visibility::Bright};
    for (int light = 0; light <= 10; ++light)
    {
        CAPTURE(light);
        FightSetup setup = setupWith({}, {"dummy"});
        setup.light = light;
        CHECK(checkSetup(catalog, setup).empty());
        Fight fight(catalog, setup);
        const Visibility expected = seen[static_cast<std::size_t>(light)];
        CHECK(fight.state().light == light);
        CHECK(fight.visibility() == expected);
        CHECK(fight.view().light == light);
        CHECK(fight.view().visibility == expected);
    }

    // A setup can't start the Light outside 0 to 10
    FightSetup below = setupWith({}, {"dummy"});
    below.light = -1;
    CHECK_FALSE(checkSetup(catalog, below).empty());
    FightSetup above = setupWith({}, {"dummy"});
    above.light = 11;
    CHECK_FALSE(checkSetup(catalog, above).empty());
}

TEST_CASE("In the Bright, an intention shows its kind and its number")
{
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith({}, {"pale_crawler"});
    setup.light = 10;
    Fight fight(catalog, setup);
    const Intention bite = fight.seenIntention(0);
    CHECK(bite.kind == MoveKind::Attack);
    CHECK(bite.amount == 6);
    CHECK(fight.view().enemies[0].intention == bite);

    // Two turns on, at Light 8, the Crawler is about to hunker
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::endTurn()));
    const Intention hunker = fight.seenIntention(0);
    CHECK(hunker.kind == MoveKind::Guard);
    CHECK(hunker.amount == 8);
    CHECK(fight.view().enemies[0].intention == hunker);
}

TEST_CASE("In the Dim, an intention shows only its kind")
{
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith({}, {"pale_crawler"});
    setup.light = 3;
    Fight fight(catalog, setup);
    CHECK(fight.seenIntention(0) == Intention{MoveKind::Attack, std::nullopt});

    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().light == 1);
    CHECK(fight.seenIntention(0) == Intention{MoveKind::Guard, std::nullopt});
    CHECK(fight.view().enemies[0].intention ==
          Intention{MoveKind::Guard, std::nullopt});
}

TEST_CASE("In the Dark, nothing of a move shows, so a Bite looks like a Hunker")
{
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith({}, {"pale_crawler"});
    setup.light = 0;
    Fight fight(catalog, setup);
    const Intention bite = fight.seenIntention(0);
    CHECK_FALSE(bite.kind.has_value());
    CHECK_FALSE(bite.amount.has_value());

    // From Chapter 12, the Dark still shows that the Crawler will move,
    // since the player can see that it's alive
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().enemies[0].patternPlace == 2);   // Hunker is next
    CHECK(fight.seenIntention(0) == bite);
    CHECK(fight.view().enemies[0].intention == Intention{.acts = true});
}

TEST_CASE("An Attack shows its damage, and a Trick shows no number")
{
    // The moth's Dive takes 1 Light before it bites for 4, so its number is
    // its Damage's, 4. Its Dust is a Trick
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith({}, {"moth"});
    setup.light = 10;
    Fight fight(catalog, setup);
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 4, .move = "dive"});

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.visibility() == Visibility::Bright);
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Trick, .move = "dust"});
}

TEST_CASE("Nothing shows for an enemy that's dead or never moves")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 5), {"moth", "dummy"}));
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 4, .move = "dive"});
    CHECK(fight.seenIntention(1) == Intention{});   // the dummy never moves

    // Two swings kill the moth, which shows nothing then
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.state().enemies[0].health == 0);
    CHECK(fight.seenIntention(0) == Intention{});
    CHECK(fight.view().enemies[0].intention == Intention{});

    // and there's nothing to see where there's no enemy
    CHECK(fight.seenIntention(-1) == Intention{});
    CHECK(fight.seenIntention(2) == Intention{});
}

TEST_CASE("Trim the Wick can bring the Bright back")
{
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith({"trim_the_wick", "brace", "brace", "brace",
                                  "brace", "brace"},
                                 {"pale_crawler"});
    setup.light = 3;
    Fight fight(catalog, setup);
    CHECK(fight.visibility() == Visibility::Dim);
    CHECK(fight.seenIntention(0) == Intention{MoveKind::Attack, std::nullopt});

    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().light == 4);
    CHECK(fight.visibility() == Visibility::Bright);
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 6, .move = "bite"});
}

TEST_CASE("The View shows what the player can see, the draw pile sorted")
{
    const Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));   // a Brace
    const FightState& state = fight.state();
    const FightView view = fight.view();
    CHECK(view.health == 50);
    CHECK(view.maxHealth == 50);
    CHECK(view.guard == 4);
    CHECK(view.stamina == 2);
    CHECK(view.light == 6);
    CHECK(view.visibility == Visibility::Bright);
    CHECK(view.turn == 1);
    CHECK_FALSE(view.over);
    CHECK_FALSE(view.won);
    CHECK(view.hand == state.hand);
    CHECK(view.discardPile == std::vector<Card>{{"brace", 5}});

    // The draw pile's cards are all there, but sorted by number, so its
    // order stays a secret
    CHECK(state.drawPile ==
          std::vector<Card>{{"trim_the_wick", 8}, {"pick_swing", 3},
                            {"trim_the_wick", 9}, {"brace", 4},
                            {"pick_swing", 0}});
    CHECK(view.drawPile ==
          std::vector<Card>{{"pick_swing", 0}, {"pick_swing", 3},
                            {"brace", 4}, {"trim_the_wick", 8},
                            {"trim_the_wick", 9}});

    REQUIRE(view.enemies.size() == 1);
    const EnemyView& crawler = view.enemies[0];
    CHECK(crawler.id == "pale_crawler");
    CHECK(crawler.health == 24);
    CHECK(crawler.maxHealth == 24);
    CHECK(crawler.guard == 0);
    CHECK(crawler.intention ==
          Intention{.kind = MoveKind::Attack, .amount = 6, .move = "bite"});

    // The same fight, the same View
    Fight again(catalog, firstFight());
    REQUIRE(again.apply(Choice::play(0, NO_TARGET)));
    CHECK(again.view() == view);
}

TEST_CASE("describe() tells apart states that differ in Chapter 7's things")
{
    const Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());
    const FightState state = fight.state();
    const std::string text = state.describe();

    std::vector<FightState> changed(5, state);
    changed[0].light -= 1;
    changed[1].enemies[0].patternPlace += 1;
    changed[2].seed += 1;
    changed[3].shuffleStream.next();
    changed[4].fightStream.next();
    for (std::size_t i = 0; i < changed.size(); ++i)
    {
        CAPTURE(i);
        CHECK(changed[i].describe() != text);
    }
}
