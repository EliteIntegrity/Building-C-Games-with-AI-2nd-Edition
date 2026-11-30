// Chapter 11's tests of an effect's new fields: apply_status, add_card and
// heal, and a condition on any effect; and an enemy's triggers. The
// fingerprint with all of Chapter 11's fields is in
// Chapter11FingerprintTests.cpp. Each problem is checked with its file, its
// entry and docs/DATA.md's exact words
#include <string>    // std::string, for JSON as text
#include <utility>   // std::pair, for words and what they load as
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

// An apply_status effect of 3 of this status, at the chosen enemy
static Fields statusEffect(const std::string& status)
{
    return {{"do", R"("apply_status")"},
            {"status", "\"" + status + "\""},
            {"amount", "3"},
            {"target", R"("chosen")"}};
}

// An add_card effect of 2 of this card, to this pile
static Fields addEffect(const std::string& card, const std::string& pile)
{
    return {{"do", R"("add_card")"},
            {"card", "\"" + card + "\""},
            {"amount", "2"},
            {"pile", "\"" + pile + "\""}};
}

// Test Card's effect, gain 2 Guard, with this condition and amount
static Fields guardIf(const std::string& condition, const std::string& amount)
{
    return with(with(testEffect(), "condition", "\"" + condition + "\""),
                "conditionAmount", amount);
}

TEST_CASE("apply_status gives the target one of the five statuses")
{
    const std::vector<std::pair<std::string, Status>> statuses = {
        {"might", Status::Might},
        {"footing", Status::Footing},
        {"bleed", Status::Bleed},
        {"shaken", Status::Shaken},
        {"exposed", Status::Exposed}};
    for (const auto& status : statuses)
    {
        CAPTURE(status.first);
        Effect expected{EffectKind::ApplyStatus, 3, 1, Target::Chosen};
        expected.status = status.second;
        CHECK(loadedEffect(statusEffect(status.first), "Apply 3") ==
              expected);
    }

    const std::string rule = R"(effect 1: "status" must be might, footing, )"
                             "bleed, shaken or exposed, not ";
    for (const std::string written : {R"("Might")", R"("weak")", "1", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(cardWith(
                  with(statusEffect("bleed"), "status", written),
                  "Apply 3")) == testCardProblem(rule + written));
    }
    CHECK(problemsWith(cardWith(without(statusEffect("bleed"), "status"),
                                "Apply 3")) ==
          testCardProblem(R"(effect 1: "status" is missing)"));
    CHECK(problemsWith(cardWith(without(statusEffect("bleed"), "target"),
                                "Apply 3")) ==
          testCardProblem(R"(effect 1: "target" is missing)"));
    for (const std::string amount : {"0", "1000"})
    {
        CAPTURE(amount);
        CHECK(problemsWith(cardWith(
                  with(statusEffect("bleed"), "amount", amount),
                  "Apply 3")) ==
              testCardProblem(R"(effect 1: "amount" must be a whole number )"
                              "from 1 to 999, not " +
                              amount));
    }

    // Only apply_status has a status
    CHECK(problemsWith(cardWith(with(testEffect(), "status", R"("might")"),
                                "Gain 2 Guard")) ==
          testCardProblem(
              R"(effect 1: "status" isn't a field of a guard effect)"));
    CHECK(problemsWith(cardWith(with(addEffect("brace", "hand"), "status",
                                     R"("might")"),
                                "Add 2 Braces")) ==
          testCardProblem(
              R"(effect 1: "status" isn't a field of an add_card effect)"));
}

TEST_CASE("heal heals a target, from 1 to 999")
{
    const Fields heal = {{"do", R"("heal")"},
                         {"amount", "5"},
                         {"target", R"("self")"}};
    CHECK(loadedEffect(heal, "Heal 5") ==
          Effect{EffectKind::Heal, 5, 1, Target::Self});
    CHECK(problemsWith(cardWith(with(heal, "amount", "0"), "Heal 5")) ==
          testCardProblem(R"(effect 1: "amount" must be a whole number )"
                          "from 1 to 999, not 0"));
    CHECK(problemsWith(cardWith(without(heal, "target"), "Heal 5")) ==
          testCardProblem(R"(effect 1: "target" is missing)"));

    // An enemy's move may heal it. That makes no attack and no guard move
    const std::string mend =
        R"({"do": "heal", "amount": 3, "target": "self"})";
    const Fields move = with(with(testMove(), "kind", R"("trick")"),
                             "effects", listText({mend}));
    CHECK(loadWithEnemy(objectText(testEnemyWith({move}, {"jab"})))
              .problems.empty());
}

TEST_CASE("add_card adds copies of a card in cards.json to the hero's pile")
{
    Effect expected{EffectKind::AddCard, 2, 1, Target::Self};
    expected.card = "brace";
    CHECK(loadedEffect(addEffect("brace", "hand"), "Add 2 Braces") ==
          expected);
    expected.pile = Pile::DiscardPile;
    CHECK(loadedEffect(addEffect("brace", "discard_pile"), "Add 2 Braces") ==
          expected);

    // It takes no target, so a card with only that needs no enemy
    const Content loaded = loadWithCard(
        objectText(cardWith(addEffect("brace", "hand"), "Add 2 Braces")));
    CHECK_FALSE(needsTarget(loaded.catalog.cards.at("test_card")));
    CHECK(problemsWith(cardWith(with(addEffect("brace", "hand"), "target",
                                     R"("self")"),
                                "Add 2 Braces")) ==
          testCardProblem(
              R"(effect 1: "target" isn't a field of an add_card effect)"));

    const std::string pileRule =
        R"(effect 1: "pile" must be hand or discard_pile, not )";
    for (const std::string written :
         {R"("deck")", R"("Hand")", R"("discard")", "0"})
    {
        CAPTURE(written);
        CHECK(problemsWith(cardWith(
                  with(addEffect("brace", "hand"), "pile", written),
                  "Add 2 Braces")) == testCardProblem(pileRule + written));
    }
    for (const std::string field : {"card", "pile"})
    {
        CAPTURE(field);
        CHECK(problemsWith(cardWith(without(addEffect("brace", "hand"), field),
                                    "Add 2 Braces")) ==
              testCardProblem("effect 1: \"" + field + "\" is missing"));
        CHECK(problemsWith(cardWith(
                  with(testEffect(), field, R"("hand")"), "Gain 2 Guard")) ==
              testCardProblem("effect 1: \"" + field +
                              "\" isn't a field of a guard effect"));
    }
}

TEST_CASE("add_card's card is a card in cards.json, as it's written there")
{
    const std::string rule =
        R"(effect 1: "card" must be the id of a card in cards.json, not )";
    for (const std::string written :
         {R"("no_such_card")", R"("pale_crawler")", R"("glowstone")",
          R"("Brace")", "5", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(cardWith(
                  with(addEffect("brace", "hand"), "card", written),
                  "Add 2 Braces")) == testCardProblem(rule + written));
    }

    // It may be the card itself
    CHECK(problemsWith(cardWith(addEffect("test_card", "hand"),
                                "Add 2 copies of this"))
              .empty());

    // An enemy's move and a find's trigger name cards in cards.json too
    const Fields ooze = with(with(testMove(), "kind", R"("trick")"),
                             "effects",
                             listText({objectText(addEffect("nope", "hand"))}));
    CHECK(loadWithEnemy(objectText(testEnemyWith({ooze}, {"jab"})))
              .problems ==
          std::vector<Problem>{
              {"enemies.json", "test_enemy",
               R"(move "jab", effect 1: "card" must be the id of a card in )"
               R"(cards.json, not "nope")"}});
    CHECK(loadWithFind(objectText(testFindWith(
                           {triggerWith("fight_start",
                                        {addEffect("brace", "hand")})},
                           {}, "Start each fight with 2 Braces")))
              .problems.empty());

    // When cards.json isn't a list, no card can be judged
    const std::string enemies = withFirst(
        dataText("enemies.json"), objectText(testEnemyWith({ooze}, {"jab"})));
    CHECK(content::loadText("{}", enemies, dataText("tuning.json"),
                            dataText("finds.json"))
              .problems ==
          std::vector<Problem>{
              {"cards.json", "", "must be a list of cards, not an object"}});
}

TEST_CASE("Any effect may have a condition, left out for always")
{
    const std::vector<std::pair<std::string, Condition>> plain = {
        {"always", Condition::Always},
        {"in_dark", Condition::InDark},
        {"not_dark", Condition::NotDark}};
    for (const auto& condition : plain)
    {
        CAPTURE(condition.first);
        Effect expected{EffectKind::Guard, 2, 1, Target::Self};
        expected.condition = condition.second;
        CHECK(loadedEffect(with(testEffect(), "condition",
                                "\"" + condition.first + "\""),
                           "Gain 2 Guard") == expected);
    }

    // Written out, always is as it is left out
    CHECK(loadedEffect(with(testEffect(), "condition", R"("always")"),
                       "Gain 2 Guard") ==
          loadedEffect(testEffect(), "Gain 2 Guard"));

    // The three that go by an amount of Light, from 0 to 10
    const std::vector<std::pair<std::string, Condition>> lit = {
        {"light_at_least", Condition::LightAtLeast},
        {"light_at_most", Condition::LightAtMost},
        {"light_is", Condition::LightIs}};
    for (const auto& condition : lit)
    {
        for (const int amount : {0, 10})
        {
            CAPTURE(condition.first);
            CAPTURE(amount);
            Effect expected{EffectKind::Guard, 2, 1, Target::Self};
            expected.condition = condition.second;
            expected.conditionAmount = amount;
            CHECK(loadedEffect(guardIf(condition.first,
                                       std::to_string(amount)),
                               "Gain 2 Guard at " + std::to_string(amount) +
                                   " Light") == expected);
        }
    }
}

TEST_CASE("A condition is one of the six, and a Light one has its amount")
{
    const std::string rule = R"(effect 1: "condition" must be always, )"
                             "in_dark, not_dark, light_at_least, "
                             "light_at_most or light_is, not ";
    for (const std::string written :
         {R"("dark")", R"("InDark")", R"("light_above")", "0", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(cardWith(
                  with(testEffect(), "condition", written),
                  "Gain 2 Guard")) == testCardProblem(rule + written));

        // and its amount isn't judged
        CHECK(problemsWith(cardWith(with(guardIf("light_is", "99"),
                                         "condition", written),
                                    "Gain 2 Guard")) ==
              testCardProblem(rule + written));
    }

    CHECK(problemsWith(cardWith(with(testEffect(), "condition",
                                     R"("light_is")"),
                                "Gain 2 Guard")) ==
          testCardProblem(R"(effect 1: "conditionAmount" is missing)"));
    const std::vector<Wrong> wrong = {
        {"-1", "-1"}, {"11", "11"}, {R"("3")", R"("3")"}, {"2.5", "2.5"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(cardWith(guardIf("light_at_most", value.written),
                                    "Gain 2 Guard")) ==
              testCardProblem(R"(effect 1: "conditionAmount" must be a )"
                              "whole number from 0 to 10, not " +
                              value.shown));
    }

    const std::string notField =
        R"(effect 1: "conditionAmount" isn't a field of an effect whose )"
        "condition is ";
    for (const std::string condition : {"in_dark", "not_dark", "always"})
    {
        CAPTURE(condition);
        CHECK(problemsWith(cardWith(guardIf(condition, "3"),
                                    "Gain 2 Guard at 3")) ==
              testCardProblem(notField + condition));
    }
    CHECK(problemsWith(cardWith(with(testEffect(), "conditionAmount", "3"),
                                "Gain 2 Guard at 3")) ==
          testCardProblem(notField + "always"));
}

TEST_CASE("A condition's amount is one of its card's numbers")
{
    CHECK(problemsWith(cardWith(guardIf("light_at_least", "5"),
                                "Gain 2 Guard with at least 5 Light"))
              .empty());
    CHECK(problemsWith(cardWith(guardIf("light_at_least", "5"),
                                "Gain 2 Guard")) ==
          testCardProblem(
              "effect 1: its conditionAmount, 5, isn't in the text"));
    CHECK(sorted(problemsWith(cardWith(guardIf("light_at_least", "5"),
                                       "Gain 2 Guard with 6 Light"))) ==
          sorted({{"cards.json", "test_card",
                   "the text has the number 6, which isn't the amount or "
                   "the times of any of its effects"},
                  {"cards.json", "test_card",
                   "effect 1: its conditionAmount, 5, isn't in the text"}}));

    // A 1 needn't be, as an amount of 1 needn't
    CHECK(problemsWith(cardWith(guardIf("light_at_least", "1"),
                                "Gain 2 Guard while the lamp's lit"))
              .empty());
}

TEST_CASE("An enemy's moves may have conditions, and it may have triggers")
{
    // A damage effect makes an attack, whatever its condition
    const std::string lunge =
        R"({"do": "damage", "amount": 9, "target": "hero", )"
        R"("condition": "in_dark"})";
    const Fields move = with(testMove(), "effects", listText({lunge}));
    CHECK(loadWithEnemy(objectText(testEnemyWith({move}, {"jab"})))
              .problems.empty());

    // The frenzy's own trigger
    const Fields frenzy = triggerWith(
        "enemy_died", {{{"do", R"("apply_status")"},
                        {"status", R"("might")"},
                        {"amount", "2"},
                        {"target", R"("self")"}}});
    const Content loaded = loadWithEnemy(objectText(
        with(testEnemy(), "triggers", listText({objectText(frenzy)}))));
    REQUIRE(loaded.problems.empty());
    CHECK(triggersText(loaded.catalog.enemies.at("test_enemy").triggers) ==
          "enemy_died: apply_status 2 x1 at self might");
    CHECK(loadWithEnemy(objectText(testEnemy()))
              .catalog.enemies.at("test_enemy")
              .triggers.empty());

    // with the same rules as Gear's
    const auto enemyProblem = [](const std::string& what)
    { return std::vector<Problem>{{"enemies.json", "test_enemy", what}}; };
    CHECK(loadWithEnemy(objectText(with(testEnemy(), "triggers", "2")))
              .problems ==
          enemyProblem(R"("triggers" must be a list of triggers, not 2)"));
    const Fields aimed = triggerWith(
        "turn_end", {with(jabEffect(), "target", R"("chosen")")});
    CHECK(loadWithEnemy(objectText(with(testEnemy(), "triggers",
                                        listText({objectText(aimed)}))))
              .problems ==
          enemyProblem(
              R"(trigger 1, effect 1: "target" must be self, all_enemies, )"
              R"(random_enemy or hero, not "chosen")"));
    const Fields there = triggerWith("place_entered", {jabEffect()});
    CHECK(loadWithEnemy(objectText(with(testEnemy(), "triggers",
                                        listText({objectText(there)}))))
              .problems ==
          enemyProblem(
              R"(trigger 1: "moment" must be fight_start, turn_start, )"
              R"(turn_end, card_played, light_changed, hurt, enemy_died, )"
              R"(fight_end or light_fell, not "place_entered")"));
}
