// Chapter 8's tests of enemies.json: an enemy's fields, its id and health,
// its moves and their kinds, and its pattern, each broken in Test Enemy,
// which is put first in the real enemies.json, so the problems are all Test
// Enemy's. Each is checked with its file, its entry and docs/DATA.md's exact
// words
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for problems, moves and patterns
#include "content/Load.h"
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;
using content::Problem;

// The problems with this enemy first in the real enemies.json
static std::vector<Problem> problemsWith(const Fields& enemy)
{
    return loadWithEnemy(objectText(enemy)).problems;
}

// One problem with Test Enemy, whose entry is its id
static std::vector<Problem> testEnemyProblem(const std::string& what)
{
    return {{"enemies.json", "test_enemy", what}};
}

// These problems with Test Enemy, sorted, since their order is the code's
static std::vector<Problem> testEnemyProblems(
    const std::vector<std::string>& whats)
{
    std::vector<Problem> problems;
    for (const std::string& what : whats)
    {
        problems.push_back({"enemies.json", "test_enemy", what});
    }
    return sorted(problems);
}

// Jab with these effects instead, and this kind
static Fields jabWith(const std::string& kind,
                      const std::vector<std::string>& effects)
{
    return with(with(testMove(), "kind", "\"" + kind + "\""), "effects",
                listText(effects));
}

// Test Enemy whose one move is this, and whose pattern is ["jab"]
static Fields enemyWith(const Fields& move)
{
    return testEnemyWith({move}, {"jab"});
}

// The problem with a pattern that names this, as it's written, when it
// isn't one of Test Enemy's moves, or from Chapter 12, one of its chances
static std::string notNamed(const std::string& written)
{
    return "\"pattern\" names " + written +
           ", which isn't one of its moves or chances";
}

// The effects as JSON: damage to the hero, Guard for itself, and a Light lost
const std::string HIT = R"({"do": "damage", "amount": 2, "target": "hero"})";
const std::string SHIELD = R"({"do": "guard", "amount": 3, "target": "self"})";
const std::string DIM = R"({"do": "change_light", "amount": -1})";

TEST_CASE("Test Enemy breaks no rule, and loads with the real enemies")
{
    const Content loaded = loadWithEnemy(objectText(testEnemy()));
    CHECK(loaded.problems.empty());
    const EnemyDef* enemy = loaded.catalog.findEnemy("test_enemy");
    REQUIRE(enemy != nullptr);
    CHECK(enemy->name == "Test Enemy");
    CHECK(enemy->health == 12);
    REQUIRE(enemy->moves.size() == 1);
    CHECK(enemy->moves[0].id == "jab");
    CHECK(enemy->moves[0].name == "Jab");
    CHECK(enemy->moves[0].kind == MoveKind::Attack);
    CHECK(effectsText(enemy->moves[0].effects) == "damage 2 x1 at hero");
    CHECK(enemy->pattern == std::vector<std::string>{"jab"});
    CHECK(loaded.catalog.findEnemy("drip_bat") != nullptr);
}

TEST_CASE("An enemy has its five fields, and no others")
{
    CHECK(problemsWith(without(testEnemy(), "name")) ==
          testEnemyProblem(R"("name" is missing)"));
    CHECK(problemsWith(without(testEnemy(), "health")) ==
          testEnemyProblem(R"("health" is missing)"));
    CHECK(problemsWith(without(testEnemy(), "pattern")) ==
          testEnemyProblem(R"("pattern" is missing)"));
    CHECK(problemsWith(with(testEnemy(), "frenzy", "2")) ==
          testEnemyProblem(R"("frenzy" isn't a field of an enemy)"));
    CHECK(problemsWith(without(testEnemy(), "id")) ==
          std::vector<Problem>{{"enemies.json", "#1", R"("id" is missing)"}});

    // With no list of moves, its pattern can't be checked against them
    CHECK(problemsWith(without(testEnemy(), "moves")) ==
          testEnemyProblem(R"("moves" is missing)"));
}

TEST_CASE("An enemy's id is an id that no other enemy has")
{
    CHECK(problemsWith(with(testEnemy(), "id", R"("Test Enemy")")) ==
          std::vector<Problem>{
              {"enemies.json", "#1",
               R"("id" must be lowercase letters, digits and underscores, )"
               R"(starting with a letter, not "Test Enemy")"}});

    // Test Enemy goes first, so the real Drip Bat is the later of two
    CHECK(problemsWith(with(testEnemy(), "id", R"("drip_bat")")) ==
          std::vector<Problem>{
              {"enemies.json", "drip_bat",
               "an earlier enemy has the same id"}});
}

TEST_CASE("An enemy's name is some text, and its health from 1 to 999")
{
    CHECK(problemsWith(with(testEnemy(), "name", R"("")")) ==
          testEnemyProblem(R"("name" must be some text, not "")"));

    CHECK(problemsWith(with(testEnemy(), "health", "1")).empty());
    CHECK(problemsWith(with(testEnemy(), "health", "999")).empty());
    for (const std::string written : {"0", "-5", "1000", "12.5", R"("12")"})
    {
        CAPTURE(written);
        CHECK(problemsWith(with(testEnemy(), "health", written)) ==
              testEnemyProblem(R"("health" must be a whole number from 1 )"
                               "to 999, not " +
                               written));
    }
}

TEST_CASE("An enemy has at least one move, and each is an object")
{
    CHECK(problemsWith(with(testEnemy(), "moves", "{}")) ==
          testEnemyProblem(R"("moves" must be a list of moves, )"
                           "not an object"));

    // An empty list is a list, so the pattern is checked against it too
    CHECK(sorted(problemsWith(with(testEnemy(), "moves", "[]"))) ==
          testEnemyProblems(
              {R"("moves" must have at least one move)",
               notNamed(R"("jab")")}));

    CHECK(problemsWith(with(testEnemy(), "moves",
                            listText({objectText(testMove()), "5"}))) ==
          testEnemyProblem("move 2: must be an object, not 5"));
}

TEST_CASE("A move has its four fields, and no others")
{
    CHECK(problemsWith(enemyWith(without(testMove(), "name"))) ==
          testEnemyProblem(R"(move "jab": "name" is missing)"));
    CHECK(problemsWith(enemyWith(without(testMove(), "kind"))) ==
          testEnemyProblem(R"(move "jab": "kind" is missing)"));
    CHECK(problemsWith(enemyWith(without(testMove(), "effects"))) ==
          testEnemyProblem(R"(move "jab": "effects" is missing)"));
    CHECK(problemsWith(enemyWith(with(testMove(), "damage", "2"))) ==
          testEnemyProblem(R"(move "jab": "damage" isn't a field of a move)"));

    // A move with no id is named by its place, and the pattern's "jab" is
    // then no move's
    CHECK(sorted(problemsWith(enemyWith(without(testMove(), "id")))) ==
          testEnemyProblems(
              {R"(move 1: "id" is missing)",
               notNamed(R"("jab")")}));
}

TEST_CASE("A move's id is an id that none of its enemy's other moves has")
{
    // An id that isn't usable still counts for the pattern, as written
    const Fields capital = with(testMove(), "id", R"("Jab")");
    const std::string rule = R"(move 1: "id" must be lowercase letters, )"
                             "digits and underscores, starting with a "
                             R"(letter, not "Jab")";
    CHECK(problemsWith(testEnemyWith({capital}, {"Jab"})) ==
          testEnemyProblem(rule));
    CHECK(sorted(problemsWith(testEnemyWith({capital}, {"jab"}))) ==
          testEnemyProblems(
              {rule,
               notNamed(R"("jab")")}));

    // Two of its own moves can't share an id, but it may share one with
    // another enemy's move
    CHECK(problemsWith(testEnemyWith({testMove(), testMove()}, {"jab"})) ==
          testEnemyProblem(R"(move "jab": an earlier move has the same id)"));
    const Fields swoop = with(testMove(), "id", R"("swoop")");
    CHECK(problemsWith(testEnemyWith({swoop}, {"swoop"})).empty());
}

TEST_CASE("A move's name is some text, and its kind attack, guard or trick")
{
    CHECK(problemsWith(enemyWith(with(testMove(), "name", "7"))) ==
          testEnemyProblem(R"(move "jab": "name" must be some text, not 7)"));

    const std::string rule =
        R"(move "jab": "kind" must be attack, guard or trick, not )";
    for (const std::string written :
         {R"("special")", R"("Attack")", R"("skill")", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(enemyWith(with(testMove(), "kind", written))) ==
              testEnemyProblem(rule + written));
    }
}

TEST_CASE("A move's kind is the one its effects make it")
{
    // Damage makes an attack, even with Guard too. Guard and no damage
    // makes a guard move, and neither makes a trick, even with no effects
    CHECK(problemsWith(enemyWith(jabWith("attack", {SHIELD, HIT}))).empty());
    CHECK(problemsWith(enemyWith(jabWith("guard", {SHIELD}))).empty());
    CHECK(problemsWith(enemyWith(jabWith("guard", {SHIELD, DIM}))).empty());
    CHECK(problemsWith(enemyWith(jabWith("trick", {DIM}))).empty());
    CHECK(problemsWith(enemyWith(jabWith("trick", {}))).empty());

    const std::string attack =
        R"(move "jab": it has a damage effect, so "kind" must be attack, )";
    CHECK(problemsWith(enemyWith(jabWith("guard", {SHIELD, HIT}))) ==
          testEnemyProblem(attack + R"(not "guard")"));
    CHECK(problemsWith(enemyWith(jabWith("trick", {HIT}))) ==
          testEnemyProblem(attack + R"(not "trick")"));

    CHECK(problemsWith(enemyWith(jabWith("attack", {SHIELD}))) ==
          testEnemyProblem(R"(move "jab": it has a guard effect and no )"
                           R"(damage effect, so "kind" must be guard, )"
                           R"(not "attack")"));

    const std::string trick = R"(move "jab": it has no damage or guard )"
                              R"(effect, so "kind" must be trick, )";
    CHECK(problemsWith(enemyWith(jabWith("attack", {DIM}))) ==
          testEnemyProblem(trick + R"(not "attack")"));
    CHECK(problemsWith(enemyWith(jabWith("guard", {}))) ==
          testEnemyProblem(trick + R"(not "guard")"));

    // When an effect has a problem of its own, the kind isn't checked
    // against them, so the mistake is reported once
    const std::string wrong =
        R"({"do": "damage", "amount": -1, "target": "hero"})";
    CHECK(problemsWith(enemyWith(jabWith("guard", {wrong}))) ==
          testEnemyProblem(R"(move "jab", effect 1: "amount" must be a )"
                           "whole number from 0 to 999, not -1"));
}

TEST_CASE("A move's effects are effects, never aimed at the chosen enemy")
{
    CHECK(problemsWith(enemyWith(with(testMove(), "effects", HIT))) ==
          testEnemyProblem(R"(move "jab": "effects" must be a list of )"
                           "effects, not an object"));
    CHECK(problemsWith(enemyWith(with(testMove(), "effects", "[5]"))) ==
          testEnemyProblem(R"(move "jab", effect 1: must be an object, )"
                           "not 5"));

    // A move may aim at any target but the chosen enemy, which it hasn't
    // got. Self is the enemy making the move
    for (const std::string target :
         {"self", "all_enemies", "random_enemy", "hero"})
    {
        CAPTURE(target);
        const std::string aimed = R"({"do": "damage", "amount": 2, )"
                                  R"("target": ")" +
                                  target + "\"}";
        CHECK(problemsWith(enemyWith(jabWith("attack", {aimed}))).empty());
    }
    const std::string chosen =
        R"({"do": "damage", "amount": 2, "target": "chosen"})";
    CHECK(problemsWith(enemyWith(jabWith("attack", {chosen}))) ==
          testEnemyProblem(R"(move "jab", effect 1: "target" must be self, )"
                           R"(all_enemies, random_enemy or hero, )"
                           R"(not "chosen")"));

    // A move with no usable id is named by its place, effects and all
    const Fields capital = with(jabWith("attack", {HIT, chosen}), "id",
                                R"("Jab")");
    CHECK(sorted(problemsWith(testEnemyWith({capital}, {"Jab"}))) ==
          testEnemyProblems(
              {R"(move 1: "id" must be lowercase letters, digits and )"
               R"(underscores, starting with a letter, not "Jab")",
               R"(move 1, effect 2: "target" must be self, all_enemies, )"
               R"(random_enemy or hero, not "chosen")"}));
}

TEST_CASE("An enemy's pattern names its moves, as often as it likes")
{
    const Fields feint = jabWith("trick", {DIM});
    const Fields twoMoves = testEnemyWith(
        {testMove(), with(feint, "id", R"("feint")")}, {"feint", "jab"});
    CHECK(problemsWith(twoMoves).empty());
    CHECK(problemsWith(testEnemyWith({testMove()}, {"jab", "jab"})).empty());
    const Content loaded = loadWithEnemy(objectText(
        testEnemyWith({testMove(), with(feint, "id", R"("feint")")},
                      {"jab", "jab", "feint"})));
    CHECK(loaded.catalog.enemies.at("test_enemy").pattern ==
          std::vector<std::string>{"jab", "jab", "feint"});

    // From Chapter 12, a pattern may name chances too, so the words say so
    CHECK(problemsWith(with(testEnemy(), "pattern", R"("jab")")) ==
          testEnemyProblem(R"("pattern" must be a list of its moves' and )"
                           R"(chances' ids, not "jab")"));
    CHECK(problemsWith(with(testEnemy(), "pattern", "[]")) ==
          testEnemyProblem(
              R"("pattern" must name at least one move or chance)"));

    // Each id that isn't one of its moves is named once, however often it's
    // there, even if it's another enemy's move, and so is anything but text
    CHECK(sorted(problemsWith(
              with(testEnemy(), "pattern",
                   R"(["jab", "jbb", "jbb", "swoop", 1, null])"))) ==
          testEnemyProblems({notNamed(R"("jbb")"), notNamed(R"("swoop")"),
                             notNamed("1"), notNamed("null")}));
}
