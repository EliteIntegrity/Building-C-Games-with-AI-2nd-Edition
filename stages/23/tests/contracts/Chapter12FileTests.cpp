// Chapter 12's tests of an enemy's new fields in enemies.json: its chances,
// with their picks, and its rules, and a pattern that names chances. Each
// is broken in Test Enemy, put first in the real enemies.json, and each
// problem is checked with its file, its entry and docs/DATA.md's exact
// words. The summon effect is in Chapter12EffectFieldTests.cpp
#include <string>    // std::string, for JSON as text
#include <utility>   // std::pair, for words and what they load as
#include <vector>    // std::vector, for problems, chances and rules
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter12Helpers.h"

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

// Feint, a move for Test Enemy: a trick that does nothing
static Fields feint()
{
    return {{"id", R"("feint")"},
            {"name", R"("Feint")"},
            {"kind", R"("trick")"},
            {"effects", "[]"}};
}

// A pick of this move, as it's written, with this weight
static Fields pickOf(const std::string& move, const std::string& weight)
{
    return {{"move", move}, {"weight", weight}};
}

// The chance Flurry with these picks
static Fields flurryWith(const std::vector<Fields>& picks)
{
    std::vector<std::string> list;
    for (const Fields& pick : picks)
    {
        list.push_back(objectText(pick));
    }
    return {{"id", R"("flurry")"}, {"picks", listText(list)}};
}

// The chance Flurry, which picks Jab with the weight 2, and Feint with 1
static Fields flurry()
{
    return flurryWith({pickOf(R"("jab")", "2"), pickOf(R"("feint")", "1")});
}

// A rule with this when and move, each as it's written
static Fields ruleOf(const std::string& when, const std::string& move)
{
    return {{"when", when}, {"move", move}};
}

// Test Enemy with Jab and Feint, these chances, and the pattern Flurry and
// then Jab
static Fields chancyWith(const std::vector<Fields>& chances)
{
    std::vector<std::string> list;
    for (const Fields& chance : chances)
    {
        list.push_back(objectText(chance));
    }
    return with(testEnemyWith({testMove(), feint()}, {"flurry", "jab"}),
                "chances", listText(list));
}

// That Test Enemy with Flurry, and these rules
static Fields rulyWith(const std::vector<Fields>& rules)
{
    std::vector<std::string> list;
    for (const Fields& rule : rules)
    {
        list.push_back(objectText(rule));
    }
    return with(chancyWith({flurry()}), "rules", listText(list));
}

TEST_CASE("An enemy's chances and rules load as the rules' own")
{
    const Content loaded = loadWithEnemy(objectText(rulyWith(
        {ruleOf(R"("alone")", R"("feint")"),
         ruleOf(R"("health_below_half")", R"("flurry")"),
         ruleOf(R"("in_dark")", R"("jab")")})));
    REQUIRE(loaded.problems.empty());
    const EnemyDef& enemy = loaded.catalog.enemies.at("test_enemy");
    CHECK(enemy.chances ==
          std::vector<ChanceDef>{{"flurry", {{"jab", 2}, {"feint", 1}}}});
    CHECK(enemy.rules ==
          std::vector<RuleDef>{{When::Alone, "feint"},
                               {When::HealthBelowHalf, "flurry"},
                               {When::InDark, "jab"}});
    CHECK(enemy.pattern == std::vector<std::string>{"flurry", "jab"});

    // Left out or empty, there are none
    const Content plain = loadWithEnemy(objectText(testEnemy()));
    REQUIRE(plain.problems.empty());
    CHECK(plain.catalog.enemies.at("test_enemy").chances.empty());
    CHECK(plain.catalog.enemies.at("test_enemy").rules.empty());
    const Content empty = loadWithEnemy(objectText(
        with(with(testEnemy(), "chances", "[]"), "rules", "[]")));
    REQUIRE(empty.problems.empty());
    CHECK(empty.catalog.enemies.at("test_enemy").chances.empty());
    CHECK(empty.catalog.enemies.at("test_enemy").rules.empty());
}

TEST_CASE("An enemy's chances and rules are lists of objects")
{
    CHECK(problemsWith(with(testEnemy(), "chances", "2")) ==
          testEnemyProblem(R"("chances" must be a list of chances, not 2)"));
    CHECK(problemsWith(with(testEnemy(), "chances", "{}")) ==
          testEnemyProblem(R"("chances" must be a list of chances, )"
                           "not an object"));
    CHECK(problemsWith(with(testEnemy(), "rules", R"("alone")")) ==
          testEnemyProblem(R"("rules" must be a list of rules, not "alone")"));
    CHECK(problemsWith(with(testEnemy(), "chances", "[5]")) ==
          testEnemyProblem("chance 1: must be an object, not 5"));
    CHECK(problemsWith(with(testEnemy(), "rules", "[null]")) ==
          testEnemyProblem("rule 1: must be an object, not null"));
}

TEST_CASE("A chance has its id and its picks, and no other fields")
{
    // With no id, it's named by its place, and the pattern's Flurry is then
    // no chance's
    CHECK(sorted(problemsWith(chancyWith({without(flurry(), "id")}))) ==
          testEnemyProblems(
              {R"(chance 1: "id" is missing)",
               R"("pattern" names "flurry", which isn't one of its moves )"
               "or chances"}));
    CHECK(problemsWith(chancyWith({without(flurry(), "picks")})) ==
          testEnemyProblem(R"(chance "flurry": "picks" is missing)"));
    CHECK(problemsWith(chancyWith({with(flurry(), "weight", "2")})) ==
          testEnemyProblem(
              R"(chance "flurry": "weight" isn't a field of a chance)"));
}

TEST_CASE("A chance's id is one that none of its enemy's moves or chances has")
{
    // An id that isn't usable still counts for the pattern, as written
    const Fields capital = with(flurry(), "id", R"("Flurry")");
    CHECK(problemsWith(with(chancyWith({capital}), "pattern",
                            R"(["Flurry", "jab"])")) ==
          testEnemyProblem(R"(chance 1: "id" must be lowercase letters, )"
                           "digits and underscores, starting with a "
                           R"(letter, not "Flurry")"));

    // It can't be one of its moves' ids, or an earlier chance's, but it
    // may be another enemy's move's
    CHECK(problemsWith(with(chancyWith({with(flurry(), "id", R"("feint")")}),
                            "pattern", R"(["jab"])")) ==
          testEnemyProblem(R"(chance "feint": a move has the same id)"));
    CHECK(problemsWith(chancyWith({flurry(), flurry()})) ==
          testEnemyProblem(
              R"(chance "flurry": an earlier chance has the same id)"));
    CHECK(problemsWith(with(chancyWith({with(flurry(), "id", R"("swoop")")}),
                            "pattern", R"(["swoop", "jab"])"))
              .empty());
}

TEST_CASE("A chance has at least two picks, each with a move and a weight")
{
    // A second pick, Feint with the weight 1, beside the one being checked
    const Fields feintPick = pickOf(R"("feint")", "1");
    CHECK(problemsWith(chancyWith({with(flurry(), "picks", "{}")})) ==
          testEnemyProblem(R"(chance "flurry": "picks" must be a list of )"
                           "picks, not an object"));
    CHECK(problemsWith(chancyWith({with(flurry(), "picks", "[]")})) ==
          testEnemyProblem(
              R"(chance "flurry": "picks" must have at least two picks)"));
    CHECK(problemsWith(chancyWith({with(
              flurry(), "picks",
              listText({objectText(pickOf(R"("jab")", "2")), "5"}))})) ==
          testEnemyProblem(R"(chance "flurry", pick 2: must be an object, )"
                           "not 5"));
    CHECK(problemsWith(chancyWith({flurryWith(
              {without(pickOf(R"("jab")", "2"), "move"), feintPick})})) ==
          testEnemyProblem(R"(chance "flurry", pick 1: "move" is missing)"));
    CHECK(problemsWith(chancyWith({flurryWith(
              {without(pickOf(R"("jab")", "2"), "weight"), feintPick})})) ==
          testEnemyProblem(
              R"(chance "flurry", pick 1: "weight" is missing)"));
    CHECK(problemsWith(chancyWith({flurryWith(
              {with(pickOf(R"("jab")", "2"), "times", "2"), feintPick})})) ==
          testEnemyProblem(
              R"(chance "flurry", pick 1: "times" isn't a field of a pick)"));

    // One pick isn't enough, since a chance with one would always make the
    // same move, which the move itself says more simply. A move may be
    // picked more than once
    CHECK(problemsWith(chancyWith({flurryWith({pickOf(R"("jab")", "5")})})) ==
          testEnemyProblem(
              R"(chance "flurry": "picks" must have at least two picks)"));
    CHECK(problemsWith(chancyWith({flurryWith(
              {pickOf(R"("jab")", "1"), pickOf(R"("jab")", "3")})}))
              .empty());
}

TEST_CASE("A pick's move is one of its enemy's moves, its weight 1 to 99")
{
    // Not a chance, and not another enemy's move. Each chance here has a
    // second pick, Feint with the weight 1, so it has the two it needs
    const Fields feintPick = pickOf(R"("feint")", "1");
    const std::string rule = R"(chance "flurry", pick 1: "move" must be )"
                             "the id of one of its moves, not ";
    for (const std::string written :
         {R"("flurry")", R"("swoop")", R"("Jab")", "5", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(chancyWith(
                  {flurryWith({pickOf(written, "2"), feintPick})})) ==
              testEnemyProblem(rule + written));
    }

    for (const std::string weight : {"1", "99"})
    {
        CAPTURE(weight);
        CHECK(problemsWith(chancyWith(
                  {flurryWith({pickOf(R"("jab")", weight), feintPick})}))
                  .empty());
    }
    const std::vector<Wrong> wrong = {{"0", "0"},
                                      {"-1", "-1"},
                                      {"100", "100"},
                                      {"2.5", "2.5"},
                                      {R"("2")", R"("2")"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(chancyWith({flurryWith(
                  {pickOf(R"("jab")", value.written), feintPick})})) ==
              testEnemyProblem(R"(chance "flurry", pick 1: "weight" must )"
                               "be a whole number from 1 to 99, not " +
                               value.shown));
    }

    // With no list of moves, no pick's move can be judged, nor the pattern
    CHECK(problemsWith(with(chancyWith({flurry()}), "moves", "{}")) ==
          testEnemyProblem(R"("moves" must be a list of moves, )"
                           "not an object"));
}

TEST_CASE("A pattern may name its chances, but nothing else that's not a move")
{
    CHECK(problemsWith(with(chancyWith({flurry()}), "pattern",
                            R"(["flurry", "jab", "flurry"])"))
              .empty());
    CHECK(problemsWith(with(chancyWith({flurry()}), "pattern",
                            R"(["flury", "jab"])")) ==
          testEnemyProblem(R"("pattern" names "flury", which isn't one of )"
                           "its moves or chances"));

    // With no list of chances, the pattern can't be judged
    CHECK(problemsWith(with(with(chancyWith({flurry()}), "chances", "5"),
                            "pattern", R"(["nope"])")) ==
          testEnemyProblem(R"("chances" must be a list of chances, not 5)"));
}

TEST_CASE("A rule has its when and its move, and no other fields")
{
    const Fields alone = ruleOf(R"("alone")", R"("feint")");
    CHECK(problemsWith(rulyWith({without(alone, "when")})) ==
          testEnemyProblem(R"(rule 1: "when" is missing)"));
    CHECK(problemsWith(rulyWith({without(alone, "move")})) ==
          testEnemyProblem(R"(rule 1: "move" is missing)"));
    CHECK(problemsWith(rulyWith({with(alone, "id", R"("howl")")})) ==
          testEnemyProblem(R"(rule 1: "id" isn't a field of a rule)"));
    CHECK(problemsWith(rulyWith({alone, ruleOf(R"("alone")", R"("nap")")})) ==
          testEnemyProblem(R"(rule 2: "move" must be the id of one of its )"
                           R"(moves or chances, not "nap")"));
}

TEST_CASE("A rule's when is one of the three, and its move a move or chance")
{
    const std::vector<std::pair<std::string, When>> words = {
        {"health_below_half", When::HealthBelowHalf},
        {"alone", When::Alone},
        {"in_dark", When::InDark}};
    for (const auto& word : words)
    {
        CAPTURE(word.first);
        const Content loaded = loadWithEnemy(objectText(
            rulyWith({ruleOf("\"" + word.first + "\"", R"("feint")")})));
        REQUIRE(loaded.problems.empty());
        CHECK(loaded.catalog.enemies.at("test_enemy").rules ==
              std::vector<RuleDef>{{word.second, "feint"}});
    }

    const std::string whenRule = R"(rule 1: "when" must be )"
                                 "health_below_half, alone or in_dark, not ";
    for (const std::string written : {R"("below_half")", R"("Alone")",
                                      R"("dark")", "1", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(rulyWith({ruleOf(written, R"("feint")")})) ==
              testEnemyProblem(whenRule + written));
    }

    const std::string moveRule = R"(rule 1: "move" must be the id of one )"
                                 "of its moves or chances, not ";
    for (const std::string written : {R"("nap")", R"("swoop")", "5"})
    {
        CAPTURE(written);
        CHECK(problemsWith(rulyWith({ruleOf(R"("alone")", written)})) ==
              testEnemyProblem(moveRule + written));
    }

    // With no list of chances, a rule's move can't be judged
    CHECK(problemsWith(with(rulyWith({ruleOf(R"("alone")", R"("nap")")}),
                            "chances", "5")) ==
          testEnemyProblem(R"("chances" must be a list of chances, not 5)"));
}
