// Chapter 6's tests across turns: Stamina and Guard from one turn to the
// next, the hand and the piles, the draw pile running dry, and the events of
// a whole fight
#include <cstddef>   // std::size_t, for counting
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks, piles and events
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

TEST_CASE("Unspent Stamina is lost as the turn ends, and each turn has 3")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10), {"dummy"}));

    // 2 are left when the turn ends: they're lost, and the next turn has 3
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const auto [firstEnd, secondTurn] =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted);
    CHECK(amountsOf(firstEnd, EventKind::StaminaChanged) ==
          std::vector<int>{-2});
    CHECK(amountsOf(secondTurn, EventKind::StaminaChanged) ==
          std::vector<int>{3});
    CHECK(fight.state().stamina == 3);

    // With none left, there's nothing to lose
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const auto [secondEnd, thirdTurn] =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted);
    CHECK(amountsOf(secondEnd, EventKind::StaminaChanged).empty());
    CHECK(amountsOf(thirdTurn, EventKind::StaminaChanged) ==
          std::vector<int>{3});
    CHECK(fight.state().stamina == 3);
}

TEST_CASE("Ending the turn discards the hand, and the next turn draws 5 more")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(mixedDeck(), {"dummy"}));
    REQUIRE(fight.apply(Choice::play(1, NO_TARGET)));

    const std::vector<Event> events = choose(fight, Choice::endTurn());
    REQUIRE_FALSE(events.empty());
    CHECK(events.front().kind == EventKind::TurnEnded);
    const auto [ending, next] = splitAt(events, EventKind::TurnStarted);

    // The rest of the hand goes on the discard pile, in order, after Brace
    const std::vector<Card> rest = {{"pick_swing", 0}, {"pick_swing", 2},
                                    {"brace", 3}, {"pick_swing", 4}};
    CHECK(cardsOf(ending, EventKind::Discarded) == rest);
    const std::vector<Card> discardPile = {{"brace", 1}, {"pick_swing", 0},
                                           {"pick_swing", 2}, {"brace", 3},
                                           {"pick_swing", 4}};
    CHECK(fight.state().discardPile == discardPile);

    // and the next turn draws the next 5
    const std::vector<Card> hand = {{"brace", 5}, {"brace", 6},
                                    {"pick_swing", 7}, {"pick_swing", 8},
                                    {"brace", 9}};
    CHECK(fight.state().hand == hand);
    CHECK(cardsOf(next, EventKind::Drew) == hand);
    CHECK(fight.state().drawPile ==
          std::vector<Card>{{"pick_swing", 10}, {"brace", 11}});
}

TEST_CASE("When the draw pile runs dry, the discard pile becomes the draw pile")
{
    // The design's deck, 4 Pick Swing and 4 Brace, against the dummy
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith({"pick_swing", "brace", "pick_swing",
                                        "brace", "pick_swing", "brace",
                                        "pick_swing", "brace"},
                                       {"dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));   // Pick Swing 0
    REQUIRE(fight.apply(Choice::play(1, 0)));   // Pick Swing 2
    REQUIRE(fight.apply(Choice::play(2, 0)));   // Pick Swing 4

    // The next turn draws the last 3. Then the discard pile becomes the
    // draw pile, in the order its cards went there, for the other 2
    const std::vector<Event> next =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .second;
    const auto [old, reused] = splitAt(next, EventKind::DrawPileRefilled);
    CHECK(cardsOf(old, EventKind::Drew) ==
          std::vector<Card>{{"brace", 5}, {"pick_swing", 6}, {"brace", 7}});
    CHECK(amountsOf(reused, EventKind::DrawPileRefilled) ==
          std::vector<int>{5});
    CHECK(cardsOf(reused, EventKind::Drew) ==
          std::vector<Card>{{"pick_swing", 0}, {"pick_swing", 2}});
    CHECK(fight.state().drawPile ==
          std::vector<Card>{{"pick_swing", 4}, {"brace", 1}, {"brace", 3}});
    CHECK(fight.state().discardPile.empty());
    checkEventsAddUp(fight, setup);

    // A card drawn again plays as before: Pick Swing 0 wins the fight
    REQUIRE(fight.apply(Choice::play(3, 0)));
    CHECK(fight.state().won);
    checkEventsAddUp(fight, setup);

    // A turn that draws the last card leaves the discard pile alone, until
    // another card is to be drawn
    Fight exact(catalog, setupWith(copies("brace", 10), {"dummy"}));
    REQUIRE(exact.apply(Choice::endTurn()));
    CHECK(exact.state().drawPile.empty());
    CHECK(exact.state().discardPile.size() == 5);
    CHECK(lastEvent(exact, EventKind::DrawPileRefilled) == nullptr);
}

TEST_CASE("Guard is gone at the start of its owner's next turn")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith({"brace", "shield_enemy", "brace"},
                                   {"dummy"}));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().guard == 4);
    CHECK(fight.state().enemies[0].guard == 6);

    // The hero's 4 is lost as the hero's next turn starts. The dummy's 6
    // isn't, since its own turn is the enemies' turn, from Chapter 7
    const std::vector<Event> next =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .second;
    CHECK(fight.state().guard == 0);
    CHECK(amountsOf(next, EventKind::GuardLost) == std::vector<int>{4});
    const Event* lost = lastEvent(fight, EventKind::GuardLost);
    REQUIRE(lost != nullptr);
    CHECK(lost->who == HERO);

    // A turn that starts with no Guard loses none
    const std::vector<Event> after =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .second;
    CHECK(amountsOf(after, EventKind::GuardLost).empty());
}

TEST_CASE("The events add up to the fight, all the way to a win")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith(
        {"brace", "shield_enemy", "pick_swing", "double_hit", "heavy_hit",
         "pick_swing", "pick_swing", "brace", "pick_swing", "pick_swing",
         "pick_swing", "pick_swing", "pick_swing", "pick_swing",
         "pick_swing"},
        {"dummy", "husk"});
    Fight fight(catalog, setup);
    checkEventsAddUp(fight, setup);

    // Three turns, against the dummy at place 0 and the husk at place 1
    const std::vector<Choice> choices = {
        Choice::play(0, NO_TARGET),   // Brace: 4 Guard
        Choice::play(0, 0),           // Shield Enemy: the dummy gains 6
        Choice::play(0, 0),           // Pick Swing: all 5 into the Guard
        Choice::play(0, 0),           // Double Hit: 1 into Guard, then 2 and 3
        Choice::endTurn(),            // Heavy Hit is discarded
        Choice::play(0, 1),           // Pick Swing kills the husk: 3 of 5
        Choice::play(1, NO_TARGET),   // Brace: 4 Guard
        Choice::endTurn(),            // 1 Stamina is lost
        Choice::play(0, 0),           // Pick Swing: the dummy has 10 left
        Choice::play(0, 0),           // Pick Swing: 5 left
        Choice::play(0, 0)};          // Pick Swing: the fight is won
    for (std::size_t i = 0; i < choices.size(); ++i)
    {
        CAPTURE(i);
        REQUIRE(fight.apply(choices[i]));
        checkEventsAddUp(fight, setup);
    }
    CHECK(fight.state().won);
    CHECK(fight.choices() == choices);
}
