// Chapter 7's tests of the enemies: the Pale Crawler's moves and pattern,
// the enemies' turn between the hero's, and losing the fight
#include <cstddef>   // std::size_t, for places and counting
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks, piles and events
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// The id of the move that an EnemyMoved event names, as the screen will
// find it: through the catalog, from the enemy's definition
static std::string moveOf(const Catalog& catalog, const Fight& fight,
                          const Event& moved)
{
    REQUIRE(moved.kind == EventKind::EnemyMoved);
    const Enemy& enemy =
        fight.state().enemies.at(static_cast<std::size_t>(moved.who));
    const EnemyDef* def = catalog.findEnemy(enemy.id);
    REQUIRE(def != nullptr);
    return def->moves.at(static_cast<std::size_t>(moved.amount)).id;
}

// The events of this kind, in order
static std::vector<Event> eventsOf(const std::vector<Event>& events,
                                   EventKind kind)
{
    std::vector<Event> found;
    for (const Event& event : events)
    {
        if (event.kind == kind)
        {
            found.push_back(event);
        }
    }
    return found;
}

TEST_CASE("The Pale Crawler has Bite and Hunker, and bites twice to hunker")
{
    const Catalog catalog = starterCatalog();
    const EnemyDef* crawler = catalog.findEnemy("pale_crawler");
    REQUIRE(crawler != nullptr);
    CHECK(crawler->health == 24);
    CHECK(crawler->moves.size() == 2);
    CHECK(crawler->pattern ==
          std::vector<std::string>{"bite", "bite", "hunker"});

    const MoveDef* bite = crawler->findMove("bite");
    REQUIRE(bite != nullptr);
    CHECK(bite->id == "bite");
    CHECK(bite->name == "Bite");
    CHECK(bite->kind == MoveKind::Attack);
    REQUIRE(bite->effects.size() == 1);
    CHECK(bite->effects[0].kind == EffectKind::Damage);
    CHECK(bite->effects[0].amount == 6);
    CHECK(bite->effects[0].times == 1);
    CHECK(bite->effects[0].target == Target::Hero);

    const MoveDef* hunker = crawler->findMove("hunker");
    REQUIRE(hunker != nullptr);
    CHECK(hunker->id == "hunker");
    CHECK(hunker->name == "Hunker");
    CHECK(hunker->kind == MoveKind::Guard);
    REQUIRE(hunker->effects.size() == 1);
    CHECK(hunker->effects[0].kind == EffectKind::Guard);
    CHECK(hunker->effects[0].amount == 8);
    CHECK(hunker->effects[0].times == 1);
    CHECK(hunker->effects[0].target == Target::Self);

    CHECK(crawler->findMove("no_such_move") == nullptr);
    CHECK(crawler->findMove("pale_crawler") == nullptr);
}

TEST_CASE("The enemies' turn comes between the hero's turns")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});
    Fight fight(catalog, setup);
    CHECK(fight.state().enemies[0].patternPlace == 0);

    // The hero's turn ends, the Crawler bites, and the next turn starts
    const std::vector<Event> events = choose(fight, Choice::endTurn());
    std::vector<EventKind> kinds = {EventKind::TurnEnded};
    kinds.insert(kinds.end(), 5, EventKind::Discarded);
    kinds.insert(kinds.end(),
                 {EventKind::StaminaChanged, EventKind::EnemyMoved,
                  EventKind::Damaged, EventKind::TurnStarted,
                  EventKind::LightChanged, EventKind::StaminaChanged});
    kinds.insert(kinds.end(), 5, EventKind::Drew);
    REQUIRE(kindsOf(events) == kinds);
    CHECK(events[7].who == 0);
    CHECK(moveOf(catalog, fight, events[7]) == "bite");
    CHECK(events[8].who == HERO);
    CHECK(events[8].amount == 6);
    CHECK(events[8].blocked == 0);
    CHECK(fight.state().health == 44);
    CHECK(fight.state().enemies[0].patternPlace == 1);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The Crawler bites, bites, hunkers, and starts again")
{
    // No cards, so each turn is only the Crawler's move. Six of them take
    // the Light from 6 down to 1, so none is in the Dark
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith({}, {"pale_crawler"});
    Fight fight(catalog, setup);
    const std::vector<std::string> moves = {"bite", "bite", "hunker",
                                            "bite", "bite", "hunker"};
    const std::vector<int> health = {44, 38, 38, 32, 26, 26};
    const std::vector<int> guard = {0, 0, 8, 0, 0, 8};
    const std::vector<int> lost = {0, 0, 0, 8, 0, 0};   // as its turn starts
    const std::vector<int> places = {1, 2, 0, 1, 2, 0};
    for (std::size_t i = 0; i < moves.size(); ++i)
    {
        CAPTURE(i);
        const std::vector<Event> events = choose(fight, Choice::endTurn());
        const std::vector<Event> moved =
            eventsOf(events, EventKind::EnemyMoved);
        REQUIRE(moved.size() == 1);
        CHECK(moveOf(catalog, fight, moved[0]) == moves[i]);
        const std::vector<int> guardLost =
            amountsOf(events, EventKind::GuardLost);
        CHECK(guardLost == (lost[i] > 0 ? std::vector<int>{lost[i]}
                                        : std::vector<int>{}));
        CHECK(fight.state().health == health[i]);
        CHECK(fight.state().enemies[0].guard == guard[i]);
        CHECK(fight.state().enemies[0].patternPlace == places[i]);
    }
    CHECK(fight.state().turn == 7);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Guard takes an enemy's hit first, and lasts until its turn")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith(copies("brace", 15), {"pale_crawler"});
    Fight fight(catalog, setup);

    // One Brace's 4 Guard takes 4 of the Bite's 6
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::endTurn()));
    const Event* hit = lastEvent(fight, EventKind::Damaged);
    REQUIRE(hit != nullptr);
    CHECK(hit->who == HERO);
    CHECK(hit->amount == 2);
    CHECK(hit->blocked == 4);
    CHECK(fight.state().health == 48);

    // Two take all 6, and the 2 left are lost as the hero's next turn
    // starts, before the lamp burns down
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    const std::vector<Event> next =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .second;
    hit = lastEvent(fight, EventKind::Damaged);
    REQUIRE(hit != nullptr);
    CHECK(hit->amount == 0);
    CHECK(hit->blocked == 6);
    std::vector<EventKind> start = {EventKind::TurnStarted,
                                    EventKind::GuardLost,
                                    EventKind::LightChanged,
                                    EventKind::StaminaChanged};
    start.insert(start.end(), 5, EventKind::Drew);
    CHECK(kindsOf(next) == start);
    CHECK(next[1].who == HERO);
    CHECK(next[1].amount == 2);
    CHECK(fight.state().health == 48);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("An enemy's Guard lasts until the enemies' next turn starts")
{
    // The Crawler hunkers as the third turn ends, so it has 8 Guard
    // through the fourth
    const Catalog catalog = testCatalog();
    const FightSetup setup =
        setupWith(copies("pick_swing", 15), {"pale_crawler"});
    Fight fight(catalog, setup);
    for (int turn = 1; turn <= 3; ++turn)
    {
        REQUIRE(fight.apply(Choice::endTurn()));
    }
    CHECK(fight.state().enemies[0].guard == 8);
    const std::vector<Event> swing = choose(fight, Choice::play(0, 0));
    const std::vector<Event> hits = eventsOf(swing, EventKind::Damaged);
    REQUIRE(hits.size() == 1);
    CHECK(hits[0].amount == 0);
    CHECK(hits[0].blocked == 5);
    CHECK(fight.state().enemies[0].guard == 3);

    // The 3 left are lost as the enemies' turn starts, before it bites
    const std::vector<Event> ending =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .first;
    std::vector<EventKind> kinds = {EventKind::TurnEnded};
    kinds.insert(kinds.end(), 4, EventKind::Discarded);
    kinds.insert(kinds.end(),
                 {EventKind::StaminaChanged, EventKind::GuardLost,
                  EventKind::EnemyMoved, EventKind::Damaged});
    REQUIRE(kindsOf(ending) == kinds);
    CHECK(ending[6].who == 0);
    CHECK(ending[6].amount == 3);
    CHECK(fight.state().enemies[0].guard == 0);
    CHECK(fight.state().health == 32);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Every enemy's Guard is lost before any of them moves")
{
    // Two Crawlers hunker as the third turn ends, so both have 8 Guard
    const Catalog catalog = testCatalog();
    const FightSetup setup =
        setupWith({}, {"pale_crawler", "pale_crawler"});
    Fight fight(catalog, setup);
    for (int turn = 1; turn <= 3; ++turn)
    {
        REQUIRE(fight.apply(Choice::endTurn()));
    }
    CHECK(fight.state().enemies[0].guard == 8);
    CHECK(fight.state().enemies[1].guard == 8);

    const std::vector<Event> ending =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .first;
    REQUIRE(kindsOf(ending) ==
            std::vector<EventKind>{EventKind::TurnEnded,
                                   EventKind::StaminaChanged,
                                   EventKind::GuardLost, EventKind::GuardLost,
                                   EventKind::EnemyMoved, EventKind::Damaged,
                                   EventKind::EnemyMoved,
                                   EventKind::Damaged});
    CHECK(ending[2].who == 0);
    CHECK(ending[3].who == 1);
    CHECK(ending[4].who == 0);
    CHECK(ending[6].who == 1);
    CHECK(fight.state().health == 14);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A dead enemy doesn't move, and the living ones still do")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup =
        setupWith(copies("pick_swing", 10), {"pale_crawler", "pale_crawler"});
    Fight fight(catalog, setup);
    for (int swing = 0; swing < 3; ++swing)
    {
        REQUIRE(fight.apply(Choice::play(0, 0)));
    }
    const std::vector<Event> both =
        eventsOf(choose(fight, Choice::endTurn()), EventKind::EnemyMoved);
    REQUIRE(both.size() == 2);
    CHECK(both[0].who == 0);
    CHECK(both[1].who == 1);
    CHECK(fight.state().health == 38);

    // The first Crawler has 9 health left, which two more swings take
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.state().enemies[0].health == 0);
    const std::vector<Event> one =
        eventsOf(choose(fight, Choice::endTurn()), EventKind::EnemyMoved);
    REQUIRE(one.size() == 1);
    CHECK(one[0].who == 1);
    CHECK(fight.state().health == 32);
    CHECK(fight.state().enemies[0].patternPlace == 1);
    CHECK(fight.state().enemies[1].patternPlace == 2);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Hero is always the hero, and Self is whoever acts")
{
    // The brute's Smash deals 10 to the hero, then gives the brute 5 Guard
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith({}, {"brute"});
    Fight fight(catalog, setup);
    const std::vector<Event> first =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .first;
    REQUIRE(kindsOf(first) ==
            std::vector<EventKind>{EventKind::TurnEnded,
                                   EventKind::StaminaChanged,
                                   EventKind::EnemyMoved, EventKind::Damaged,
                                   EventKind::GuardGained});
    CHECK(first[3].who == HERO);
    CHECK(first[3].amount == 10);
    CHECK(first[4].who == 0);
    CHECK(first[4].amount == 5);
    CHECK(fight.state().health == 40);
    CHECK(fight.state().enemies[0].guard == 5);

    // Its Guard is lost as its next turn starts, before it moves again
    const std::vector<Event> second =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .first;
    CHECK(kindsOf(second) ==
          std::vector<EventKind>{EventKind::TurnEnded,
                                 EventKind::StaminaChanged,
                                 EventKind::GuardLost, EventKind::EnemyMoved,
                                 EventKind::Damaged, EventKind::GuardGained});
    CHECK(fight.state().health == 30);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("An enemy's move can change the Light")
{
    // The moth's Dive takes 1 Light and then bites for 4, and its Dust
    // takes 2. The lamp burns down 1 more at the start of each turn
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith({}, {"moth"});
    Fight fight(catalog, setup);
    const std::vector<Event> dive =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .first;
    CHECK(kindsOf(dive) ==
          std::vector<EventKind>{EventKind::TurnEnded,
                                 EventKind::StaminaChanged,
                                 EventKind::EnemyMoved,
                                 EventKind::LightChanged,
                                 EventKind::Damaged});
    CHECK(amountsOf(dive, EventKind::LightChanged) == std::vector<int>{-1});
    CHECK(fight.state().health == 46);
    CHECK(fight.state().light == 4);

    const std::vector<Event> dust = choose(fight, Choice::endTurn());
    CHECK(amountsOf(dust, EventKind::LightChanged) ==
          std::vector<int>{-2, -1});
    CHECK(fight.state().light == 1);
    CHECK(fight.state().health == 46);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The fight is lost when the hero's health reaches 0")
{
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith({}, {"pale_crawler"});
    setup.health = 6;
    Fight fight(catalog, setup);

    // FightLost is the last event, and the next turn doesn't start
    const std::vector<Event> events = choose(fight, Choice::endTurn());
    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::TurnEnded,
                                   EventKind::StaminaChanged,
                                   EventKind::EnemyMoved, EventKind::Damaged,
                                   EventKind::FightLost});
    CHECK(events[3].who == HERO);
    CHECK(events[3].amount == 6);
    CHECK(fight.state().health == 0);
    CHECK(fight.state().over);
    CHECK_FALSE(fight.state().won);
    CHECK(fight.state().turn == 1);
    CHECK(lastEvent(fight, EventKind::Died) == nullptr);
    CHECK(refuses(fight, Choice::endTurn()));
    checkEventsAddUp(fight, setup);

    // A hit never takes the hero's health below 0
    FightSetup weaker = setupWith({}, {"pale_crawler"});
    weaker.health = 4;
    Fight weak(catalog, weaker);
    REQUIRE(weak.apply(Choice::endTurn()));
    const Event* hit = lastEvent(weak, EventKind::Damaged);
    REQUIRE(hit != nullptr);
    CHECK(hit->amount == 4);
    CHECK(weak.state().health == 0);
    CHECK(weak.state().over);
}

TEST_CASE("Once the hero is beaten, nothing more happens")
{
    // The brute's Smash takes the hero's last 10 health. The rest of the
    // move, its Guard, doesn't happen, and nor does the Crawler's move or
    // the next turn
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith({}, {"brute", "pale_crawler"});
    setup.health = 10;
    Fight fight(catalog, setup);
    const std::vector<Event> events = choose(fight, Choice::endTurn());
    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::TurnEnded,
                                   EventKind::StaminaChanged,
                                   EventKind::EnemyMoved, EventKind::Damaged,
                                   EventKind::FightLost});
    CHECK(events[2].who == 0);
    CHECK(fight.state().enemies[0].guard == 0);
    CHECK(fight.state().enemies[1].patternPlace == 0);
    CHECK(fight.state().turn == 1);
    CHECK(fight.state().over);
    CHECK_FALSE(fight.state().won);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A card that beats the hero is the last thing it does")
{
    // Backfire hurts the hero, its Self, and then guards the hero
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith({"backfire", "brace"}, {"dummy"});
    Fight fine(catalog, setup);
    const std::vector<Event> hurt = choose(fine, Choice::play(0, NO_TARGET));
    CHECK(kindsOf(hurt) ==
          std::vector<EventKind>{EventKind::Played, EventKind::Damaged,
                                 EventKind::GuardGained,
                                 EventKind::Discarded});
    CHECK(fine.state().health == 40);
    CHECK(fine.state().guard == 4);

    // With only 10 health, the rest of it doesn't happen, but it still goes
    // on the discard pile, and FightLost comes last
    setup.health = 10;
    Fight fight(catalog, setup);
    const std::vector<Event> events = choose(fight, Choice::play(0, NO_TARGET));
    CHECK(kindsOf(events) ==
          std::vector<EventKind>{EventKind::Played, EventKind::Damaged,
                                 EventKind::Discarded, EventKind::FightLost});
    CHECK(fight.state().health == 0);
    CHECK(fight.state().guard == 0);
    CHECK(fight.state().over);
    CHECK_FALSE(fight.state().won);
    CHECK(fight.state().discardPile == std::vector<Card>{{"backfire", 0}});
    CHECK(fight.state().hand == std::vector<Card>{{"brace", 1}});
    CHECK(refuses(fight, Choice::play(0, NO_TARGET)));
    checkEventsAddUp(fight, setup);
}
