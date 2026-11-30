// Chapter 12's tests of the summon effect in the data: its enemy, its
// amount, and the fields it has and hasn't, on a card, a move or a trigger.
// Each problem is checked with its file, its entry and docs/DATA.md's exact
// words
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for problems and effects
#include "content/Load.h"
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;
using content::Problem;

// The problems with this card first in the real cards.json
static std::vector<Problem> problemsWith(const Fields& card)
{
    return loadWithCard(objectText(card)).problems;
}

// One problem with Test Card, whose entry is its id
static std::vector<Problem> testCardProblem(const std::string& what)
{
    return {{"cards.json", "test_card", what}};
}

// Test Card with this one effect, and this text
static Fields cardWith(const Fields& one, const std::string& text)
{
    return with(testCardWith({one}), "text", "\"" + text + "\"");
}

// The effect Test Card loads with, when it has this one and this text
static Effect loadedEffect(const Fields& one, const std::string& text)
{
    const Content loaded = loadWithCard(objectText(cardWith(one, text)));
    REQUIRE(loaded.problems.empty());
    return loaded.catalog.cards.at("test_card").effects.at(0);
}

// A summon effect of this amount of this enemy, each as it's written
static Fields summonOf(const std::string& enemy, const std::string& amount)
{
    return {{"do", R"("summon")"}, {"enemy", enemy}, {"amount", amount}};
}

// Two Drip Bats called
static Fields twoBats()
{
    return summonOf(R"("drip_bat")", "2");
}

TEST_CASE("summon calls from 1 to 5 of an enemy, and is aimed at no one")
{
    Effect expected{EffectKind::Summon, 2, 1, Target::Self};
    expected.enemy = "drip_bat";
    CHECK(loadedEffect(twoBats(), "Call 2 Drip Bats") == expected);
    expected.amount = 1;
    CHECK(loadedEffect(summonOf(R"("drip_bat")", "1"), "Call a Drip Bat") ==
          expected);
    expected.amount = 5;
    CHECK(loadedEffect(summonOf(R"("drip_bat")", "5"), "Call 5 Drip Bats") ==
          expected);

    // 5 is MOST_ENEMIES, the most that can be alive at once
    const std::vector<Wrong> wrong = {
        {"0", "0"}, {"6", "6"}, {"-1", "-1"}, {"999", "999"}, {"2.5", "2.5"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(cardWith(summonOf(R"("drip_bat")", value.written),
                                    "Call 2 Drip Bats")) ==
              testCardProblem(R"(effect 1: "amount" must be a whole number )"
                              "from 1 to 5, not " +
                              value.shown));
    }

    // It takes no target, so a card with only that needs no enemy
    const Content loaded =
        loadWithCard(objectText(cardWith(twoBats(), "Call 2 Drip Bats")));
    REQUIRE(loaded.problems.empty());
    CHECK_FALSE(needsTarget(loaded.catalog.cards.at("test_card")));
    CHECK(problemsWith(cardWith(with(twoBats(), "target", R"("self")"),
                                "Call 2 Drip Bats")) ==
          testCardProblem(
              R"(effect 1: "target" isn't a field of a summon effect)"));
    CHECK(problemsWith(cardWith(without(twoBats(), "enemy"),
                                "Call 2 Drip Bats")) ==
          testCardProblem(R"(effect 1: "enemy" is missing)"));
}

TEST_CASE("summon's enemy is an enemy in enemies.json, as it's written there")
{
    const std::string rule = R"(effect 1: "enemy" must be the id of an )"
                             "enemy in enemies.json, not ";
    for (const std::string written :
         {R"("no_such_enemy")", R"("pick_swing")", R"("glowstone")",
          R"("Drip_Bat")", "5", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(cardWith(summonOf(written, "2"), "Call 2")) ==
              testCardProblem(rule + written));
    }

    // An enemy's move may call more of the enemy itself. It's a trick, since
    // it neither damages nor guards
    const Fields call = {
        {"id", R"("call")"},
        {"name", R"("Call")"},
        {"kind", R"("trick")"},
        {"effects",
         listText({objectText(summonOf(R"("test_enemy")", "1"))})}};
    CHECK(loadWithEnemy(objectText(testEnemyWith({testMove(), call},
                                                 {"jab", "call"})))
              .problems.empty());
    CHECK(loadWithEnemy(objectText(testEnemyWith(
                            {with(call, "kind", R"("attack")")}, {"call"})))
              .problems ==
          std::vector<Problem>{
              {"enemies.json", "test_enemy",
               R"(move "call": it has no damage or guard effect, so "kind" )"
               R"(must be trick, not "attack")"}});

    // A find's trigger may call too
    CHECK(loadWithFind(objectText(testFindWith(
                           {triggerWith("fight_start",
                                        {summonOf(R"("drip_bat")", "1")})},
                           {}, "At the start of each fight, call a Drip Bat")))
              .problems.empty());

    // When enemies.json isn't a list, no enemy can be judged
    CHECK(content::loadText(
              withFirst(dataText("cards.json"),
                        objectText(cardWith(summonOf(R"("nope")", "2"),
                                            "Call 2"))),
              "{}", dataText("tuning.json"), dataText("finds.json"))
              .problems ==
          std::vector<Problem>{{"enemies.json", "",
                                "must be a list of enemies, not an object"}});
}

TEST_CASE("Only summon has an enemy, and summon has no status, card or pile")
{
    CHECK(problemsWith(cardWith(with(testEffect(), "enemy", R"("drip_bat")"),
                                "Gain 2 Guard")) ==
          testCardProblem(
              R"(effect 1: "enemy" isn't a field of a guard effect)"));
    const Fields add = {{"do", R"("add_card")"},
                        {"card", R"("brace")"},
                        {"amount", "2"},
                        {"pile", R"("hand")"},
                        {"enemy", R"("drip_bat")"}};
    CHECK(problemsWith(cardWith(add, "Add 2 Braces")) ==
          testCardProblem(
              R"(effect 1: "enemy" isn't a field of an add_card effect)"));
    for (const std::string field : {"status", "card", "pile"})
    {
        CAPTURE(field);
        CHECK(problemsWith(cardWith(with(twoBats(), field, R"("hand")"),
                                    "Call 2 Drip Bats")) ==
              testCardProblem("effect 1: \"" + field +
                              "\" isn't a field of a summon effect"));
    }
}

TEST_CASE("A summon's amount is in its card's text, unless it's 1")
{
    CHECK(problemsWith(cardWith(twoBats(), "Call Drip Bats")) ==
          testCardProblem("effect 1: its amount, 2, isn't in the text"));
    CHECK(problemsWith(cardWith(summonOf(R"("drip_bat")", "1"),
                                "Call a Drip Bat"))
              .empty());
}
