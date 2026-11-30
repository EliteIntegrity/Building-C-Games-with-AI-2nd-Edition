// Chapter 12's tests of plans: each enemy plans its move as the hero's turn
// starts, its intention shows the plan, and it keeps the plan until it
// moves. Chances are in Chapter12ChanceTests.cpp, rules in
// Chapter12RuleTests.cpp and calling in Chapter12CallTests.cpp
#include <cstddef>   // std::size_t, for counting turns
#include <optional>  // std::nullopt, for what an intention leaves out
#include <string>    // std::string, for ids and describe()
#include <vector>    // std::vector, for decks, plans and events
#include "doctest/doctest.h"
#include "Chapter12Helpers.h"

using namespace rules;
using Plans = std::vector<std::string>;

TEST_CASE("Each enemy plans as the first turn starts, which makes no event")
{
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("brace", 10),
                                       {"pale_crawler", "dummy", "brute"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"bite", "", "smash"});

    std::vector<EventKind> kinds = {EventKind::FightStarted,
                                    EventKind::TurnStarted,
                                    EventKind::StaminaChanged};
    kinds.insert(kinds.end(), 5, EventKind::Drew);
    CHECK(kindsOf(fight.events()) == kinds);
    CHECK(fight.state().fightStream.used() == 0);

    // The intentions show the plans, and the dummy, which never moves, has
    // none
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 6, .move = "bite"});
    CHECK(fight.seenIntention(1) == Intention{});
    CHECK(fight.seenIntention(2) ==
          Intention{.kind = MoveKind::Attack, .amount = 10, .move = "smash"});
    CHECK(fight.view().enemies[2].intention == fight.seenIntention(2));
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The move planned is the move made, and then the next is planned")
{
    // The Crawler's place moves on as it moves, and not as it plans
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith({}, {"pale_crawler"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"bite"});
    CHECK(fight.state().enemies[0].patternPlace == 0);

    const Plans made = {"bite", "bite", "hunker", "bite", "bite", "hunker"};
    const Plans next = {"bite", "hunker", "bite", "bite", "hunker", "bite"};
    const std::vector<int> places = {1, 2, 0, 1, 2, 0};
    for (std::size_t turn = 0; turn < made.size(); ++turn)
    {
        CAPTURE(turn);
        const std::vector<Event> events = choose(fight, Choice::endTurn());
        CHECK(movesOf(catalog, fight, events) == Plans{"0:" + made[turn]});
        CHECK(plansOf(fight) == Plans{next[turn]});
        CHECK(fight.state().enemies[0].patternPlace == places[turn]);
    }

    // A pattern of moves draws no random number
    CHECK(fight.state().fightStream.used() == 0);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A plan is spent as its enemy moves, and kept until it does")
{
    // The brute's Smash beats the hero, so the Crawler never moves. The
    // brute's plan is spent, and the Crawler still has its own
    const Catalog catalog = chapter12Catalog();
    FightSetup setup = setupWith({}, {"brute", "pale_crawler"});
    setup.health = 10;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.state().over);
    CHECK(plansOf(fight) == Plans{"", "bite"});
    CHECK(fight.seenIntention(0) == Intention{});
    CHECK(fight.seenIntention(1) ==
          Intention{.kind = MoveKind::Attack, .amount = 6, .move = "bite"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("An enemy that dies loses its plan, and won't move")
{
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup =
        setupWith(copies("pick_swing", 10), {"moth", "pale_crawler"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"dive", "bite"});

    // Two Pick Swings kill the moth's 8
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.state().enemies[0].health == 0);
    CHECK(plansOf(fight) == Plans{"", "bite"});
    CHECK(fight.seenIntention(0) == Intention{});
    CHECK_FALSE(fight.view().enemies[0].intention.acts);
    CHECK(movesOf(catalog, fight, choose(fight, Choice::endTurn())) ==
          Plans{"1:bite"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("An enemy keeps its plan whatever the hero does, and shows it now")
{
    // Rattled, the brute still smashes as it planned, and its intention
    // counts the Shaken as things are now, and from Chapter 14, has it
    // among its parts
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup =
        setupWith({"rattle", "brace", "brace", "brace", "brace"}, {"brute"});
    Fight fight(catalog, setup);
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack, .amount = 10, .move = "smash"});
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(plansOf(fight) == Plans{"smash"});
    CHECK(fight.seenIntention(0) ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 8,
                    .parts = {basePart(10), statusPart(Status::Shaken, -2)},
                    .move = "smash"});
    CHECK(eventTexts(choose(fight, Choice::endTurn()),
                     {EventKind::EnemyMoved, EventKind::Damaged}) ==
          std::vector<std::string>{"EnemyMoved @0 0", "Damaged 8"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Whether an enemy will move shows whatever the Light")
{
    // In the Dark, the Crawler and the moth show that they'll move, and the
    // dummy that it won't. In the Dim, the kind shows too
    const Catalog catalog = chapter12Catalog();
    FightSetup setup = setupWith({}, {"pale_crawler", "dummy", "moth"});
    setup.light = 0;
    Fight dark(catalog, setup);
    CHECK(dark.seenIntention(0) == Intention{.acts = true});
    CHECK(dark.seenIntention(1) == Intention{});
    CHECK(dark.seenIntention(2) == Intention{.acts = true});
    CHECK(dark.view().enemies[0].intention == Intention{.acts = true});

    setup.light = 2;
    Fight dim(catalog, setup);
    CHECK(dim.seenIntention(0) == Intention{MoveKind::Attack, std::nullopt});
    CHECK(dim.seenIntention(0).acts);
    CHECK(dim.seenIntention(1) == Intention{});
}

TEST_CASE("An intention acts when its kind shows, unless it says otherwise")
{
    CHECK_FALSE(Intention{}.acts);
    CHECK(Intention{MoveKind::Attack, 6}.acts);
    CHECK(Intention{MoveKind::Trick, std::nullopt}.acts);
    CHECK_FALSE(Intention{.acts = true}.kind.has_value());
    CHECK(Intention{.acts = true} != Intention{});
}

TEST_CASE("A chance's pick is made once, however often the plan is seen")
{
    // From seed 0, the Gambler's Whim picks Cover as the first turn starts
    const Catalog catalog = chapter12Catalog();
    const FightSetup setup = setupWith(copies("brace", 10), {"gambler"});
    Fight fight(catalog, setup);
    CHECK(plansOf(fight) == Plans{"cover"});
    CHECK(fight.state().fightStream.used() == 1);
    const Intention cover{.kind = MoveKind::Guard,
                          .amount = 5,
                          .move = "cover"};
    for (int look = 0; look < 3; ++look)
    {
        CHECK(fight.seenIntention(0) == cover);
        CHECK(fight.view().enemies[0].intention == cover);
    }
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(plansOf(fight) == Plans{"cover"});
    CHECK(fight.state().fightStream.used() == 1);
    CHECK(movesOf(catalog, fight, choose(fight, Choice::endTurn())) ==
          Plans{"0:cover"});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("describe() tells apart states that differ in Chapter 12's things")
{
    const Catalog catalog = chapter12Catalog();
    Fight fight(catalog, setupWith(copies("brace", 10),
                                   {"pale_crawler", "dummy"}));
    const FightState state = fight.state();
    REQUIRE(state.enemies[0].planned == "bite");
    REQUIRE(state.enemies[1].planned.empty());
    const std::string text = state.describe();
    CHECK(fight.state().describe() == text);   // a copy reads the same

    // Each of these differs from the fight in one thing, and the last two
    // only in the order their rules acted
    std::vector<FightState> changed(8, state);
    changed[0].enemies[0].planned = "hunker";
    changed[1].enemies[0].planned.clear();
    changed[2].enemies[1].planned = "bite";
    changed[3].enemies[0].rulesUsed = {0};
    changed[4].enemies[1].rulesUsed = {0};
    changed[5].enemies.push_back(Enemy{"rat", 6, 6});
    changed[6].enemies[0].rulesUsed = {0, 1};
    changed[7].enemies[0].rulesUsed = {1, 0};
    for (std::size_t i = 0; i < changed.size(); ++i)
    {
        CAPTURE(i);
        CHECK(changed[i].describe() != text);
    }
    CHECK(changed[6].describe() != changed[7].describe());
}
