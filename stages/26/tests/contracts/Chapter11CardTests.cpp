// Chapter 11's tests of the cards that don't go on the discard pile, or
// don't go there as the turn ends: used-up cards, Kept cards, and Gear,
// which stays in play
#include <cstddef>   // std::size_t, for counting choices
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, events and piles
#include "doctest/doctest.h"
#include "Chapter11Helpers.h"

using namespace rules;
using Texts = std::vector<std::string>;

// Ends the turn, and gives back the events from the next turn's start
static std::vector<Event> nextTurn(Fight& fight)
{
    return splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
        .second;
}

// A deck of these cards, and then this many Braces
static std::vector<std::string> thenBraces(std::vector<std::string> deck,
                                           int braces)
{
    for (const std::string& id : copies("brace", braces))
    {
        deck.push_back(id);
    }
    return deck;
}

TEST_CASE("A used-up card goes on the used-up pile, and never comes back")
{
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(thenBraces({"lamp_oil"}, 6),
                                       {"dummy"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played lamp_oil#0", "StaminaChanged -1", "LightChanged 3",
                "UsedUp lamp_oil#0"});
    CHECK(fight.state().usedUpPile == std::vector<Card>{{"lamp_oil", 0}});
    CHECK(fight.state().discardPile.empty());
    CHECK(fight.view().usedUpPile == fight.state().usedUpPile);

    // The discard pile refills the draw pile without it, turn after turn
    for (int turn = 2; turn <= 5; ++turn)
    {
        CAPTURE(turn);
        const std::vector<Event> next = nextTurn(fight);
        for (const Card& card : cardsOf(next, EventKind::Drew))
        {
            CHECK(card.id == "brace");
        }
    }
    CHECK(fight.state().usedUpPile == std::vector<Card>{{"lamp_oil", 0}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Flare lights the lamp and exposes every enemy, once")
{
    // It sets the Light to 10, and every enemy gains 1 Exposed, so a Pick
    // Swing deals 7 until the enemies' turn ends
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWith(thenBraces({"flare", "pick_swing"}, 8), {"dummy", "dummy"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played flare#0", "StaminaChanged -1", "LightChanged 4",
                "StatusChanged @0 exposed 1", "StatusChanged @1 exposed 1",
                "UsedUp flare#0"});
    CHECK(amountsOf(choose(fight, Choice::play(0, 1)), EventKind::Damaged) ==
          std::vector<int>{7});
    CHECK(statusChanges(choose(fight, Choice::endTurn())) ==
          std::vector<StatusChange>{{0, Status::Exposed, -1},
                                    {1, Status::Exposed, -1}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A Kept card stays in the hand as the turn ends")
{
    // Chalk the Wall stays, in its place at the front, and the next turn
    // draws 5 more after it
    const Catalog catalog = chapter11Catalog();
    std::vector<std::string> deck = thenBraces({"chalk_the_wall"}, 4);
    for (const std::string& id : copies("pick_swing", 5))
    {
        deck.push_back(id);
    }
    const FightSetup setup = setupWith(deck, {"dummy"});
    Fight fight(catalog, setup);
    const std::vector<Event> ending =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .first;
    CHECK(cardsOf(ending, EventKind::Discarded) ==
          std::vector<Card>{{"brace", 1}, {"brace", 2}, {"brace", 3},
                            {"brace", 4}});
    CHECK(fight.state().hand ==
          std::vector<Card>{{"chalk_the_wall", 0}, {"pick_swing", 5},
                            {"pick_swing", 6}, {"pick_swing", 7},
                            {"pick_swing", 8}, {"pick_swing", 9}});

    // Played, it goes on the discard pile, like any other card
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played chalk_the_wall#0", "GuardGained 2",
                "Discarded chalk_the_wall#0"});
    checkEventsAddUp(fight, setup);

    // A card Kept and used up waits in the hand, and then is used up
    Fight keepsake(catalog,
                   setupWith(thenBraces({"keepsake"}, 9), {"dummy"}));
    REQUIRE(keepsake.apply(Choice::endTurn()));
    REQUIRE(keepsake.state().hand.size() == 6);
    CHECK(keepsake.state().hand[0] == Card{"keepsake", 0});
    CHECK(eventTexts(choose(keepsake, Choice::play(0, NO_TARGET))) ==
          Texts{"Played keepsake#0", "LightChanged 1", "UsedUp keepsake#0"});
}

TEST_CASE("Gear goes in play, and acts from the start of the next turn")
{
    // Belay Rig costs 2, and gives 3 Guard as each of the hero's turns
    // starts, once it's in play. It's played after this turn has started,
    // so its first Guard comes on the next
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(thenBraces({"belay_rig"}, 14),
                                       {"pale_crawler"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played belay_rig#0", "StaminaChanged -2",
                "PutInPlay belay_rig#0"});
    CHECK(fight.state().inPlay == std::vector<Card>{{"belay_rig", 0}});
    CHECK(fight.view().inPlay == fight.state().inPlay);
    CHECK(fight.state().guard == 0);

    // Its Guard comes once the turn's cards are drawn, after the Guard the
    // turn's start took away
    std::vector<std::string> start = {"TurnStarted 2", "LightChanged -1",
                                      "StaminaChanged 3"};
    for (int drawn = 5; drawn < 10; ++drawn)
    {
        start.push_back("Drew brace#" + std::to_string(drawn));
    }
    start.push_back("GuardGained 3");
    CHECK(eventTexts(nextTurn(fight)) == start);

    // It takes 3 of the Crawler's next Bite, and comes again
    CHECK(eventTexts(choose(fight, Choice::endTurn()),
                     {EventKind::Damaged, EventKind::GuardLost,
                      EventKind::GuardGained}) ==
          Texts{"Damaged 3 blocked 3", "GuardGained 3"});
    CHECK(fight.state().inPlay == std::vector<Card>{{"belay_rig", 0}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Each piece of Gear in play acts, in the order it was put there")
{
    // Second Wind pays for a second Belay Rig, and Pitons gives 2 Guard as
    // it's played, and 2 more as each turn starts. Stance's 2 Footing
    // counts for all of them
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(
        thenBraces({"belay_rig", "second_wind", "pitons", "belay_rig",
                    "stance"},
                   10),
        {"dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played pitons#2", "StaminaChanged -1", "GuardGained 2",
                "PutInPlay pitons#2"});
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().inPlay ==
          std::vector<Card>{{"belay_rig", 0}, {"pitons", 2},
                            {"belay_rig", 3}});
    CHECK(eventTexts(nextTurn(fight), {EventKind::GuardGained}) ==
          Texts{"GuardGained 5", "GuardGained 4", "GuardGained 5"});
    CHECK(fight.state().guard == 14);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Gear isn't in play during its own play, so it doesn't see it")
{
    // Tally gains 1 Guard whenever a card is played, once it's in play
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWith(thenBraces({"tally"}, 4), {"dummy"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played tally#0", "PutInPlay tally#0"});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played brace#1", "StaminaChanged -1", "GuardGained 4",
                "GuardGained 1", "Discarded brace#1"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The events add up with cards used up, Kept, added and in play")
{
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(
        {"chalk_the_wall", "gather_rocks", "belay_rig", "lamp_oil", "brace",
         "pick_swing", "scatter_rocks", "brace", "pick_swing", "brace",
         "pick_swing", "brace"},
        {"pale_crawler", "dummy"});
    Fight fight(catalog, setup);
    const std::vector<Choice> choices = {
        Choice::play(1, NO_TARGET),   // Gather Rocks: two Rocks
        Choice::play(1, NO_TARGET),   // Belay Rig, in play
        Choice::play(1, NO_TARGET),   // Lamp Oil, used up
        Choice::play(2, 0),           // a Rock at the Crawler, used up
        Choice::endTurn(),            // Chalk the Wall is Kept
        Choice::play(0, NO_TARGET),   // Chalk the Wall
        Choice::play(0, 0),           // Pick Swing
        Choice::play(0, NO_TARGET),   // Scatter Rocks: a Rock discarded
        Choice::endTurn(),
        Choice::endTurn()};
    for (std::size_t i = 0; i < choices.size(); ++i)
    {
        CAPTURE(i);
        REQUIRE(fight.apply(choices[i]));
        checkEventsAddUp(fight, setup);
    }
    CHECK(fight.state().inPlay == std::vector<Card>{{"belay_rig", 2}});
    CHECK(idsOf(fight.state().usedUpPile) ==
          std::vector<std::string>{"lamp_oil", "rock"});
}
