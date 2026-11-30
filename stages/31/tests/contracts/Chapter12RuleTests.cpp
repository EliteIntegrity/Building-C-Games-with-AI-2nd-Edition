// Chapter 12's tests of rules: each makes its special move once, the first
// time its condition holds as its enemy plans, in place of the pattern's
// move. Each of the three conditions, with half an odd health rounded down,
// the order rules are asked in, the pattern going on after a rule's move,
// and where rules meet the statuses, the Dark and the TurnStart moment
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, plans and events
#include "doctest/doctest.h"
#include "Chapter12Helpers.h"

using namespace rules;
using Plans = std::vector<std::string>;
using Texts = std::vector<std::string>;

// Ends the turn, and gives back the damage each Damaged event dealt
static std::vector<int> damageOfTurn(Fight& fight)
{
    return amountsOf(choose(fight, Choice::endTurn()), EventKind::Damaged);
}

TEST_CASE("Below half health: the Mole digs as it first plans so, and once")
{
    // Two Pick Swings leave it at 10 of 20, which isn't below half, so it
    // scratches again. A third leaves 5, but its plan is made, so it
    // scratches, and digs as the next turn starts. After that, it scratches
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("pick_swing", 20), {"mole"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"scratch"});
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 10);
    CHECK(damageOfTurn(fight) == std::vector<int>{3});
    CHECK(plansOf(fight) == Plans{"scratch"});
    CHECK(fight.state().enemies[0].rulesUsed.empty());

    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 5);
    CHECK(plansOf(fight) == Plans{"scratch"});
    CHECK(damageOfTurn(fight) == std::vector<int>{3});
    CHECK(plansOf(fight) == Plans{"dig"});
    CHECK(fight.state().enemies[0].rulesUsed == std::vector<int>{0});
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Guard, .amount = 10, .move = "dig"});

    CHECK(eventTexts(choose(fight, Choice::endTurn()),
                     {EventKind::EnemyMoved, EventKind::GuardGained}) ==
          Texts{"EnemyMoved @0 1", "GuardGained @0 10"});
    CHECK(plansOf(fight) == Plans{"scratch"});
    CHECK(damageOfTurn(fight) == std::vector<int>{3});
    CHECK(plansOf(fight) == Plans{"scratch"});
    CHECK(fight.state().enemies[0].rulesUsed == std::vector<int>{0});
    CHECK(fight.state().health == 41);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Below half is below half its most, rounded down, as every half is")
{
    // A Mole with 25 health: half its most, rounded down, is 12. A Heavy
    // Hit and four Pokes leave it at 12, which isn't below half, so it
    // scratches again. One more Poke leaves 11, and it digs as it next plans
    Catalog catalog = chapter12Catalog();
    catalog.enemies.at("mole").health = 25;
    const FightSetup setup =
        setupWith({"heavy_hit", "poke", "poke", "poke", "poke", "poke",
                   "brace", "brace", "brace", "brace"},
                  {"mole"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    for (int poke = 0; poke < 4; ++poke)
    {
        REQUIRE(fight.apply(Choice::play(0, 0)));
    }
    CHECK(fight.state().enemies[0].health == 12);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(plansOf(fight) == Plans{"scratch"});
    CHECK(fight.state().enemies[0].rulesUsed.empty());

    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 11);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(plansOf(fight) == Plans{"dig"});
    CHECK(fight.state().enemies[0].rulesUsed == std::vector<int>{0});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Alone: the Howler howls as it first plans alone, and once")
{
    // The husk dies in the first turn, after the Howler's plan to growl
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup =
        setupWith(copies("pick_swing", 10), {"howler", "husk"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"growl", ""});
    REQUIRE(fight.apply(Choice::play(0, 1)));
    REQUIRE(fight.state().enemies[1].health == 0);
    CHECK(plansOf(fight) == Plans{"growl", ""});
    CHECK(damageOfTurn(fight) == std::vector<int>{2});
    CHECK(plansOf(fight) == Plans{"howl", ""});
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 9, .move = "howl"});
    CHECK(damageOfTurn(fight) == std::vector<int>{9});
    CHECK(plansOf(fight) == Plans{"growl", ""});
    checkEventsAddUp(fight, setup);

    // Alone from the start, it howls as the first turn starts
    Fight lone(catalog, setupWith({}, {"howler"}));
    CHECK(plansOf(lone) == Plans{"howl"});
}

TEST_CASE("In the Dark: the Shade smothers as it first plans there, and once")
{
    // From Light 1, the lamp burns down to 0 as the second turn starts,
    // and the Shade smothers in that turn, for 7 and the Dark's 2
    const Catalog catalog = chapter12Catalog();
    FightSetup setup = setupWith({}, {"shade"});
    setup.light = 1;
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"brush"});
    CHECK(damageOfTurn(fight) == std::vector<int>{1});
    CHECK(fight.state().light == 0);
    CHECK(plansOf(fight) == Plans{"smother"});
    CHECK(fight.seenIntention(0) == Intention{.acts = true});
    CHECK(damageOfTurn(fight) == std::vector<int>{9});
    CHECK(plansOf(fight) == Plans{"brush"});
    CHECK(damageOfTurn(fight) == std::vector<int>{3});
    checkEventsAddUp(fight, setup);

    // When the hero puts the lamp out, the plan made before stays
    Fight doused(catalog, setupWith({"blackout", "brace", "brace", "brace",
                                     "brace", "brace"},
                                    {"shade"}));
    REQUIRE(doused.apply(Choice::play(0, NO_TARGET)));
    CHECK(doused.state().light == 0);
    CHECK(plansOf(doused) == Plans{"brush"});
    CHECK(damageOfTurn(doused) == std::vector<int>{3});
    CHECK(plansOf(doused) == Plans{"smother"});
}

TEST_CASE("The first rule that holds acts, and a later one at a later plan")
{
    // Alone in the Dark, both the Warlock's rules hold as the first turn
    // starts. Hex, the first, acts then, and Curse as the second starts
    const Catalog catalog = chapter12Catalog();
    FightSetup setup = setupWith({}, {"warlock"});
    setup.light = 0;
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"hex"});
    CHECK(fight.state().enemies[0].rulesUsed == std::vector<int>{0});
    std::vector<Event> moved = choose(fight, Choice::endTurn());
    CHECK(plansOf(fight) == Plans{"curse"});
    CHECK(fight.state().enemies[0].rulesUsed == std::vector<int>{0, 1});
    const std::vector<Event> cursed = choose(fight, Choice::endTurn());
    moved.insert(moved.end(), cursed.begin(), cursed.end());
    CHECK(plansOf(fight) == Plans{"zap"});
    CHECK(movesOf(catalog, fight, moved) == Plans{"0:hex", "0:curse"});
    CHECK(damageOfTurn(fight) == std::vector<int>{3});
    CHECK(plansOf(fight) == Plans{"zap"});

    // With a husk beside it, only Curse holds at first. Hex acts once the
    // husk is dead, and the rules used are in the order they acted
    setup = setupWith(copies("pick_swing", 10), {"warlock", "husk"});
    setup.light = 0;
    Fight paired(catalog, setup);
    CHECK(plansOf(paired) == Plans{"curse", ""});
    REQUIRE(paired.apply(Choice::play(0, 1)));
    REQUIRE(paired.apply(Choice::endTurn()));
    CHECK(plansOf(paired) == Plans{"hex", ""});
    CHECK(paired.state().enemies[0].rulesUsed == std::vector<int>{1, 0});
    REQUIRE(paired.apply(Choice::endTurn()));
    CHECK(plansOf(paired) == Plans{"zap", ""});
    checkEventsAddUp(paired, setup);
}

TEST_CASE("A rule's move takes its turn in the pattern, which then goes on")
{
    // The Drummer plays One, Two and Three in turn. Below half as the third
    // turn starts, it rolls in Three's place, and then starts again at One
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup =
        setupWith(copies("pick_swing", 20), {"drummer"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"one"});
    for (int swing = 0; swing < 3; ++swing)
    {
        REQUIRE(fight.apply(Choice::play(0, 0)));
    }
    CHECK(damageOfTurn(fight) == std::vector<int>{1});
    CHECK(fight.state().enemies[0].patternPlace == 1);
    CHECK(plansOf(fight) == Plans{"two"});
    for (int swing = 0; swing < 3; ++swing)
    {
        REQUIRE(fight.apply(Choice::play(0, 0)));
    }
    CHECK(fight.state().enemies[0].health == 10);
    CHECK(damageOfTurn(fight) == std::vector<int>{2});
    CHECK(plansOf(fight) == Plans{"roll"});
    CHECK(fight.state().enemies[0].patternPlace == 2);
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 9, .move = "roll"});
    CHECK(damageOfTurn(fight) == std::vector<int>{9});
    CHECK(fight.state().enemies[0].patternPlace == 0);
    CHECK(plansOf(fight) == Plans{"one"});
    CHECK(fight.state().health == 38);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A Bleed that takes an enemy below half lets its rule act next")
{
    // Open Wound's 4 Bleed and two Pick Swings: the Mole has 10 as it
    // scratches, and its Bleed takes it to 6 as the enemies' turn ends
    const Catalog catalog = chapter12Catalog();
    std::vector<std::string> deck = {"open_wound", "pick_swing",
                                     "pick_swing", "brace", "brace"};
    for (const std::string& id : copies("brace", 5))
    {
        deck.push_back(id);
    }
    const FightSetup setup = setupWith(deck, {"mole"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(eventTexts(choose(fight, Choice::endTurn()),
                     {EventKind::EnemyMoved, EventKind::Damaged,
                      EventKind::StatusChanged}) ==
          Texts{"EnemyMoved @0 0", "Damaged 3", "Damaged @0 4",
                "StatusChanged @0 bleed -2"});
    CHECK(fight.state().enemies[0].health == 6);
    CHECK(plansOf(fight) == Plans{"dig"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Rules are asked once the TurnStart moment is done")
{
    // The Thorn Ring hits the Mole for 11 as the first turn starts, so it
    // plans to dig at once. The Snuffer puts the lamp out then, so the
    // Shade plans to smother
    const Catalog catalog = chapter12Catalog();
    Fight thorny(catalog, setupWithFinds(copies("brace", 10), {"mole"},
                                         {"thorn_ring"}));
    const Texts start = eventTexts(thorny.events());
    REQUIRE(start.size() >= 2);
    CHECK(Texts(start.end() - 2, start.end()) ==
          Texts{"FindWoke 0", "Damaged @0 11"});
    CHECK(plansOf(thorny) == Plans{"dig"});

    Fight snuffed(catalog, setupWithFinds(copies("brace", 10), {"shade"},
                                          {"snuffer"}));
    CHECK(snuffed.state().light == 0);
    CHECK(plansOf(snuffed) == Plans{"smother"});
}
