// Our own tests of screen::enemyName(), which the game's enemy boxes and its
// list of what happened both call each enemy by, so the two agree on which
// one is which. Naming an enemy is the screens' job, so from Chapter 15 it's
// theirs alone, and these tests, which were the rules' copy's, in
// tests/engine, moved here with it
#include <cstddef>   // std::size_t, for places in the fight
#include <string>    // std::string, for ids and names
#include <vector>    // std::vector, for the enemies in a View
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/StarterFight.h"
#include "screen/EnemyName.h"
#include "../contracts/TestHelpers.h"

using namespace rules;
using screen::enemyName;

// A View of a fight against enemies with these ids, from left to right, all
// of them alive
static FightView viewOf(const std::vector<std::string>& ids)
{
    FightView view;
    for (const std::string& id : ids)
    {
        EnemyView enemy;
        enemy.id = id;
        enemy.health = 1;
        enemy.maxHealth = 1;
        view.enemies.push_back(enemy);
    }
    return view;
}

// What enemyName() calls each enemy in the View, from left to right
static std::vector<std::string> namesIn(const FightView& view,
                                        const Catalog& catalog)
{
    std::vector<std::string> names;
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        names.push_back(enemyName(view, static_cast<int>(place), catalog));
    }
    return names;
}

TEST_CASE("An enemy that's the only one of its kind is called by its name")
{
    const Catalog catalog = testCatalog();
    CHECK(namesIn(viewOf({"dummy"}), catalog) ==
          std::vector<std::string>{"Dummy"});
    CHECK(namesIn(viewOf({"husk", "dummy", "moth"}), catalog) ==
          std::vector<std::string>{"Husk", "Dummy", "Moth"});
}

TEST_CASE("Two of a kind are the left one and the right one")
{
    const Catalog catalog = testCatalog();
    CHECK(namesIn(viewOf({"moth", "moth"}), catalog) ==
          std::vector<std::string>{"left Moth", "right Moth"});

    // Only their own kind counts, so an enemy between them changes nothing
    CHECK(namesIn(viewOf({"moth", "husk", "moth"}), catalog) ==
          std::vector<std::string>{"left Moth", "Husk", "right Moth"});

    // A dead one keeps its place, so both keep their names
    FightView view = viewOf({"moth", "moth"});
    view.enemies[1].health = 0;
    CHECK(namesIn(view, catalog) ==
          std::vector<std::string>{"left Moth", "right Moth"});
}

TEST_CASE("More of a kind are numbered from the left")
{
    const Catalog catalog = testCatalog();
    CHECK(namesIn(viewOf({"moth", "dummy", "moth", "moth"}), catalog) ==
          std::vector<std::string>{"Moth 1", "Dummy", "Moth 2", "Moth 3"});
}

TEST_CASE("An enemy the catalog lacks is called by its id")
{
    const Catalog catalog = testCatalog();
    CHECK(namesIn(viewOf({"ghost"}), catalog) ==
          std::vector<std::string>{"ghost"});
    CHECK(namesIn(viewOf({"ghost", "ghost"}), catalog) ==
          std::vector<std::string>{"left ghost", "right ghost"});

    // and a place with no enemy by its number
    CHECK(enemyName(viewOf({"dummy"}), 1, catalog) == "Enemy 1");
    CHECK(enemyName(viewOf({"dummy"}), -1, catalog) == "Enemy -1");
}

TEST_CASE("The game's two Drip Bats are the left one and the right one")
{
    // The fight as the game starts it, from the real data
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    const FightSetup setup =
        starterFight(Foe::DripBats, data.tuning.startingDeck,
                     data.tuning.startingHealth, FIRST_FIGHT_SEED);
    REQUIRE(checkSetup(data.catalog, setup).empty());
    const Fight fight(data.catalog, setup);
    CHECK(namesIn(fight.view(), data.catalog) ==
          std::vector<std::string>{"left Drip Bat", "right Drip Bat"});
}
