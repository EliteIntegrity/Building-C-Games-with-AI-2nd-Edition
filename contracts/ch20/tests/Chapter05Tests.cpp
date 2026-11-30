// Chapter 5's tests: a fight that does nothing yet but take turns
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// A setup against one dummy, which never moves
static FightSetup oneDummy()
{
    FightSetup setup;
    setup.enemies = {"dummy"};
    return setup;
}

TEST_CASE("The starting catalog has the Pale Crawler")
{
    Catalog catalog = starterCatalog();
    const EnemyDef* crawler = catalog.findEnemy("pale_crawler");
    REQUIRE(crawler != nullptr);
    CHECK(crawler->name == "Pale Crawler");
    CHECK(crawler->health == 24);
    CHECK(catalog.findEnemy("no_such_enemy") == nullptr);
}

TEST_CASE("checkSetup() names a missing or unknown enemy")
{
    Catalog catalog = testCatalog();
    CHECK(checkSetup(catalog, oneDummy()).empty());

    FightSetup none;
    CHECK_FALSE(checkSetup(catalog, none).empty());

    FightSetup unknown;
    unknown.enemies = {"no_such_enemy"};
    CHECK_FALSE(checkSetup(catalog, unknown).empty());
}

TEST_CASE("A fight starts on turn 1, against its enemies")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, oneDummy());

    CHECK(fight.state().turn == 1);
    CHECK(fight.state().health == 50);
    CHECK_FALSE(fight.state().over);
    REQUIRE(fight.state().enemies.size() == 1);
    CHECK(fight.state().enemies[0].id == "dummy");
    CHECK(fight.state().enemies[0].health == 20);

    REQUIRE(fight.events().size() >= 2);
    CHECK(fight.events()[0].kind == EventKind::FightStarted);
    CHECK(fight.events()[1].kind == EventKind::TurnStarted);
    CHECK(fight.events()[1].amount == 1);
}

TEST_CASE("Ending the turn starts the next one")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, oneDummy());

    REQUIRE(fight.canApply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().turn == 2);
    CHECK(lastEvent(fight, EventKind::TurnEnded) != nullptr);
    const Event* started = lastEvent(fight, EventKind::TurnStarted);
    REQUIRE(started != nullptr);
    CHECK(started->amount == 2);
}

TEST_CASE("Every allowed choice is kept, in order")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, oneDummy());

    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.choices() ==
          std::vector<Choice>{Choice::endTurn(), Choice::endTurn()});
}
