// Our own tests of words::enemyName(), which the game's enemy boxes and its
// list of what happened both call each enemy by, so the two agree on which
// one is which, and from Chapter 19 of words::theEnemy(), which puts "the"
// before it in a sentence, but never twice. Naming an enemy was the
// screens' job from Chapter 15, and these tests, which were the rules'
// copy's, in tests/engine, moved here with it. From Chapter 28 the names are
// the words part's, which the runner's show says too, and the screens call
// them there, so these tests hold the words part's names, and the list of
// what happened, which names the enemies by them
#include <cstddef>   // std::size_t, for places in the fight
#include <string>    // std::string, for ids and names
#include <vector>    // std::vector, for the enemies in a View
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/StarterFight.h"
#include "words/Words.h"
#include "screen/EventText.h"
#include "../contracts/TestHelpers.h"

using namespace rules;
using words::enemyName;
using words::theEnemy;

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

// testCatalog() with The Unlit, a made-up enemy named as the design names
// the boss, with its "The"
static Catalog catalogWithUnlit()
{
    Catalog catalog = testCatalog();
    EnemyDef unlit = catalog.enemies.at("dummy");
    unlit.id = "unlit";
    unlit.name = "The Unlit";
    catalog.enemies["unlit"] = unlit;
    return catalog;
}

TEST_CASE("A name with its own The keeps it alone, and a sentence never "
          "doubles it")
{
    const Catalog catalog = catalogWithUnlit();
    const FightView alone = viewOf({"husk", "unlit"});
    CHECK(namesIn(alone, catalog) ==
          std::vector<std::string>{"Husk", "The Unlit"});
    CHECK(theEnemy(alone, 1, catalog) == "the Unlit");
    CHECK(theEnemy(alone, 1, catalog, true) == "The Unlit");
    CHECK(theEnemy(alone, 0, catalog) == "the Husk");
    CHECK(theEnemy(alone, 0, catalog, true) == "The Husk");

    // Which one it is takes the place of its The
    const FightView two = viewOf({"unlit", "unlit"});
    CHECK(namesIn(two, catalog) ==
          std::vector<std::string>{"left Unlit", "right Unlit"});
    CHECK(theEnemy(two, 1, catalog, true) == "The right Unlit");
    CHECK(namesIn(viewOf({"unlit", "unlit", "unlit"}), catalog) ==
          std::vector<std::string>{"Unlit 1", "Unlit 2", "Unlit 3"});

    // and the sentences that name it say "the" once
    Event played;
    played.kind = EventKind::Played;
    played.who = 1;
    played.card = Card{"pick_swing", 0};
    CHECK(screen::eventText(played, alone, catalog) ==
          "You play Pick Swing at the Unlit");
    Event set;
    set.kind = EventKind::HealthSet;
    set.who = 1;
    set.amount = 5;
    CHECK(screen::eventText(set, alone, catalog) ==
          "The dev screen sets the Unlit's health to 5");
    Event died;
    died.kind = EventKind::Died;
    died.who = 1;
    const std::string dies = screen::eventText(died, alone, catalog);
    CHECK(dies.rfind("The Unlit", 0) == 0);
    CHECK(dies.find("The The") == std::string::npos);
}