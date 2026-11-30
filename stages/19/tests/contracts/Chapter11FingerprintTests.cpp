// Chapter 11's tests of the fingerprint: it changes with each of Chapter
// 11's fields, and not with what isn't loaded, such as the order of the
// finds in finds.json, or a field written out with the value it has when
// it's left out
#include <cstddef>   // std::size_t, for counting variants
#include <cstdint>   // std::uint64_t, for fingerprints
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for variants and fingerprints
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;

// Test Card with this one effect, and this text
static Fields cardWith(const Fields& one, const std::string& text)
{
    return with(testCardWith({one}), "text", "\"" + text + "\"");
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

TEST_CASE("The fingerprint changes with each of Chapter 11's fields")
{
    // A change to the data, with the card, the enemy and the find first in
    // their files as they are after it
    struct Variant
    {
        std::string what;
        Fields card;
        Fields enemy;
        Fields find;
    };
    const Fields card = testCard();
    const Fields enemy = testEnemy();
    const Fields find = testFind();
    const Fields turnEnd = triggerWith("turn_end", {testEffect()});
    const Fields ignore = {{"kind", R"("ignore_dark_damage")"}};
    const Fields frenzy = triggerWith("enemy_died", {testEffect()});

    // Two that differ only in their conditions' amounts, and two only in
    // their perks' amounts, with texts that have every number either has
    const std::string lit = R"("Gain 2 Guard at 3 Light, or 4 at 4")";
    const auto litAt = [&](const std::string& two, const std::string& four)
    {
        return with(testCardWith({guardIf("light_is", two),
                                  with(guardIf("light_is", four), "amount",
                                       "4")}),
                    "text", lit);
    };
    const auto seeing = [](const std::string& sight, const std::string& hit)
    {
        return testFindWith(
            {}, {{{"kind", R"("map_sight")"}, {"amount", sight}},
                 {{"kind", R"("dark_hits_harder")"}, {"amount", hit}}},
            "See 2 more levels, or hit 3 harder");
    };
    const std::vector<Variant> variants = {
        {"nothing", card, enemy, find},
        {"a card's usedUp", with(card, "usedUp", "true"), enemy, find},
        {"a card's kept", with(card, "kept", "true"), enemy, find},
        {"a gear card", testGear(), enemy, find},
        {"a trigger's moment",
         with(testGear(), "triggers", listText({objectText(turnEnd)})),
         enemy, find},
        {"a perk", with(testGear(), "perks", listText({objectText(ignore)})),
         enemy, find},
        {"the order of triggers",
         with(testGear(), "triggers",
              listText({objectText(turnEnd),
                        objectText(triggerWith("turn_start",
                                               {testEffect()}))})),
         enemy, find},
        {"an effect's status",
         cardWith(statusEffect("bleed"), "Apply 3"), enemy, find},
        {"another status", cardWith(statusEffect("shaken"), "Apply 3"),
         enemy, find},
        {"an effect's card", cardWith(addEffect("brace", "hand"), "Add 2"),
         enemy, find},
        {"another card", cardWith(addEffect("pick_swing", "hand"), "Add 2"),
         enemy, find},
        {"an effect's pile",
         cardWith(addEffect("brace", "discard_pile"), "Add 2"), enemy, find},
        {"a condition",
         with(testCardWith({with(testEffect(), "condition", R"("in_dark")")}),
              "text", R"("Gain 2 Guard")"),
         enemy, find},
        {"another condition",
         with(testCardWith({with(testEffect(), "condition",
                                 R"("not_dark")")}),
              "text", R"("Gain 2 Guard")"),
         enemy, find},
        {"conditions' amounts", litAt("3", "4"), enemy, find},
        {"other conditions' amounts", litAt("4", "3"), enemy, find},
        {"an enemy's trigger", card,
         with(enemy, "triggers", listText({objectText(frenzy)})), find},
        {"a find's id", card, enemy, with(find, "id", R"("test_find_2")")},
        {"a find's name", card, enemy, with(find, "name", R"("Test Finds")")},
        {"a find's text", card, enemy,
         with(find, "text", R"("Start each fight with 2 Guard.")")},
        {"a find's trigger's moment", card, enemy,
         testFindWith({triggerWith("fight_end", {testEffect()})}, {},
                      "Start each fight with 2 Guard")},
        {"a find's perk", card, enemy,
         testFindWith({triggerWith("fight_start", {testEffect()})},
                      {{{"kind", R"("survive_once")"}}},
                      "Start each fight with 2 Guard")},
        {"perks' amounts", card, enemy, seeing("2", "3")},
        {"other perks' amounts", card, enemy, seeing("3", "2")}};

    std::vector<std::uint64_t> prints;
    for (const Variant& variant : variants)
    {
        CAPTURE(variant.what);
        const Content loaded = content::loadText(
            withFirst(dataText("cards.json"), objectText(variant.card)),
            withFirst(dataText("enemies.json"), objectText(variant.enemy)),
            dataText("tuning.json"),
            withFirst(dataText("finds.json"), objectText(variant.find)));
        REQUIRE(loaded.problems.empty());
        prints.push_back(loaded.fingerprint);
    }
    for (std::size_t one = 0; one < prints.size(); ++one)
    {
        for (std::size_t other = one + 1; other < prints.size(); ++other)
        {
            CAPTURE(variants[one].what);
            CAPTURE(variants[other].what);
            CHECK(prints[one] != prints[other]);
        }
    }
}

TEST_CASE("The fingerprint doesn't change with what Chapter 11 doesn't load")
{
    // The finds in the other order, fields written out with the values they
    // have when they're left out, and a find's fields the other way round.
    // The real data's fingerprint has its encounters and discoveries, from
    // Chapter 16, so they come too
    const auto printOf = [](const std::string& cards,
                            const std::string& enemies,
                            const std::string& finds)
    {
        const Content loaded = content::loadText(
            cards, enemies, dataText("tuning.json"), finds,
            realText("encounters.json"), realText("discoveries.json"));
        REQUIRE(loaded.problems.empty());
        return loaded.fingerprint;
    };
    const std::string cards = dataText("cards.json");
    const std::string enemies = dataText("enemies.json");
    const std::uint64_t real = realData().fingerprint;
    CHECK(printOf(cards, enemies, dataText("finds.json")) == real);

    // Test Find first, and then last, with its fields the other way round
    const std::uint64_t first = printOf(
        withFirst(cards, objectText(testCard())),
        withFirst(enemies, objectText(testEnemy())),
        withFirst(dataText("finds.json"), objectText(testFind())));
    const Fields written = with(
        with(with(testCard(), "usedUp", "false"), "kept", "false"), "effects",
        listText({objectText(with(testEffect(), "condition",
                                  R"("always")"))}));
    CHECK(printOf(withFirst(cards, objectText(written)),
                  withFirst(enemies,
                            objectText(with(testEnemy(), "triggers", "[]"))),
                  withLast(dataText("finds.json"),
                           objectText(with(reversed(testFind()), "perks",
                                           "[]")))) == first);
    CHECK(first != real);
}
