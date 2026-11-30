// Chapter 16's tests of cards.json's mended cards: the mended rarity, and a
// card's mended field, which names its mended form, a mended card in
// cards.json. The cards are put first in the real cards.json, so the
// problems are all their own, and each problem is checked with its file, its
// entry and docs/DATA.md's exact words
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for cards and problems
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;
using content::Problem;

// A mended card that breaks no rule, with this id: a skill costing 0 whose
// text is "Gain 3 Guard", and which gains 3 Guard
static Fields mendedCard(const std::string& id)
{
    return {{"id", "\"" + id + "\""},
            {"name", R"("Test Mended")"},
            {"kind", R"("skill")"},
            {"rarity", R"("mended")"},
            {"cost", "0"},
            {"text", R"("Gain 3 Guard")"},
            {"effects",
             R"([{"do": "guard", "amount": 3, "target": "self"}])"}};
}

// Test Card, whose mended form is the card this names, as it's written
static Fields mendsInto(const std::string& mended)
{
    return with(testCard(), "mended", mended);
}

// The real data, with these cards first in cards.json, in this order
static Content loadCards(const std::vector<Fields>& cards)
{
    std::string list = dataText("cards.json");
    for (auto card = cards.rbegin(); card != cards.rend(); ++card)
    {
        list = withFirst(list, objectText(*card));
    }
    return content::loadText(list, dataText("enemies.json"),
                             dataText("tuning.json"), dataText("finds.json"));
}

// One problem with Test Card, whose entry is its id
static std::vector<Problem> testCardProblem(const std::string& what)
{
    return {{"cards.json", "test_card", what}};
}

TEST_CASE("A mended card loads as the rules' own, and names no mended form")
{
    const Content loaded = loadCards({mendedCard("test_mended")});
    REQUIRE(loaded.problems.empty());
    const CardDef& card = loaded.catalog.cards.at("test_mended");
    CHECK(card.rarity == Rarity::Mended);
    CHECK(card.mended.empty());

    // A card that leaves its mended form out can't be mended yet
    CHECK(loadCards({testCard()})
              .catalog.cards.at("test_card")
              .mended.empty());

    // A mended card has been mended already, so it can't name another
    const Fields twice = with(mendedCard("test_card"), "mended",
                              R"("test_mended")");
    CHECK(loadCards({twice, mendedCard("test_mended")}).problems ==
          testCardProblem(R"("mended" isn't a field of a mended card)"));
}

TEST_CASE("A card may name its mended form, a mended card in cards.json")
{
    const Content loaded = loadCards(
        {mendsInto(R"("test_mended")"), mendedCard("test_mended")});
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.catalog.cards.at("test_card").mended == "test_mended");
    CHECK(loaded.catalog.cards.at("test_card").rarity == Rarity::Common);

    // The mended form may come before the card that names it, and two cards
    // may name the same one
    const Fields other = with(mendsInto(R"("test_mended")"), "id",
                              R"("other_card")");
    const Content shared = loadCards(
        {mendedCard("test_mended"), mendsInto(R"("test_mended")"), other});
    REQUIRE(shared.problems.empty());
    CHECK(shared.catalog.cards.at("other_card").mended == "test_mended");
    CHECK(shared.catalog.cards.at("test_card").mended == "test_mended");
}

TEST_CASE("A card's mended form is the id of a card in cards.json")
{
    // An enemy's id isn't a card's, nor is a find's, nor anything but text
    const std::string rule =
        R"("mended" must be the id of a card in cards.json, not )";
    const std::vector<Wrong> wrong = {
        {R"("spade")", R"("spade")"},
        {R"("pale_crawler")", R"("pale_crawler")"},
        {R"("glowstone")", R"("glowstone")"},
        {R"("Test_Mended")", R"("Test_Mended")"},
        {R"("")", R"("")"},
        {"5", "5"},
        {"null", "null"},
        {R"(["test_mended"])", "a list"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(loadCards({mendsInto(value.written), mendedCard("test_mended")})
                  .problems == testCardProblem(rule + value.shown));
    }
}

TEST_CASE("A card's mended form is a mended card")
{
    // Brace is a starter card, and Test Card a common one, so it can't be
    // its own mended form
    CHECK(loadCards({mendsInto(R"("brace")")}).problems ==
          testCardProblem(R"("mended" names "brace", which is a starter )"
                          "card, not a mended one"));
    CHECK(loadCards({mendsInto(R"("test_card")")}).problems ==
          testCardProblem(R"("mended" names "test_card", which is a )"
                          "common card, not a mended one"));
    const Fields rare = with(with(testCard(), "id", R"("rare_card")"),
                             "rarity", R"("rare")");
    CHECK(loadCards({mendsInto(R"("rare_card")"), rare}).problems ==
          testCardProblem(R"("mended" names "rare_card", which is a rare )"
                          "card, not a mended one"));
}

TEST_CASE("A mended form's rarity is judged only when it can be read")
{
    // That's all that's wrong when the card it names has a rarity that
    // isn't one of its words, or none
    const Fields odd = with(with(testCard(), "id", R"("odd_card")"), "rarity",
                            R"("epic")");
    CHECK(loadCards({mendsInto(R"("odd_card")"), odd}).problems ==
          std::vector<Problem>{
              {"cards.json", "odd_card",
               R"("rarity" must be starter, common, uncommon, rare or )"
               R"(mended, not "epic")"}});
    const Fields none = without(with(testCard(), "id", R"("odd_card")"),
                                "rarity");
    CHECK(loadCards({mendsInto(R"("odd_card")"), none}).problems ==
          std::vector<Problem>{
              {"cards.json", "odd_card", R"("rarity" is missing)"}});

    // A mended form with a problem of its own is still a mended card, as
    // it's written, so that's all that's wrong too
    const Fields costly = with(mendedCard("test_mended"), "cost", "-1");
    CHECK(loadCards({mendsInto(R"("test_mended")"), costly}).problems ==
          std::vector<Problem>{
              {"cards.json", "test_mended",
               R"("cost" must be a whole number from 0 to 999, not -1)"}});
}

TEST_CASE("A mended card is a card like any other, checked by every rule")
{
    const Fields bad = with(mendedCard("test_mended"), "text",
                            R"("Gain 4 Guard")");
    CHECK(sorted(loadCards({bad}).problems) ==
          sorted({{"cards.json", "test_mended",
                   "the text has the number 4, which isn't the amount or "
                   "the times of any of its effects"},
                  {"cards.json", "test_mended",
                   "effect 1: its amount, 3, isn't in the text"}}));

    // and mended gear is gear
    const Fields gear = with(with(testGear(), "rarity", R"("mended")"),
                             "usedUp", "true");
    CHECK(loadCards({gear}).problems ==
          std::vector<Problem>{
              {"cards.json", "test_gear",
               R"(it's gear, so "usedUp" must be false, not true)"}});
}
