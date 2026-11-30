// Chapter 11's tests of the five statuses: what each one does, when each one
// changes, and what the View and describe() show of them. What a hit and a
// Guard come to with everything counted is in Chapter11DamageTests.cpp
#include <cstddef>   // std::size_t, for counting
#include <iterator>  // std::size, for counting the statuses
#include <string>    // std::string, for events as text and describe()
#include <utility>   // std::swap, to change the order of things
#include <vector>    // std::vector, for decks, events and states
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

TEST_CASE("The statuses' numbers are the design's, and StatusPoints keeps each")
{
    CHECK(SHAKEN_LESS == 2);
    CHECK(EXPOSED_MORE == 2);
    CHECK(DARK_EXTRA_DAMAGE == 2);
    CHECK(std::size(STATUSES) == 5);

    // operator[] reaches each status's own points
    StatusPoints points;
    for (const Status status : STATUSES)
    {
        CHECK(points[status] == 0);
    }
    points[Status::Might] = 1;
    points[Status::Footing] = 2;
    points[Status::Bleed] = 3;
    points[Status::Shaken] = 4;
    points[Status::Exposed] = 5;
    CHECK(points == StatusPoints{.might = 1, .footing = 2, .bleed = 3,
                                 .shaken = 4, .exposed = 5});
    const StatusPoints& seen = points;
    CHECK(seen[Status::Bleed] == 3);
    CHECK(seen[Status::Exposed] == 5);
}

TEST_CASE("ApplyStatus gives its target points, which add up")
{
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWith({"war_cry", "rattle", "war_cry", "brace", "pick_swing"},
                  {"dummy", "dummy"});
    Fight fight(catalog, setup);

    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played war_cry#0", "StatusChanged might 2",
                "Discarded war_cry#0"});

    // Rattle is aimed at the enemy it's played at
    CHECK(refuses(fight, Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(choose(fight, Choice::play(0, 1))) ==
          Texts{"Played @1 rattle#1", "StatusChanged @1 shaken 2",
                "Discarded rattle#1"});
    CHECK(statusChanges(choose(fight, Choice::play(0, NO_TARGET))) ==
          std::vector<StatusChange>{{HERO, Status::Might, 2}});

    CHECK(fight.state().statuses == StatusPoints{.might = 4});
    CHECK(fight.state().enemies[0].statuses == StatusPoints{});
    CHECK(fight.state().enemies[1].statuses == StatusPoints{.shaken = 2});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("No status lands on an enemy with no health left")
{
    // Chisel Strike's 3 damage kills the husk, so its Bleed lands on no one,
    // and Curse All reaches only the dummy
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(
        {"chisel_strike", "curse_all", "brace", "brace", "brace"},
        {"husk", "dummy"});
    Fight fight(catalog, setup);
    CHECK(eventTexts(choose(fight, Choice::play(0, 0))) ==
          Texts{"Played @0 chisel_strike#0", "StaminaChanged -1",
                "Damaged @0 3", "Died @0", "Discarded chisel_strike#0"});
    CHECK(statusChanges(choose(fight, Choice::play(0, NO_TARGET))) ==
          std::vector<StatusChange>{{1, Status::Bleed, 3},
                                    {1, Status::Shaken, 2},
                                    {1, Status::Exposed, 2}});
    CHECK(fight.state().enemies[0].statuses == StatusPoints{});
    CHECK(fight.state().enemies[1].statuses ==
          StatusPoints{.bleed = 3, .shaken = 2, .exposed = 2});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Might adds 1 to each hit for each point, for the whole fight")
{
    // War Cry gives 2 Might. The second turn's hand is Pick Swing, Backfire
    // and three Braces
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(
        {"war_cry", "pick_swing", "double_hit", "brace", "brace",
         "pick_swing", "backfire", "brace", "brace", "brace"},
        {"dummy", "dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(amountsOf(choose(fight, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{7});
    CHECK(amountsOf(choose(fight, Choice::play(0, 0)), EventKind::Damaged) ==
          std::vector<int>{5, 5});
    CHECK(fight.state().enemies[0].health == 3);

    // It never drops, and it counts in every hit its holder makes, even
    // one on the hero, as Backfire's 10 is
    CHECK(statusChanges(endOfTurn(fight)).empty());
    CHECK(amountsOf(choose(fight, Choice::play(0, 1)), EventKind::Damaged) ==
          std::vector<int>{7});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET))) ==
          Texts{"Played backfire#6", "Damaged 12", "GuardGained 4",
                "Discarded backfire#6"});
    CHECK(fight.state().health == 38);
    CHECK(fight.state().statuses == StatusPoints{.might = 2});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Footing adds 1 Guard to each time a Guard effect lands")
{
    // Stance gives 2 Footing. It counts for the giver, so Shield Enemy's 6
    // for the dummy comes to 8, and Crouch's 0 to 2
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(
        thenBraces({"stance", "brace", "layered_guard", "crouch",
                    "shield_enemy"},
                   5),
        {"dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const std::vector<EventKind> guarded = {EventKind::GuardGained};
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET)), guarded) ==
          Texts{"GuardGained 6"});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET)), guarded) ==
          Texts{"GuardGained 4", "GuardGained 4"});
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET)), guarded) ==
          Texts{"GuardGained 2"});
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), guarded) ==
          Texts{"GuardGained @0 8"});
    CHECK(fight.state().guard == 16);

    // It never drops
    CHECK(statusChanges(endOfTurn(fight)).empty());
    CHECK(eventTexts(choose(fight, Choice::play(0, NO_TARGET)), guarded) ==
          Texts{"GuardGained 6"});
    checkEventsAddUp(fight, setup);

    // An enemy's counts for the Guard it gives too: the Warden gains 2
    // Footing as the fight starts, so its Wall of 6 gives 8
    Fight warden(catalog, setupWith({}, {"warden"}));
    CHECK(eventTexts(warden.events(), {EventKind::StatusChanged}) ==
          Texts{"StatusChanged @0 footing 2"});
    CHECK(eventTexts(endOfTurn(warden),
                     {EventKind::EnemyMoved, EventKind::GuardGained}) ==
          Texts{"EnemyMoved @0 0", "GuardGained @0 8"});
}

TEST_CASE("Bleed takes health as its holder's turn ends, ignoring Guard")
{
    // The Spider bites for 2 and 3 Bleed, then skitters, which does nothing
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(copies("brace", 15), {"spider"});
    Fight fight(catalog, setup);
    const std::vector<EventKind> bled = {EventKind::Damaged,
                                         EventKind::StatusChanged};
    CHECK(eventTexts(endOfTurn(fight), bled) ==
          Texts{"Damaged 2", "StatusChanged bleed 3"});

    // The hero's turn is its holder's: as it ends, the hero loses 3 health,
    // though it has 4 Guard, and then the 3 halves to 1
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(fight)) ==
          Texts{"TurnEnded", "Discarded brace#6", "Discarded brace#7",
                "Discarded brace#8", "Discarded brace#9", "StaminaChanged -2",
                "Damaged 3", "StatusChanged bleed -2", "EnemyMoved @0 1"});
    CHECK(fight.state().health == 45);

    // Then 1, which halves to 0, before the Spider bites again
    CHECK(eventTexts(endOfTurn(fight), bled) ==
          Texts{"Damaged 1", "StatusChanged bleed -1", "Damaged 2",
                "StatusChanged bleed 3"});
    CHECK(fight.state().health == 42);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("An enemy's Bleed comes once every enemy has moved")
{
    // Open Wound gives the dummy 4 Bleed. It takes the dummy's health after
    // the Crawler, to its right, has bitten: 4, then 2, then 1
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(thenBraces({"open_wound"}, 4),
                                       {"dummy", "pale_crawler"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(eventTexts(endOfTurn(fight)) ==
          Texts{"TurnEnded", "Discarded brace#1", "Discarded brace#2",
                "Discarded brace#3", "Discarded brace#4", "StaminaChanged -3",
                "EnemyMoved @1 0", "Damaged 6", "Damaged @0 4",
                "StatusChanged @0 bleed -2"});
    const std::vector<EventKind> bled = {EventKind::Damaged,
                                         EventKind::StatusChanged};
    CHECK(eventTexts(endOfTurn(fight), bled) ==
          Texts{"Damaged 6", "Damaged @0 2", "StatusChanged @0 bleed -1"});
    CHECK(eventTexts(endOfTurn(fight), bled) ==
          Texts{"Damaged @0 1", "StatusChanged @0 bleed -1"});
    CHECK(eventTexts(endOfTurn(fight), bled) == Texts{"Damaged 6"});
    CHECK(fight.state().enemies[0].health == 13);
    checkEventsAddUp(fight, setup);

    // It ignores Guard: the Crawler, given 4 Bleed on the third turn, which
    // ends with it hunkering, loses 4 health with its 8 Guard still there
    std::vector<std::string> deck = copies("brace", 10);
    deck.push_back("open_wound");
    Fight crawler(catalog, setupWith(thenBraces(deck, 4), {"pale_crawler"}));
    REQUIRE(crawler.apply(Choice::endTurn()));
    REQUIRE(crawler.apply(Choice::endTurn()));
    REQUIRE(crawler.apply(Choice::play(0, 0)));
    CHECK(eventTexts(endOfTurn(crawler),
                     {EventKind::EnemyMoved, EventKind::GuardGained,
                      EventKind::Damaged, EventKind::StatusChanged}) ==
          Texts{"EnemyMoved @0 1", "GuardGained @0 8", "Damaged @0 4",
                "StatusChanged @0 bleed -2"});
    CHECK(crawler.state().enemies[0].guard == 8);
    CHECK(crawler.state().enemies[0].health == 20);
}

TEST_CASE("A dead enemy keeps the statuses it died with, and they never tick")
{
    // Curse All gives the husk and the dummy 3 Bleed, 2 Shaken and 2
    // Exposed. The husk's 3 health go to its Bleed, so its statuses stop
    // there, and the dummy's tick on
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWith(thenBraces({"curse_all"}, 4), {"husk", "dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const std::vector<EventKind> bled = {EventKind::Damaged, EventKind::Died,
                                         EventKind::StatusChanged};
    CHECK(eventTexts(endOfTurn(fight), bled) ==
          Texts{"Damaged @0 3", "Died @0", "Damaged @1 3",
                "StatusChanged @1 bleed -2", "StatusChanged @1 shaken -1",
                "StatusChanged @1 exposed -1"});
    CHECK(fight.state().enemies[0].statuses ==
          StatusPoints{.bleed = 3, .shaken = 2, .exposed = 2});
    CHECK_FALSE(fight.state().over);
    CHECK(statusChanges(endOfTurn(fight)) ==
          std::vector<StatusChange>{{1, Status::Bleed, -1},
                                    {1, Status::Shaken, -1},
                                    {1, Status::Exposed, -1}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Shaken takes 2 off each hit its holder makes, a turn for a point")
{
    // Rattled for 2, the brute's Smash of 10 deals 8, twice, and then 10
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWith(thenBraces({"rattle"}, 14), {"brute"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const std::vector<EventKind> hits = {EventKind::Damaged,
                                         EventKind::StatusChanged};
    CHECK(eventTexts(endOfTurn(fight), hits) ==
          Texts{"Damaged 8", "StatusChanged @0 shaken -1"});
    CHECK(eventTexts(endOfTurn(fight), hits) ==
          Texts{"Damaged 8", "StatusChanged @0 shaken -1"});
    CHECK(eventTexts(endOfTurn(fight), hits) == Texts{"Damaged 10"});
    CHECK(fight.state().health == 24);
    checkEventsAddUp(fight, setup);

    // The hero, Shaken for 1 by Tremble, deals 2 less until the turn ends,
    // but never less than 0: Poke's 1 and Tap's 0 deal 0
    const FightSetup trembling = setupWith(
        thenBraces({"tremble", "pick_swing", "poke", "tap", "brace",
                    "pick_swing"},
                   4),
        {"dummy"});
    Fight hero(catalog, trembling);
    REQUIRE(hero.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(choose(hero, Choice::play(0, 0)), hits) ==
          Texts{"Damaged @0 3"});
    CHECK(eventTexts(choose(hero, Choice::play(0, 0)), hits) ==
          Texts{"Damaged @0 0"});
    CHECK(eventTexts(choose(hero, Choice::play(0, 0)), hits) ==
          Texts{"Damaged @0 0"});
    CHECK(eventTexts(endOfTurn(hero), hits) ==
          Texts{"StatusChanged shaken -1"});
    CHECK(eventTexts(choose(hero, Choice::play(0, 0)), hits) ==
          Texts{"Damaged @0 5"});
    checkEventsAddUp(hero, trembling);

    // The Shaker's Rattle shakes the hero for 1, which drops as the hero's
    // turn ends, before the Shaker rattles again
    Fight shaken(catalog, setupWith(copies("pick_swing", 10), {"shaker"}));
    CHECK(eventTexts(endOfTurn(shaken), hits) ==
          Texts{"Damaged 4", "StatusChanged shaken 1"});
    CHECK(eventTexts(choose(shaken, Choice::play(0, 0)), hits) ==
          Texts{"Damaged @0 3"});
    CHECK(eventTexts(endOfTurn(shaken),
                     {EventKind::StatusChanged, EventKind::EnemyMoved,
                      EventKind::Damaged}) ==
          Texts{"StatusChanged shaken -1", "EnemyMoved @0 0", "Damaged 4",
                "StatusChanged shaken 1"});
}

TEST_CASE("Exposed adds 2 to each hit on its holder, a turn for a point")
{
    // Exposed for 2, the dummy takes 7 from a Pick Swing for two turns, and
    // then 5
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup = setupWith(
        {"expose", "pick_swing", "brace", "brace", "brace", "pick_swing",
         "brace", "brace", "brace", "brace", "pick_swing", "brace", "brace",
         "brace", "brace"},
        {"dummy"});
    Fight fight(catalog, setup);
    const std::vector<EventKind> hits = {EventKind::Damaged,
                                         EventKind::StatusChanged};
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), hits) ==
          Texts{"StatusChanged @0 exposed 2"});
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), hits) ==
          Texts{"Damaged @0 7"});
    CHECK(eventTexts(endOfTurn(fight), hits) ==
          Texts{"StatusChanged @0 exposed -1"});
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), hits) ==
          Texts{"Damaged @0 7"});
    CHECK(eventTexts(endOfTurn(fight), hits) ==
          Texts{"StatusChanged @0 exposed -1"});
    CHECK(eventTexts(choose(fight, Choice::play(0, 0)), hits) ==
          Texts{"Damaged @0 5"});
    checkEventsAddUp(fight, setup);

    // The Marker's Mark exposes the hero for 1, which counts for the brute
    // to its right, and drops as the hero's turn ends
    Fight marked(catalog, setupWith({}, {"marker", "brute"}));
    REQUIRE(marked.apply(Choice::endTurn()));
    CHECK(eventTexts(endOfTurn(marked)) ==
          Texts{"TurnEnded", "StaminaChanged -3", "StatusChanged exposed -1",
                "GuardLost @1 5", "EnemyMoved @0 0", "StatusChanged exposed 1",
                "EnemyMoved @1 0", "Damaged 12", "GuardGained @1 5"});

    // So a brute to its left never meets it
    Fight first(catalog, setupWith({}, {"brute", "marker"}));
    CHECK(amountsOf(endOfTurn(first), EventKind::Damaged) ==
          std::vector<int>{10});
    CHECK(amountsOf(endOfTurn(first), EventKind::Damaged) ==
          std::vector<int>{10});
}

TEST_CASE("A turn's end ticks Bleed, Shaken, then Exposed: the hero's first")
{
    // Bad Omen gives the hero 5 Bleed, 2 Shaken and 2 Exposed, and Curse
    // All gives each dummy 3 Bleed, 2 Shaken and 2 Exposed. The hero's tick
    // as the hero's turn ends, and the enemies' as theirs does, from left
    // to right
    const Catalog catalog = chapter11Catalog();
    const FightSetup setup =
        setupWith(thenBraces({"bad_omen", "curse_all"}, 3),
                  {"dummy", "dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(eventTexts(endOfTurn(fight)) ==
          Texts{"TurnEnded", "Discarded brace#2", "Discarded brace#3",
                "Discarded brace#4", "StaminaChanged -3", "Damaged 5",
                "StatusChanged bleed -3", "StatusChanged shaken -1",
                "StatusChanged exposed -1", "Damaged @0 3",
                "StatusChanged @0 bleed -2", "StatusChanged @0 shaken -1",
                "StatusChanged @0 exposed -1", "Damaged @1 3",
                "StatusChanged @1 bleed -2", "StatusChanged @1 shaken -1",
                "StatusChanged @1 exposed -1"});
    CHECK(fight.state().health == 45);
    CHECK(fight.state().statuses ==
          StatusPoints{.bleed = 2, .shaken = 1, .exposed = 1});
    for (const Enemy& enemy : fight.state().enemies)
    {
        CHECK(enemy.health == 17);
        CHECK(enemy.statuses ==
              StatusPoints{.bleed = 1, .shaken = 1, .exposed = 1});
    }
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The View shows everyone's statuses")
{
    const Catalog catalog = chapter11Catalog();
    Fight fight(catalog, setupWith(thenBraces({"bad_omen", "curse_all"}, 3),
                                   {"dummy", "husk"}));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const FightView view = fight.view();
    CHECK(view.statuses ==
          StatusPoints{.bleed = 5, .shaken = 2, .exposed = 2});
    REQUIRE(view.enemies.size() == 2);
    for (const EnemyView& enemy : view.enemies)
    {
        CHECK(enemy.statuses ==
              StatusPoints{.bleed = 3, .shaken = 2, .exposed = 2});
    }
    CHECK(view.statuses == fight.state().statuses);
}

TEST_CASE("describe() tells apart states that differ in Chapter 11's things")
{
    // Lamp Oil is used up, Belay Rig is put in play, War Cry gives Might
    // and Curse All curses the dummy, so every new part of the state has
    // something in it
    const Catalog catalog = chapter11Catalog();
    Fight fight(catalog,
                setupWithFinds({"lamp_oil", "belay_rig", "war_cry",
                                "curse_all", "brace"},
                               {"dummy"}, {"brass_compass", "canary_cage"}));
    for (int play = 0; play < 4; ++play)
    {
        REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    }
    const FightState state = fight.state();
    REQUIRE(state.usedUpPile.size() == 1);
    REQUIRE(state.inPlay.size() == 1);
    REQUIRE(state.hand.size() == 1);
    REQUIRE(state.discardPile.size() == 2);
    REQUIRE(state.finds.size() == 2);
    const std::string text = state.describe();
    CHECK(fight.state().describe() == text);   // a copy reads the same

    // Each of these differs from the fight in one thing
    std::vector<FightState> changed(20, state);
    for (std::size_t status = 0; status < 5; ++status)
    {
        changed[status].statuses[STATUSES[status]] += 1;
        changed[5 + status].enemies[0].statuses[STATUSES[status]] += 1;
    }
    changed[10].usedUpPile[0].number += 100;
    changed[11].usedUpPile.push_back(changed[11].hand.back());
    changed[11].hand.pop_back();
    changed[12].usedUpPile.push_back(changed[12].discardPile.back());
    changed[12].discardPile.pop_back();
    changed[13].inPlay[0].number += 100;
    changed[14].inPlay.push_back(changed[14].hand.back());
    changed[14].hand.pop_back();
    changed[15].inPlay.clear();
    changed[16].finds[0].broken = true;
    changed[17].finds[1].id = "glowstone";
    changed[18].finds.pop_back();
    std::swap(changed[19].finds[0], changed[19].finds[1]);
    for (std::size_t i = 0; i < changed.size(); ++i)
    {
        CAPTURE(i);
        CHECK(changed[i].describe() != text);
    }
}
