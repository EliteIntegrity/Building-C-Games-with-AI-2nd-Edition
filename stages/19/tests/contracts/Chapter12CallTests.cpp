// Chapter 12's tests of calling enemies into the fight: they arrive at the
// right-hand end, with Arrived, while fewer than MOST_ENEMIES are alive,
// and first plan as the next turn starts. And where calling meets the
// moments and the statuses
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, plans and events
#include "doctest/doctest.h"
#include "Chapter12Helpers.h"

using namespace rules;
using Plans = std::vector<std::string>;
using Texts = std::vector<std::string>;

// Ends the turn, and gives back the events up to the next turn's start
static std::vector<Event> endOfTurn(Fight& fight)
{
    return splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
        .first;
}

// "Discarded brace#first" and so on, for this many Braces
static Texts discardedBraces(int first, int count)
{
    Texts discarded;
    for (int number = first; number < first + count; ++number)
    {
        discarded.push_back("Discarded brace#" + std::to_string(number));
    }
    return discarded;
}

// These texts, and then those
static Texts joined(Texts first, const Texts& then)
{
    first.insert(first.end(), then.begin(), then.end());
    return first;
}

TEST_CASE("A call brings enemies in at the right-hand end, with Arrived")
{
    // The Piper's Pipe calls two Rats, which arrive as the setup's enemies
    // start, and plan to nip as the next turn starts
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("brace", 15), {"piper"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"pipe"});
    CHECK(eventTexts(endOfTurn(fight)) ==
          joined(joined({"TurnEnded"}, discardedBraces(0, 5)),
                 {"StaminaChanged -3", "EnemyMoved @0 0", "Arrived @1 6",
                  "Arrived @2 6"}));
    const FightState& state = fight.state();
    REQUIRE(state.enemies.size() == 3);
    for (const Enemy& rat : {state.enemies[1], state.enemies[2]})
    {
        CHECK(rat.id == "rat");
        CHECK(rat.health == 6);
        CHECK(rat.maxHealth == 6);
        CHECK(rat.guard == 0);
        CHECK(rat.patternPlace == 0);
        CHECK(rat.statuses == StatusPoints{});
        CHECK(rat.rulesUsed.empty());
    }
    CHECK(plansOf(fight) == Plans{"pipe", "nip", "nip"});
    CHECK(fight.seenIntention(2) ==
          Intention{.kind = MoveKind::Attack, .amount = 2, .move = "nip"});
    REQUIRE(fight.view().enemies.size() == 3);
    CHECK(fight.view().enemies[2].id == "rat");

    // They didn't move in the turn they arrived in. Now they do, after the
    // Piper calls two more, which wait in their turn
    CHECK(eventTexts(choose(fight, Choice::endTurn()),
                     {EventKind::EnemyMoved, EventKind::Arrived,
                      EventKind::Damaged}) ==
          Texts{"EnemyMoved @0 0", "Arrived @3 6", "Arrived @4 6",
                "EnemyMoved @1 0", "Damaged 2", "EnemyMoved @2 0",
                "Damaged 2"});
    CHECK(plansOf(fight) == Plans{"pipe", "nip", "nip", "nip", "nip"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Calling stops once MOST_ENEMIES are alive, and the dead don't count")
{
    // Two turns of Pipes make five alive, so the third calls none. Then a
    // Rat dies, and the fourth calls one, after the dead one's place
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("pick_swing", 20), {"piper"});
    Fight fight(catalog, setup);
    endTurns(fight, 2);
    REQUIRE(fight.state().enemies.size() == 5);
    CHECK(eventTexts(choose(fight, Choice::endTurn()),
                     {EventKind::EnemyMoved, EventKind::Arrived}) ==
          Texts{"EnemyMoved @0 0", "EnemyMoved @1 0", "EnemyMoved @2 0",
                "EnemyMoved @3 0", "EnemyMoved @4 0"});
    CHECK(fight.state().enemies.size() == 5);

    REQUIRE(fight.apply(Choice::play(0, 1)));
    REQUIRE(fight.apply(Choice::play(0, 1)));
    REQUIRE(fight.state().enemies[1].health == 0);
    CHECK(eventTexts(choose(fight, Choice::endTurn()),
                     {EventKind::EnemyMoved, EventKind::Arrived,
                      EventKind::Damaged}) ==
          Texts{"EnemyMoved @0 0", "Arrived @5 6", "EnemyMoved @2 0",
                "Damaged 2", "EnemyMoved @3 0", "Damaged 2",
                "EnemyMoved @4 0", "Damaged 2"});
    REQUIRE(fight.state().enemies.size() == 6);
    CHECK(fight.state().enemies[5].id == "rat");
    CHECK(fight.state().health == 32);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A setup may name up to MOST_ENEMIES enemies")
{
    const Catalog catalog = chapter12Catalog();
    CHECK(MOST_ENEMIES == 5);
    CHECK(checkSetup(catalog, setupWith({}, copies("dummy", 5))).empty());
    CHECK_FALSE(checkSetup(catalog, setupWith({}, copies("dummy", 6))).empty());
}

TEST_CASE("A card's call comes in the hero's turn, and moves the turn after")
{
    // A Rat that the Lure calls has arrived after the turn began, so it has
    // no plan, and shows that it won't move
    const Catalog catalog = chapter12Catalog();
    std::vector<std::string> deck = {"lure"};
    for (const std::string& id : copies("brace", 9))
    {
        deck.push_back(id);
    }
    const FightSetup setup = setupWith(deck, {"dummy"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played lure#0", "Arrived @1 6", "Discarded lure#0"});
    CHECK(plansOf(fight) == Plans{"", ""});
    CHECK(fight.seenIntention(1) == Intention{});
    CHECK(eventTexts(endOfTurn(fight)) ==
          joined(joined({"TurnEnded"}, discardedBraces(1, 4)),
                 {"StaminaChanged -3"}));
    CHECK(plansOf(fight) == Plans{"", "nip"});
    CHECK(fight.seenIntention(1) ==
          Intention{.kind = MoveKind::Attack, .amount = 2, .move = "nip"});
    CHECK(movesOf(catalog, fight, choose(fight, Choice::endTurn())) ==
          Plans{"1:nip"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("One called in at FightStart moves in the first turn")
{
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup =
        setupWithFinds(copies("brace", 10), {"dummy"}, {"rat_bell"});
    Fight fight(catalog, setup);
    const Texts start = eventTexts(fight.events());
    REQUIRE(start.size() >= 4);
    CHECK(Texts(start.begin(), start.begin() + 4) ==
          Texts{"FightStarted", "FindWoke 0", "Arrived @1 6",
                "TurnStarted 1"});
    CHECK(plansOf(fight) == Plans{"", "nip"});
    CHECK(movesOf(catalog, fight, choose(fight, Choice::endTurn())) ==
          Plans{"1:nip"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("One called in at TurnStart first plans as the next turn starts")
{
    // The Beacon calls a Rat at each TurnStart, after its turn began
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("brace", 15), {"beacon"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(fight.events()).back() == "Arrived @1 6");
    CHECK(plansOf(fight) == Plans{"", ""});
    const std::vector<Event> second = choose(fight, Choice::endTurn());
    CHECK(movesOf(catalog, fight, second).empty());
    CHECK(eventTexts(second).back() == "Arrived @2 6");
    CHECK(plansOf(fight) == Plans{"", "nip", ""});
    const std::vector<Event> third = choose(fight, Choice::endTurn());
    CHECK(movesOf(catalog, fight, third) == Plans{"1:nip"});
    CHECK(plansOf(fight) == Plans{"", "nip", "nip", ""});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("One called in while a moment is dealt with doesn't act at it")
{
    // The Warren calls a Lurker at each TurnEnd. A Lurker lowers the Light
    // at TurnEnd, but not at the one it was called in at
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("brace", 15), {"warren"});
    Fight fight(catalog, setup);
    const Texts ending = {"TurnEnded"};
    CHECK(eventTexts(endOfTurn(fight)) ==
          joined(joined(ending, discardedBraces(0, 5)),
                 {"StaminaChanged -3", "Arrived @1 30"}));
    CHECK(eventTexts(endOfTurn(fight)) ==
          joined(joined(ending, discardedBraces(5, 5)),
                 {"StaminaChanged -3", "Arrived @2 30", "LightChanged -1"}));
    CHECK(eventTexts(endOfTurn(fight)) ==
          joined(joined(ending, discardedBraces(10, 5)),
                 {"StaminaChanged -3", "Arrived @3 30", "LightChanged -1",
                  "LightChanged -1"}));
    CHECK(fight.state().light == 0);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Nothing joins the fight at its FightEnd moment")
{
    // The Funeral Bell wakes as the husk's death wins the fight, but its Rat
    // never comes
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup =
        setupWithFinds({"pick_swing", "brace"}, {"husk"}, {"funeral_bell"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Played @0 pick_swing#0", "StaminaChanged -1", "Damaged @0 3",
                "Died @0", "Discarded pick_swing#0", "FindWoke 0",
                "FightWon"});
    CHECK(fight.state().enemies.size() == 1);
    CHECK(fight.state().won);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A call in the step the last enemy died in keeps the fight going")
{
    // Bait kills the husk, and then calls a Rat, which is alive as the card
    // is done, so the fight isn't won
    const Catalog catalog = chapter12Catalog();
    std::vector<std::string> deck = {"bait"};
    for (const std::string& id : copies("brace", 9))
    {
        deck.push_back(id);
    }
    const FightSetup setup = setupWith(deck, {"husk"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Played @0 bait#0", "Damaged @0 3", "Died @0", "Arrived @1 6",
                "Discarded bait#0"});
    CHECK_FALSE(fight.state().over);
    CHECK(plansOf(fight) == Plans{"", ""});
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(plansOf(fight) == Plans{"", "nip"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Those called in during the enemies' turn tick with the rest")
{
    // The Piper calls two Rats, and then the Brewer gives every enemy 2
    // Bleed, the Rats too. As the enemies' turn ends, every living enemy's
    // Bleed ticks, from left to right, the Rats' too
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup =
        setupWith(copies("brace", 10), {"piper", "brewer"});
    Fight fight(catalog, setup);
    const Texts statuses = {
        "StatusChanged @0 bleed 2",  "StatusChanged @1 bleed 2",
        "StatusChanged @2 bleed 2",  "StatusChanged @3 bleed 2",
        "Damaged @0 2",              "StatusChanged @0 bleed -1",
        "Damaged @1 2",              "StatusChanged @1 bleed -1",
        "Damaged @2 2",              "StatusChanged @2 bleed -1",
        "Damaged @3 2",              "StatusChanged @3 bleed -1"};
    CHECK(eventTexts(endOfTurn(fight)) ==
          joined(joined({"TurnEnded"}, discardedBraces(0, 5)),
                 joined({"StaminaChanged -3", "EnemyMoved @0 0",
                         "Arrived @2 6", "Arrived @3 6", "EnemyMoved @1 0"},
                        statuses)));
    CHECK(fight.state().enemies[2].health == 4);
    CHECK(fight.state().enemies[3].statuses == StatusPoints{.bleed = 1});
    checkEventsAddUp(fight, setup);
}
