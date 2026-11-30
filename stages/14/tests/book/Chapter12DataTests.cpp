// Chapter 12's tests of what the data files hold: the upper caves'
// enemies, then the loader reading chances, rules and calls, and refusing
// what the format doesn't allow
#include <string>    // std::string, for the data's text
#include <vector>    // std::vector, for patterns
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "content/Load.h"

using namespace rules;

TEST_CASE("The upper caves' enemies in the data only cycle")
{
    Catalog catalog = starterCatalog();
    for (const char* id : {"pale_crawler", "drip_bat"})
    {
        const EnemyDef* enemy = catalog.findEnemy(id);
        REQUIRE_MESSAGE(enemy != nullptr, id);
        CHECK(enemy->chances.empty());
        CHECK(enemy->rules.empty());
    }
}

// The JSON below is in our format, which says the same things as the book's
// in other words. Our cards.json and enemies.json are each a list, where the
// book's are an object that holds one. Ours writes out the target of each
// damage and guard, where the book's may leave it out: a card's damage then
// goes to the chosen enemy, a move's to the hero, and a guard to self. Ours
// names the rule for the Dark "in_dark", for the book's "dark". And ours
// needs every pick's "weight", where the book's may leave it out, for 1
static const std::string CARDS = R"([
  { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
    "cost": 1, "text": "Deal 1 damage.",
    "effects": [ { "do": "damage", "amount": 1,
                   "target": "chosen" } ] } ])";

static const std::string DECK =
    R"({ "startingHealth": 30, "startingDeck": [ "jab" ] })";

// Loads one enemy's JSON, with a jab and a deck of it, and returns what
// the loader thought
static content::Content loadEnemy(const std::string& enemy)
{
    return content::loadText(CARDS, R"([ )" + enemy + " ]", DECK);
}

// An eel with two moves, ready for a pattern, chances and rules
static const std::string EEL = R"({ "id": "eel", "name": "Eel",
  "health": 30,
  "moves": [
    { "id": "bite", "name": "Bite", "kind": "attack",
      "effects": [ { "do": "damage", "amount": 4, "target": "hero" } ] },
    { "id": "coil", "name": "Coil", "kind": "guard",
      "effects": [ { "do": "guard", "amount": 6, "target": "self" } ] } ], )";

TEST_CASE("Chances and rules load from the JSON")
{
    content::Content loaded = loadEnemy(EEL + R"(
      "chances": [ { "id": "bite_or_coil",
        "picks": [ { "move": "bite", "weight": 3 },
                   { "move": "coil", "weight": 1 } ] } ],
      "pattern": [ "bite", "bite_or_coil" ],
      "rules": [ { "when": "in_dark", "move": "coil" } ] })");
    REQUIRE(loaded.problems.empty());
    const EnemyDef* eel = loaded.catalog.findEnemy("eel");
    REQUIRE(eel != nullptr);
    CHECK(eel->pattern == std::vector<std::string>{"bite", "bite_or_coil"});
    const ChanceDef* chance = findChance(*eel, "bite_or_coil");
    REQUIRE(chance != nullptr);
    REQUIRE(chance->picks.size() == 2);
    CHECK(chance->picks[0].move == "bite");
    CHECK(chance->picks[0].weight == 3);
    // The weight is written out above, as ours needs, so this reads it. The
    // book's leaves it out, and checks that a pick's weight is then 1
    CHECK(chance->picks[1].weight == 1);
    REQUIRE(eel->rules.size() == 1);
    CHECK(eel->rules[0].when == When::InDark);
    CHECK(eel->rules[0].move == "coil");
}

// An eel whose pattern is one chance, with these picks
static content::Content eelPicking(const std::string& picks)
{
    return loadEnemy(EEL + R"( "pattern": [ "maybe" ],
      "chances": [ { "id": "maybe", "picks": )" + picks + " } ] }");
}

// Our DATA.md needs a chance to have at least two picks, weighted 1 to 99,
// as the book's does: ours took the book's rule once this test found the
// two differed. Every pick here has its weight, as ours needs, so that each
// is refused, or not, for what the check is about. Left out, the weight
// alone would be refused in ours, whatever else the picks had
TEST_CASE("A chance needs two picks, each a move with a weight of 1 to 99")
{
    CHECK(eelPicking(R"([ { "move": "bite", "weight": 99 },
                          { "move": "coil", "weight": 1 } ])")
              .problems.empty());
    CHECK_FALSE(eelPicking(R"([ { "move": "bite", "weight": 1 } ])")
                    .problems.empty());
    CHECK_FALSE(eelPicking(R"([ { "move": "bite", "weight": 1 },
                                { "move": "lunge", "weight": 1 } ])")
                    .problems.empty());
    CHECK_FALSE(eelPicking(R"([ { "move": "bite", "weight": 0 },
                                { "move": "coil", "weight": 1 } ])")
                    .problems.empty());
    CHECK_FALSE(eelPicking(R"([ { "move": "bite", "weight": 100 },
                                { "move": "coil", "weight": 1 } ])")
                    .problems.empty());
    CHECK_FALSE(eelPicking(R"([ { "move": "maybe", "weight": 1 },
                                { "move": "coil", "weight": 1 } ])")
                    .problems.empty());
}

TEST_CASE("A chance can't have the id of one of the enemy's moves")
{
    content::Content loaded = loadEnemy(EEL + R"( "pattern": [ "bite" ],
      "chances": [ { "id": "bite",
        "picks": [ { "move": "bite", "weight": 1 },
                   { "move": "coil", "weight": 1 } ] } ] })");
    CHECK_FALSE(loaded.problems.empty());
}

TEST_CASE("A rule needs a condition the format knows, and a move it has")
{
    CHECK(loadEnemy(EEL + R"( "pattern": [ "bite" ],
      "rules": [ { "when": "alone", "move": "coil" } ] })")
              .problems.empty());
    CHECK_FALSE(loadEnemy(EEL + R"( "pattern": [ "bite" ],
      "rules": [ { "when": "sometimes", "move": "coil" } ] })")
                    .problems.empty());
    CHECK_FALSE(loadEnemy(EEL + R"( "pattern": [ "bite" ],
      "rules": [ { "when": "alone", "move": "flee" } ] })")
                    .problems.empty());
}

// Ours keeps its own rule, that a card may call enemies in, as an enemy's
// move or trigger may, where the book's lets only an enemy. The design
// leaves it open, since its fixed list of effects doesn't say who may use
// which, and ours lets every holder have any of them. So this fails once,
// at its last check
TEST_CASE("Only an enemy can call enemies in, and only ones the data has" *
          doctest::expected_failures(1))
{
    std::string calling = R"({ "id": "eel", "name": "Eel", "health": 30,
      "moves": [ { "id": "call", "name": "Call", "kind": "trick",
        "effects": [ { "do": "summon", "enemy": "eel", "amount": 2 } ] } ],
      "pattern": [ "call" ] })";
    CHECK(loadEnemy(calling).problems.empty());

    std::string ghostly = calling;
    ghostly.replace(ghostly.find("\"enemy\": \"eel\""), 14,
                    "\"enemy\": \"ghost\"");
    CHECK_FALSE(loadEnemy(ghostly).problems.empty());

    content::Content card = content::loadText(R"([
      { "id": "jab", "name": "Jab", "kind": "skill", "rarity": "common",
        "cost": 1, "text": "Call 1 Eel.",
        "effects": [ { "do": "summon", "enemy": "eel",
                       "amount": 1 } ] } ])",
        R"([ )" + calling + " ]", DECK);
    CHECK_FALSE(card.problems.empty());
}
