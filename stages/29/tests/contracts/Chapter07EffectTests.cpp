// Chapter 7's tests of the new effects and targets: drawing, Stamina and
// the Light, and every enemy or a random one, with the made-up cards in
// testCatalog()
#include <cstddef>   // std::size_t, for counting
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks, piles and events
#include "doctest/doctest.h"
#include "rules/Rng.h"
#include "TestHelpers.h"

using namespace rules;

TEST_CASE("Draw draws its amount, refilling the draw pile when it's empty")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith({"rummage", "pick_swing", "brace",
                                        "pick_swing", "brace", "brace"},
                                       {"dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(1, 0)));   // Pick Swing 1 is discarded

    // Rummage draws Brace 5, the last in the draw pile, and then Pick Swing
    // 1, from the discard pile
    const std::vector<Event> events = choose(fight, Choice::play(0, NO_TARGET));
    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::Played, EventKind::Drew,
                                   EventKind::DrawPileRefilled,
                                   EventKind::Drew, EventKind::Discarded});
    CHECK(events[1].card == Card{"brace", 5});
    CHECK(events[2].amount == 1);
    CHECK(events[3].card == Card{"pick_swing", 1});
    CHECK(fight.state().hand ==
          std::vector<Card>{{"brace", 2}, {"pick_swing", 3}, {"brace", 4},
                            {"brace", 5}, {"pick_swing", 1}});
    CHECK(fight.state().drawPile.empty());
    CHECK(fight.state().discardPile == std::vector<Card>{{"rummage", 0}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("GainStamina gives Stamina that lasts until the turn ends")
{
    const Catalog catalog = testCatalog();
    std::vector<std::string> deck = {"second_wind", "heavy_hit", "heavy_hit"};
    for (const std::string& id : copies("brace", 7))
    {
        deck.push_back(id);
    }
    const FightSetup setup = setupWith(deck, {"dummy"});
    Fight fight(catalog, setup);

    const std::vector<Event> events = choose(fight, Choice::play(0, NO_TARGET));
    CHECK(kindsOf(events) ==
          std::vector<EventKind>{EventKind::Played, EventKind::StaminaChanged,
                                 EventKind::Discarded});
    CHECK(events[1].amount == 2);
    CHECK(fight.state().stamina == 5);

    // Enough for two Heavy Hits, with 1 left over
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().stamina == 1);
    CHECK(fight.state().enemies[0].health == 2);

    // The 1 left is lost as the turn ends, and the next turn has the usual 3
    const auto [ending, next] =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted);
    CHECK(amountsOf(ending, EventKind::StaminaChanged) == std::vector<int>{-1});
    CHECK(amountsOf(next, EventKind::StaminaChanged) == std::vector<int>{3});
    CHECK(fight.state().stamina == 3);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("ChangeLight and SetLight keep the Light from 0 to MAX_LIGHT")
{
    // From 6: Brighten gives 3, then only 1 at MAX_LIGHT's edge, then none;
    // Snuff takes 2, and Floodlight sets it to 10
    const Catalog catalog = testCatalog();
    const FightSetup rising = setupWith({"brighten", "brighten", "brighten",
                                         "snuff", "floodlight"},
                                        {"dummy"});
    Fight up(catalog, rising);
    const std::vector<std::vector<int>> upChanges = {{3}, {1}, {}, {-2}, {2}};
    const std::vector<int> upLights = {9, 10, 10, 8, 10};
    for (std::size_t i = 0; i < upChanges.size(); ++i)
    {
        CAPTURE(i);
        const std::vector<Event> events =
            choose(up, Choice::play(0, NO_TARGET));
        CHECK(amountsOf(events, EventKind::LightChanged) == upChanges[i]);
        CHECK(up.state().light == upLights[i]);
    }
    checkEventsAddUp(up, rising);

    // From 1: Snuff can take only 1, and then nothing; Blackout has nothing
    // to take; Floodlight gives 10, and Blackout takes all 10 again
    FightSetup falling = setupWith({"snuff", "snuff", "blackout",
                                    "floodlight", "blackout"},
                                   {"dummy"});
    falling.light = 1;
    Fight down(catalog, falling);
    const std::vector<std::vector<int>> downChanges = {
        {-1}, {}, {}, {10}, {-10}};
    const std::vector<int> downLights = {0, 0, 0, 10, 0};
    for (std::size_t i = 0; i < downChanges.size(); ++i)
    {
        CAPTURE(i);
        const std::vector<Event> events =
            choose(down, Choice::play(0, NO_TARGET));
        CHECK(amountsOf(events, EventKind::LightChanged) == downChanges[i]);
        CHECK(down.state().light == downLights[i]);
    }
    checkEventsAddUp(down, falling);
}

TEST_CASE("AllEnemies hits every living enemy, from left to right")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup =
        setupWith(copies("sweep", 5), {"husk", "dummy", "husk"});
    Fight fight(catalog, setup);

    // Sweep takes no target
    CHECK(refuses(fight, Choice::play(0, 1)));
    const std::vector<Event> first = choose(fight, Choice::play(0, NO_TARGET));
    REQUIRE(kindsOf(first) ==
            std::vector<EventKind>{EventKind::Played, EventKind::StaminaChanged,
                                   EventKind::Damaged, EventKind::Died,
                                   EventKind::Damaged, EventKind::Damaged,
                                   EventKind::Died, EventKind::Discarded});
    CHECK(first[0].who == HERO);
    CHECK(first[2].who == 0);
    CHECK(first[2].amount == 3);
    CHECK(first[4].who == 1);
    CHECK(first[4].amount == 4);
    CHECK(first[5].who == 2);
    CHECK(first[5].amount == 3);

    // The next one hits only the dummy, which is all that's left alive
    const std::vector<Event> second = choose(fight, Choice::play(0, NO_TARGET));
    CHECK(kindsOf(second) ==
          std::vector<EventKind>{EventKind::Played, EventKind::StaminaChanged,
                                 EventKind::Damaged, EventKind::Discarded});
    CHECK(second[2].who == 1);
    CHECK(fight.state().enemies[1].health == 12);
    checkEventsAddUp(fight, setup);

    // Killing every enemy at once wins the fight
    Fight both(catalog, setupWith(copies("sweep", 5), {"husk", "husk"}));
    const std::vector<Event> win = choose(both, Choice::play(0, NO_TARGET));
    CHECK(kindsOf(win) ==
          std::vector<EventKind>{EventKind::Played, EventKind::StaminaChanged,
                                 EventKind::Damaged, EventKind::Died,
                                 EventKind::Damaged, EventKind::Died,
                                 EventKind::Discarded, EventKind::FightWon});
    CHECK(both.state().won);
}

TEST_CASE("RandomEnemy picks a living enemy afresh for each hit")
{
    // Against three dummies, with seed 2, Wild Throw's two hits land on the
    // first dummy and then the third
    const Catalog catalog = testCatalog();
    FightSetup setup =
        setupWith(copies("wild_throw", 5), {"dummy", "dummy", "dummy"});
    setup.seed = 2;
    Fight fight(catalog, setup);
    CHECK(refuses(fight, Choice::play(0, 0)));
    const std::vector<Event> events = choose(fight, Choice::play(0, NO_TARGET));
    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::Played, EventKind::Damaged,
                                   EventKind::Damaged, EventKind::Discarded});
    CHECK(events[1].who == 0);
    CHECK(events[2].who == 2);
    CHECK(fight.state().fightStream.used() == 2);
    CHECK(fight.state().shuffleStream.used() == 0);

    // Those are the fight stream's picks, from 0 to 2 for three alive
    Rng picks(streamSeed(2, Stream::Fights));
    CHECK(picks.range(0, 2) == 0);
    CHECK(picks.range(0, 2) == 2);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("RandomEnemy counts only the living, and draws while one is left")
{
    // With seed 1, the first hit picks the third of three living, the husk
    // at place 2, and the second the first of the two left, the other husk
    const Catalog catalog = testCatalog();
    FightSetup setup =
        setupWith(copies("wild_throw", 5), {"husk", "dummy", "husk"});
    setup.seed = 1;
    Fight fight(catalog, setup);
    const std::vector<Event> first = choose(fight, Choice::play(0, NO_TARGET));
    REQUIRE(kindsOf(first) ==
            std::vector<EventKind>{EventKind::Played, EventKind::Damaged,
                                   EventKind::Died, EventKind::Damaged,
                                   EventKind::Died, EventKind::Discarded});
    CHECK(first[1].who == 2);
    CHECK(first[3].who == 0);
    Rng picks(streamSeed(1, Stream::Fights));
    CHECK(picks.range(0, 2) == 2);
    CHECK(picks.range(0, 1) == 0);

    // With only the dummy left, both hits land on it, but each still draws
    // a number
    const std::vector<Event> second = choose(fight, Choice::play(0, NO_TARGET));
    CHECK(amountsOf(second, EventKind::Damaged) == std::vector<int>{3, 3});
    CHECK(fight.state().enemies[1].health == 14);
    CHECK(fight.state().fightStream.used() == 4);
    checkEventsAddUp(fight, setup);

    // With none left, nothing is picked, and no number is drawn
    Fight one(catalog, setupWith(copies("wild_throw", 5), {"husk"}));
    const std::vector<Event> win = choose(one, Choice::play(0, NO_TARGET));
    CHECK(kindsOf(win) ==
          std::vector<EventKind>{EventKind::Played, EventKind::Damaged,
                                 EventKind::Died, EventKind::Discarded,
                                 EventKind::FightWon});
    CHECK(one.state().fightStream.used() == 1);
}
