// Chapter 16's tests of starting a run and going down through it: newRun(),
// the setups checkRunSetup() passes and refuses, a run's start, the
// passages Path may take, the phase each kind of place puts a run in, and
// the choices each phase allows. The fights are in Chapter16FightTests.cpp,
// and each kind of place in the tests after it
#include <cstddef>   // std::size_t, for counting setups
#include <string>    // std::string, for ids
#include <utility>   // std::pair, for places and their phases
#include <vector>    // std::vector, for choices, events and maps
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;
using P = PlaceKind;

// One choice of every kind there is, each with a place 0 where it has one
static std::vector<Choice> everyKind()
{
    return {Choice::endTurn(),        Choice::play(0, 0),
            Choice::play(0, NO_TARGET), Choice::giveCard("brace"),
            Choice::setHealth(10, NO_TARGET), Choice::path(BOSS_COLUMN),
            Choice::takeCard(0),      Choice::skipCards(),
            Choice::rest(),           Choice::mend(0),
            Choice::trim(),           Choice::buyCard(0),
            Choice::buyFind(0),       Choice::leaveCard(0),
            Choice::moveOn(),         Choice::option(0),
            Choice::option(0, 0),     Choice::option(1)};
}

// The kinds of these choices that the run allows now, from everyKind()
static std::vector<ChoiceKind> allowedOf(const Run& run)
{
    std::vector<ChoiceKind> kinds;
    for (const Choice& choice : everyKind())
    {
        if (run.canApply(choice) &&
            (kinds.empty() || kinds.back() != choice.kind))
        {
            kinds.push_back(choice.kind);
        }
    }
    return kinds;
}

TEST_CASE("newRun() makes the design's start, from the tuning and the seed")
{
    const Catalog catalog = chapter16Catalog();
    const RunTuning tuning;
    const RunSetup setup =
        newRun(catalog, tuning, starterDeck(), 50, RUN_SEED, 1234);
    CHECK(setup.seed == RUN_SEED);
    CHECK(setup.fingerprint == 1234);
    CHECK(setup.tuning == tuning);
    CHECK(setup.map == makeMap(catalog, tuning.places, RUN_SEED));
    CHECK(setup.deck == starterDeck());
    CHECK(setup.health == 50);
    CHECK(setup.maxHealth == 50);
    CHECK(setup.lamp == 6);
    CHECK(setup.silver == 50);
    CHECK(setup.finds.empty());
    CHECK(setup.level == 0);
    CHECK(setup.column == 0);
    CHECK(setup.shuffleDeck);
    CHECK(checkRunSetup(catalog, setup) == "");

    // Each is the tuning's, or what it's given
    RunTuning other;
    other.lamp = 4;
    other.startingSilver = 0;
    const RunSetup changed =
        newRun(catalog, other, {"brace"}, 40, RUN_SEED + 1, 99);
    CHECK(changed.seed == RUN_SEED + 1);
    CHECK(changed.fingerprint == 99);
    CHECK(changed.deck == std::vector<std::string>{"brace"});
    CHECK(changed.health == 40);
    CHECK(changed.maxHealth == 40);
    CHECK(changed.lamp == 4);
    CHECK(changed.silver == 0);
    CHECK(changed.map == makeMap(catalog, other.places, RUN_SEED + 1));
}

TEST_CASE("A run starts above the map, in the Map phase, with RunStarted")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap());
    Run run(catalog, setup);
    const RunState& state = run.state();
    CHECK(state.phase == RunPhase::Map);
    CHECK(state.health == 50);
    CHECK(state.maxHealth == 50);
    CHECK(state.silver == 50);
    CHECK(state.lamp == 6);
    CHECK(state.deck == starterDeck());
    CHECK(state.finds.empty());
    CHECK(state.map == setup.map);
    CHECK(state.level == 0);
    CHECK(state.column == 0);
    CHECK(state.offer.empty());
    CHECK(state.stock == Stock{});
    CHECK(state.discovery.empty());
    CHECK(state.discoveries.empty());
    CHECK(state.seed == RUN_SEED);
    CHECK(runEventTexts(run.events(), true) ==
          std::vector<std::string>{"RunStarted"});
    CHECK(run.choices().empty());
    CHECK(run.fight() == nullptr);
    CHECK(run.seed() == RUN_SEED);

    // The hero's finds are the setup's, none of them broken
    RunSetup found = setup;
    found.finds = {"glowstone", "glowstone", "old_helmet"};
    Run other(catalog, found);
    CHECK(other.state().finds ==
          std::vector<Find>{{"glowstone"}, {"glowstone"}, {"old_helmet"}});
    checkRunEventsAddUp(other, found);
}

TEST_CASE("A test may start the hero at a place, where nothing happens")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Camp, P::Trader}));
    setup.level = 1;
    setup.column = BOSS_COLUMN;
    Run run(catalog, setup);
    CHECK(run.state().phase == RunPhase::Map);
    CHECK(run.state().level == 1);
    CHECK(run.state().column == BOSS_COLUMN);
    CHECK(runEventTexts(run.events()) ==
          std::vector<std::string>{"RunStarted"});

    // and it goes on from there, to the trader below the camp
    CHECK(chosen(run, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2"});
    CHECK(run.state().phase == RunPhase::Trader);
    CHECK(run.state().level == 2);
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("checkRunSetup() passes a setup a run can start from, and no other")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup good = runSetupWith(lineMap());
    CHECK(checkRunSetup(catalog, good) == "");
    RunSetup gridded = good;
    gridded.map = gridMap();
    gridded.level = 7;
    gridded.column = 4;
    CHECK(checkRunSetup(catalog, gridded) == "");

    std::vector<RunSetup> bad(16, good);
    bad[0].deck.push_back("no_such_card");
    bad[1].finds = {"no_such_find"};
    bad[2].maxHealth = 0;
    bad[2].health = 0;
    bad[3].health = 0;
    bad[4].health = 51;
    bad[5].lamp = -1;
    bad[6].lamp = MAX_LIGHT + 1;
    bad[7].silver = -1;
    bad[8].map = Map{};
    bad[9].map.places[0].encounter = "no_such_encounter";
    bad[10].map.places[0].encounter = "upper_pair";   // a hard fight's
    bad[11].map.places[0].next = {BOSS_COLUMN + 2};   // two columns over
    bad[12].map.places.erase(bad[12].map.places.begin() + 3);
    bad[13].map.places.pop_back();                    // no boss
    bad[14].level = 3;                                // no place there
    bad[15].level = BOSS_LEVEL;                       // at the boss
    bad[15].column = BOSS_COLUMN;
    for (std::size_t one = 0; one < bad.size(); ++one)
    {
        CAPTURE(one);
        CHECK_FALSE(checkRunSetup(catalog, bad[one]).empty());
    }

    // and an encounter whose enemies the catalog hasn't got
    Catalog ghosts = catalog;
    ghosts.encounters["upper_husk"].enemies = {"husk", "no_such_enemy"};
    CHECK_FALSE(checkRunSetup(ghosts, good).empty());
}

TEST_CASE("Path goes down only to a place the hero's place leads to")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(gridMap());
    Run run(catalog, setup);

    // From above the map, to any place on level 1
    for (int column = 0; column < COLUMNS; ++column)
    {
        CAPTURE(column);
        CHECK(run.canApply(Choice::path(column)));
    }
    CHECK(refuses(run, Choice::path(-1)));
    CHECK(refuses(run, Choice::path(COLUMNS)));
    CHECK(chosen(run, Choice::path(1)) == std::vector<std::string>{"Moved 1"});
    CHECK(run.state().level == 1);
    CHECK(run.state().column == 1);
    CHECK(run.state().phase == RunPhase::Fight);

    // and from there, only straight down, where its passage goes
    choose(run, Choice::play(0, 0));
    choose(run, Choice::skipCards());
    REQUIRE(run.state().phase == RunPhase::Map);
    CHECK(refuses(run, Choice::path(0)));
    CHECK(refuses(run, Choice::path(2)));
    CHECK(chosen(run, Choice::path(1)) == std::vector<std::string>{"Moved 1"});
    CHECK(run.state().level == 2);
    checkRunEventsAddUp(run, setup);

    // Three places on level 1 of the fork all lead to the one below them
    Run fork(catalog, runSetupWith(forkMap()));
    CHECK(refuses(fork, Choice::path(0)));
    CHECK(refuses(fork, Choice::path(4)));
    choose(fork, Choice::path(3));
    choose(fork, Choice::play(0, 0));
    choose(fork, Choice::skipCards());
    CHECK(refuses(fork, Choice::path(3)));
    CHECK(fork.canApply(Choice::path(BOSS_COLUMN)));
}

TEST_CASE("Each kind of place puts the run in its phase")
{
    const Catalog catalog = chapter16Catalog();
    const std::vector<std::pair<P, RunPhase>> places = {
        {P::Fight, RunPhase::Fight},     {P::HardFight, RunPhase::Fight},
        {P::Camp, RunPhase::Camp},       {P::Trader, RunPhase::Trader},
        {P::Discovery, RunPhase::Discovery}, {P::Cache, RunPhase::Map}};
    for (const auto& place : places)
    {
        CAPTURE(place.first);
        const RunSetup setup = runSetupWith(lineMap({place.first}));
        Run run(catalog, setup);
        const std::vector<std::string> events =
            chosen(run, Choice::path(BOSS_COLUMN));
        REQUIRE_FALSE(events.empty());
        CHECK(events[0] == "Moved 2");
        CHECK(run.state().phase == place.second);
        CHECK(run.state().level == 1);
        CHECK((run.fight() != nullptr) == (place.second == RunPhase::Fight));
        checkRunEventsAddUp(run, setup);
    }

    // and the boss is a fight too, below the last level
    RunSetup bottom = runSetupWith(lineMap());
    bottom.level = LEVELS;
    bottom.column = BOSS_COLUMN;
    Run run(catalog, bottom);
    CHECK(chosen(run, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2"});
    CHECK(run.state().level == BOSS_LEVEL);
    CHECK(run.state().phase == RunPhase::Fight);
    REQUIRE(run.fight() != nullptr);
    REQUIRE(run.fight()->state().enemies.size() == 1);
    CHECK(run.fight()->state().enemies[0].id == "dummy");
}

TEST_CASE("Each phase allows only its own choices")
{
    using K = ChoiceKind;
    const Catalog catalog = chapter16Catalog();
    RunSetup setup =
        runSetupWith(lineMap({P::Camp, P::Trader, P::Discovery, P::Fight}));
    setup.silver = 500;
    Catalog water = withOnlyDiscovery(catalog, "still_water");
    Run run(water, setup);
    CHECK(allowedOf(run) == std::vector<K>{K::Path});
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(allowedOf(run) == std::vector<K>{K::Rest, K::Mend, K::Trim});
    choose(run, Choice::rest());
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(allowedOf(run) == std::vector<K>{K::BuyCard, K::BuyFind,
                                           K::LeaveCard, K::MoveOn});
    choose(run, Choice::moveOn());
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(allowedOf(run) == std::vector<K>{K::Option});
    choose(run, Choice::option(1));
    choose(run, Choice::path(BOSS_COLUMN));

    // In a fight, the fight's, the dev screen's commands among them
    CHECK(allowedOf(run) ==
          std::vector<K>{K::EndTurn, K::Play, K::GiveCard, K::SetHealth});
    choose(run, Choice::play(0, 0));
    CHECK(allowedOf(run) == std::vector<K>{K::TakeCard, K::SkipCards});
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("No choice is allowed once the run is over")
{
    // Squeezing through with 6 health left loses the run
    const Catalog catalog = withOnlyDiscovery(chapter16Catalog(),
                                              "narrow_squeeze");
    RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    setup.health = 6;
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(chosen(run, Choice::option(0)) ==
          std::vector<std::string>{"HealthChanged -6", "RunLost"});
    CHECK(run.state().phase == RunPhase::Lost);
    CHECK(run.state().health == 0);
    for (const Choice& choice : everyKind())
    {
        CHECK(refuses(run, choice));
    }
    checkRunEventsAddUp(run, setup);
}
