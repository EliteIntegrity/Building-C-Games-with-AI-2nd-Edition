// Chapter 8's tests of cards.json: a card's fields, its id, its words and
// its cost, the list of its effects, and its text, each broken in Test Card,
// which is put first in the real cards.json, so the problems are all Test
// Card's. An effect's own fields are in Chapter08EffectTests.cpp. Each
// problem is checked with its file, its entry and docs/DATA.md's exact words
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

// One problem with the first card in cards.json, which has no usable id
static std::vector<Problem> firstCardProblem(const std::string& what)
{
    return {{"cards.json", "#1", what}};
}

// An effect with this do and this amount, and no target
static Fields effect(const std::string& word, const std::string& amount)
{
    return {{"do", "\"" + word + "\""}, {"amount", amount}};
}

// Test Card with this one effect, and this text
static Fields cardWith(const Fields& one, const std::string& text)
{
    return with(testCardWith({one}), "text", "\"" + text + "\"");
}

TEST_CASE("Test Card breaks no rule, and loads with the real cards")
{
    const Content loaded = loadWithCard(objectText(testCard()));
    CHECK(loaded.problems.empty());
    const CardDef* card = loaded.catalog.findCard("test_card");
    REQUIRE(card != nullptr);
    CHECK(card->name == "Test Card");
    CHECK(card->kind == CardKind::Skill);
    CHECK(card->rarity == Rarity::Common);
    CHECK(card->cost == 1);
    CHECK(card->text == "Gain 2 Guard");
    CHECK(effectsText(card->effects) == "guard 2 x1 at self");
    CHECK(loaded.catalog.findCard("pick_swing") != nullptr);
}

TEST_CASE("A card has its seven fields, and no others")
{
    for (const std::string field :
         {"name", "kind", "rarity", "cost", "text", "effects"})
    {
        CAPTURE(field);
        CHECK(problemsWith(without(testCard(), field)) ==
              testCardProblem("\"" + field + "\" is missing"));
    }

    // Without an id, it's named by its place
    CHECK(problemsWith(without(testCard(), "id")) ==
          firstCardProblem(R"("id" is missing)"));

    // A field the format doesn't have, such as a keyword, isn't allowed,
    // and a field's name is exactly as DATA.md writes it
    CHECK(problemsWith(with(testCard(), "keywords", R"(["kept"])")) ==
          testCardProblem(R"("keywords" isn't a field of a card)"));
    CHECK(sorted(problemsWith(
              with(without(testCard(), "cost"), "Cost", "1"))) ==
          sorted({{"cards.json", "test_card",
                   R"("Cost" isn't a field of a card)"},
                  {"cards.json", "test_card", R"("cost" is missing)"}}));
}

TEST_CASE("A card's id is an id that no other card has")
{
    for (const std::string id : {"a", "card_2", "x_1_y"})
    {
        CAPTURE(id);
        CHECK(problemsWith(with(testCard(), "id", "\"" + id + "\"")).empty());
    }

    const std::string rule = R"("id" must be lowercase letters, digits and )"
                             "underscores, starting with a letter, not ";
    const std::vector<Wrong> wrong = {
        {R"("Test_Card")", R"("Test_Card")"},
        {R"("test-card")", R"("test-card")"},
        {R"("test card")", R"("test card")"},
        {R"("2nd_card")", R"("2nd_card")"},
        {R"("_card")", R"("_card")"},
        {R"("")", R"("")"},
        {"5", "5"},
        {"null", "null"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(with(testCard(), "id", value.written)) ==
              firstCardProblem(rule + value.shown));
    }

    // Test Card goes first, so the real Brace is the later of two Braces
    CHECK(problemsWith(with(testCard(), "id", R"("brace")")) ==
          std::vector<Problem>{
              {"cards.json", "brace", "an earlier card has the same id"}});
}

TEST_CASE("A card's name and text are some text")
{
    for (const std::string field : {"name", "text"})
    {
        CAPTURE(field);
        const std::string rule = "\"" + field + "\" must be some text, not ";
        const std::vector<Wrong> wrong = {{R"("")", R"("")"},
                                          {"5", "5"},
                                          {"null", "null"},
                                          {R"(["Brace"])", "a list"}};
        for (const Wrong& value : wrong)
        {
            CAPTURE(value.written);
            CHECK(problemsWith(with(testCard(), field, value.written)) ==
                  testCardProblem(rule + value.shown));
        }
    }
}

TEST_CASE("A card is an attack, a skill or gear, with one of five rarities")
{
    const Content attack =
        loadWithCard(objectText(with(testCard(), "kind", R"("attack")")));
    CHECK(attack.problems.empty());
    CHECK(attack.catalog.cards.at("test_card").kind == CardKind::Attack);

    // Gear arrived in Chapter 11, which teaches the rules to keep it in
    // play, and its tests are Chapter 11's
    const std::string kind = R"("kind" must be attack, skill or gear, not )";
    for (const std::string word : {"Gear", "Attack", "trick", "attacks"})
    {
        CAPTURE(word);
        const std::string written = "\"" + word + "\"";
        CHECK(problemsWith(with(testCard(), "kind", written)) ==
              testCardProblem(kind + written));
    }

    // A mended card, from Chapter 16, is another card's mended form, and
    // its tests are Chapter 16's
    const std::vector<std::pair<std::string, Rarity>> rarities = {
        {"starter", Rarity::Starter},
        {"common", Rarity::Common},
        {"uncommon", Rarity::Uncommon},
        {"rare", Rarity::Rare},
        {"mended", Rarity::Mended}};
    for (const auto& rarity : rarities)
    {
        CAPTURE(rarity.first);
        const Content loaded = loadWithCard(objectText(
            with(testCard(), "rarity", "\"" + rarity.first + "\"")));
        CHECK(loaded.problems.empty());
        CHECK(loaded.catalog.cards.at("test_card").rarity == rarity.second);
    }
    const std::string rule =
        R"("rarity" must be starter, common, uncommon, rare or mended, not )";
    for (const std::string written : {R"("legendary")", R"("Common")", "1"})
    {
        CAPTURE(written);
        CHECK(problemsWith(with(testCard(), "rarity", written)) ==
              testCardProblem(rule + written));
    }
}

TEST_CASE("A card's cost is a whole number from 0 to 999")
{
    CHECK(problemsWith(with(testCard(), "cost", "0")).empty());
    CHECK(problemsWith(with(testCard(), "cost", "999")).empty());

    // A number too big for an int, or for 64 bits, isn't let in by being
    // cut down to fit, and a whole number with a fraction or an exponent
    // isn't written as one
    const std::vector<Wrong> wrong = {
        {"-1", "-1"},
        {"1000", "1000"},
        {"1.5", "1.5"},
        {"1.0", "1.0"},
        {"1e2", "100.0"},
        {R"("1")", R"("1")"},
        {"true", "true"},
        {"null", "null"},
        {"[1]", "a list"},
        {"4294967297", "4294967297"},
        {"-4294967295", "-4294967295"},
        {"18446744073709551617", "1.8446744073709552e+19"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(with(testCard(), "cost", value.written)) ==
              testCardProblem(
                  R"("cost" must be a whole number from 0 to 999, not )" +
                  value.shown));
    }
}

TEST_CASE("A card's effects are a list of effects, which may be empty")
{
    // A card with no effects does nothing, and needs no target
    const Content none = loadWithCard(objectText(
        with(testCardWith({}), "text", R"("Watch and wait")")));
    CHECK(none.problems.empty());
    CHECK(none.catalog.cards.at("test_card").effects.empty());
    CHECK_FALSE(needsTarget(none.catalog.cards.at("test_card")));

    CHECK(problemsWith(
              with(testCard(), "effects", objectText(testEffect()))) ==
          testCardProblem(
              R"("effects" must be a list of effects, not an object)"));
    CHECK(problemsWith(with(testCard(), "effects", R"("guard")")) ==
          testCardProblem(
              R"("effects" must be a list of effects, not "guard")"));

    // Each effect is an object, counted from 1
    CHECK(problemsWith(with(testCard(), "effects", "[5]")) ==
          testCardProblem("effect 1: must be an object, not 5"));
    CHECK(problemsWith(with(testCard(), "effects",
                            listText({objectText(testEffect()),
                                      R"("draw")"}))) ==
          testCardProblem(R"(effect 2: must be an object, not "draw")"));
}

TEST_CASE("A card's text has its effects' numbers, and no others")
{
    // Damage, carried out a number of times; a Light lost, without its
    // sign; a single card, said in words; a 0, said; a 1, said with nothing
    // to match it; and a number of two digits
    const Fields chosen = {{"do", R"("damage")"}, {"amount", "2"},
                           {"times", "3"}, {"target", R"("chosen")"}};
    CHECK(problemsWith(cardWith(chosen, "Deal 2 damage 3 times")).empty());
    CHECK(problemsWith(cardWith(effect("change_light", "-2"),
                                "Lose 2 Light"))
              .empty());
    CHECK(problemsWith(cardWith(effect("draw", "1"), "Draw a card")).empty());
    CHECK(problemsWith(cardWith(effect("set_light", "0"),
                                "Set the Light to 0"))
              .empty());
    CHECK(problemsWith(with(testCardWith({}), "text",
                            R"("Wait for 1 turn")"))
              .empty());
    CHECK(problemsWith(cardWith(effect("draw", "10"), "Draw 10 cards"))
              .empty());

    // A number in the text that's no effect's, and an amount not in it
    CHECK(sorted(problemsWith(
              with(testCard(), "text", R"("Gain 3 Guard")"))) ==
          sorted({{"cards.json", "test_card",
                   "the text has the number 3, which isn't the amount or "
                   "the times of any of its effects"},
                  {"cards.json", "test_card",
                   "effect 1: its amount, 2, isn't in the text"}}));
    CHECK(problemsWith(with(testCard(), "text", R"("Gain some Guard")")) ==
          testCardProblem("effect 1: its amount, 2, isn't in the text"));
    CHECK(problemsWith(
              cardWith(effect("set_light", "0"), "Snuff the lamp")) ==
          testCardProblem("effect 1: its amount, 0, isn't in the text"));
    CHECK(problemsWith(cardWith(effect("change_light", "-2"),
                                "Lose 1 Light")) ==
          testCardProblem("effect 1: its amount, 2, isn't in the text"));

    // Each number that's no effect's is named once, and a times that isn't
    // the effect's is no effect's number
    CHECK(problemsWith(with(testCard(), "text",
                            R"("Gain 2 Guard, or 7, or 7 again")")) ==
          testCardProblem("the text has the number 7, which isn't the "
                          "amount or the times of any of its effects"));
    CHECK(problemsWith(cardWith(chosen, "Deal 2 damage 4 times")) ==
          testCardProblem("the text has the number 4, which isn't the "
                          "amount or the times of any of its effects"));

    // An amount in the text matches every effect with that amount
    const Content two = loadWithCard(objectText(
        with(testCardWith({testEffect(), effect("draw", "2")}), "text",
             R"("Gain 2 Guard, then draw 2 cards")")));
    CHECK(two.problems.empty());

    // When an effect has a problem of its own, the text isn't checked
    // against the effects, so the mistake is reported once
    CHECK(problemsWith(cardWith(effect("draw", "0"), "Draw no cards")) ==
          testCardProblem(R"(effect 1: "amount" must be a whole number )"
                          "from 1 to 999, not 0"));
}
