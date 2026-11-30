// Chapter 11's tests of the new effects, Heal and AddCard, and of conditions
// on effects: when each holds, and that it's checked once, as its effect
// starts. ApplyStatus is in Chapter11StatusTests.cpp
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, events and piles
#include "doctest/doctest.h"
#include "Chapter11Helpers.h"

using namespace rules;
using Texts = std::vector<std::string>;

// Ends the turn, and gives back the events up to the next turn's start
static std::vector<Event> endOfTurn(Fight& fight)
{
    return splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
        .first;
}

TEST_CASE("Heal gives health, but never more than the most")
{
    // From 40 of 50, two Bandages heal 5 each, and the third nothing, so it
    // makes no Healed event
    const Catalog catalog = chapter11Catalog();
    FightSetup setup =
        setupWith({"bandage", "bandage", "bandage", "brace", "brace"},
                  {"dummy"});
    setup.health = 40;
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played bandage#0", "Healed 5", "Discarded bandage#0"});
    CHECK(amountsOf(choose(fight, Choice::play(0, NO_TARGET)),
                    EventKind::Healed) == std::vector<int>{5});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played bandage#2", "Discarded bandage#2"});
    CHECK(fight.state().health == 50);
    checkEventsAddUp(fight, setup);

    // From 47, it heals 3
    setup.health = 47;
    Fight nearly(catalog, setup);
    CHECK(amountsOf(choose(nearly, Choice::play(0, NO_TARGET)),
                    EventKind::Healed) == std::vector<int>{3});
    CHECK(nearly.state().health == 50);
}

TEST_CASE("Heal can be aimed at an enemy, which heals up to its own most")
{
    // Mend Foe heals the chosen enemy 4: the dummy, at 15 of 20, goes to
    // 19, and then 20
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(
        {"pick_swing", "mend_foe", "mend_foe", "mend_foe", "brace"},
        {"dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const std::vector<EventKind> healed = {EventKind::Healed};
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), healed) ==
          Texts{"Healed @0 4"});
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), healed) ==
          Texts{"Healed @0 1"});
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), healed).empty());
    CHECK(fight.state().enemies[0].health == 20);
    checkEventsAddUp(fight, setup);

    // An enemy's move can heal it: the Leech drains 3, and heals 3
    Fight leech(catalog, setupWith(copies("pick_swing", 10), {"leech"}));
    REQUIRE(leech.apply(Choice::play(0, 0)));
    CHECK(eventTexts(endOfTurn(leech),
                     {EventKind::Damaged, EventKind::Healed}) ==
          Texts{"Damaged 3", "Healed @0 3"});
    CHECK(leech.state().enemies[0].health == 18);
}

TEST_CASE("AddCard makes new cards, numbered on from the deck's")
{
    // A deck of 6, so the cards added are numbered from 6: two Rocks for
    // the hand, then one for the discard pile, on top of it
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(
        {"gather_rocks", "scatter_rocks", "brace", "brace", "brace",
         "pick_swing"},
        {"dummy"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played gather_rocks#0", "CardAdded rock#6 hand",
                "CardAdded rock#7 hand", "Discarded gather_rocks#0"});
    CHECK(fight.state().hand ==
          std::vector<Card>{{"scatter_rocks", 1}, {"brace", 2}, {"brace", 3},
                            {"brace", 4}, {"rock", 6}, {"rock", 7}});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played scatter_rocks#1", "CardAdded rock#8 discard_pile",
                "Discarded scatter_rocks#1"});
    CHECK(fight.state().discardPile ==
          std::vector<Card>{{"gather_rocks", 0}, {"rock", 8},
                            {"scatter_rocks", 1}});

    // An added card plays like any other. A Rock is used up
    CHECK(eventTexts(choose(fight, Choice::play(3, 0))) ==
          Texts{"Played @0 rock#6", "Damaged @0 2", "UsedUp rock#6"});

    // and joins the deck for the rest of the fight, so the discard pile
    // brings its Rocks back. The next cards added go on from 9
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().hand ==
          std::vector<Card>{{"pick_swing", 5}, {"gather_rocks", 0},
                            {"rock", 8}, {"scatter_rocks", 1},
                            {"brace", 2}});
    CHECK(cardsOf(choose(fight, Choice::play(1, NO_TARGET)),
                  EventKind::CardAdded) ==
          std::vector<Card>{{"rock", 9}, {"rock", 10}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("An enemy's move can add a card to the hero's discard pile")
{
    // The Slime's Ooze adds a Muck on top of the discard pile, after the
    // hand the turn's end put there
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(copies("brace", 10), {"slime"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(endOfTurn(fight),
                     {EventKind::EnemyMoved, EventKind::CardAdded}) ==
          Texts{"EnemyMoved @0 0", "CardAdded muck#10 discard_pile"});
    CHECK(fight.state().discardPile.back() == Card{"muck", 10});
    CHECK(fight.state().discardPile.size() == 6);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Each condition holds at its own Light")
{
    // Lamp Test gains 1 Guard always, 2 in the Dark, 4 out of it, 8 with at
    // least 5 Light, 16 with at most 3, and 32 at exactly 3
    const Catalog catalog = chapter11Catalog();
    for (int light = 0; light <= MAX_LIGHT; ++light)
    {
        CAPTURE(light);
        FightSetup setup = setupWith({"lamp_test"}, {"dummy"});
        setup.light = light;
        Fight fight(catalog, setup);
        std::vector<int> expected = {1};
        if (light == 0)
        {
            expected.push_back(2);
        }
        if (light > 0)
        {
            expected.push_back(4);
        }
        if (light >= 5)
        {
            expected.push_back(8);
        }
        if (light <= 3)
        {
            expected.push_back(16);
        }
        if (light == 3)
        {
            expected.push_back(32);
        }
        CHECK(amountsOf(choose(fight, Choice::play(0, NO_TARGET)),
                        EventKind::GuardGained) == expected);
    }
}

TEST_CASE("An effect's condition is checked as it starts, after those before")
{
    // Dark Lunge puts the lamp out first, so its 9 damage in the Dark lands
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith({"dark_lunge", "brace"}, {"dummy"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Played @0 dark_lunge#0", "LightChanged -6", "Damaged @0 9",
                "Discarded dark_lunge#0"});

    // Blind Swing deals 5 out of the Dark, or 12 in it, never both
    for (const int light : {6, 0})
    {
        CAPTURE(light);
        FightSetup blind = setupWith({"blind_swing", "brace"}, {"dummy"});
        blind.light = light;
        Fight swing(catalog, blind);
        CHECK(amountsOf(choose(swing, Choice::play(0, 0)),
                        EventKind::Damaged) ==
              std::vector<int>{light == 0 ? 12 : 5});
    }
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A condition is checked once, for all of its effect's times")
{
    // In the Dark, Dark Flurry hits the Glowworm twice. The first hit hurts
    // it, which brings the Light up to 1, but the second still lands
    const Catalog catalog = chapter11Catalog();
    FightSetup setup = setupWith({"dark_flurry", "brace"}, {"glowworm"});
    setup.light = 0;
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Played @0 dark_flurry#0", "Damaged @0 4", "LightChanged 1",
                "Damaged @0 4", "LightChanged 1", "Discarded dark_flurry#0"});
    CHECK(fight.state().light == 2);
    CHECK(fight.state().enemies[0].health == 4);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("An effect whose condition doesn't hold does nothing at all")
{
    // Out of the Dark, Dark Throw makes no event, and picks no enemy, so it
    // draws no random number. In the Dark, it draws one
    const Catalog catalog = chapter11Catalog();
    for (const int light : {6, 0})
    {
        CAPTURE(light);
        FightSetup setup = setupWith({"dark_throw", "brace"},
                                     {"dummy", "dummy", "dummy"});
        setup.light = light;
        Fight fight(catalog, setup);
        const std::vector<Event> events =
            choose(fight, Choice::play(0, NO_TARGET));
        CHECK(eventsOf(events, EventKind::Damaged).size() ==
              (light == 0 ? 1u : 0u));
        CHECK(fight.state().fightStream.used() == (light == 0 ? 1u : 0u));
    }
}

TEST_CASE("An enemy's move has conditions too")
{
    // The Eel's Lunge deals 4 out of the Dark, and 9 in it, and 2 more for
    // the Dark itself
    const Catalog catalog = chapter11Catalog();
    for (const int light : {6, 1, 0})
    {
        CAPTURE(light);
        FightSetup setup = setupWith({}, {"eel"});
        setup.light = light;
        Fight fight(catalog, setup);
        CHECK(amountsOf(endOfTurn(fight), EventKind::Damaged) ==
              std::vector<int>{light == 0 ? 11 : 4});
    }
}
