// Chapter 12's tests of the fingerprint: it changes with each of Chapter
// 12's fields, an enemy's chances and rules and a summon's enemy and
// amount, and not with what isn't loaded, such as their fields' order, or
// chances and rules written out as []
#include <cstddef>   // std::size_t, for counting variants
#include <cstdint>   // std::uint64_t, for fingerprints
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for variants and fingerprints
#include "content/Load.h"
#include "doctest/doctest.h"
#include "TestHelpers.h"

using content::Content;

// Feint, a trick that does nothing, for Test Enemy
static Fields feint()
{
    return {{"id", R"("feint")"},
            {"name", R"("Feint")"},
            {"kind", R"("trick")"},
            {"effects", "[]"}};
}

// A pick of this move with this weight
static Fields pickOf(const std::string& move, const std::string& weight)
{
    return {{"move", "\"" + move + "\""}, {"weight", weight}};
}

// A chance with this id and these picks
static Fields chanceOf(const std::string& id, const std::vector<Fields>& picks)
{
    std::vector<std::string> list;
    for (const Fields& pick : picks)
    {
        list.push_back(objectText(pick));
    }
    return {{"id", "\"" + id + "\""}, {"picks", listText(list)}};
}

// Flurry, which picks Jab with the weight 2 and Feint with 1
static Fields flurry()
{
    return chanceOf("flurry", {pickOf("jab", "2"), pickOf("feint", "1")});
}

// A rule with this when and move
static Fields ruleOf(const std::string& when, const std::string& move)
{
    return {{"when", "\"" + when + "\""}, {"move", "\"" + move + "\""}};
}

// A list of these objects, as JSON
static std::string objects(const std::vector<Fields>& all)
{
    std::vector<std::string> list;
    for (const Fields& one : all)
    {
        list.push_back(objectText(one));
    }
    return listText(list);
}

// Test Enemy with Jab and Feint, this pattern, these chances and rules
static Fields enemyWith(const std::vector<std::string>& pattern,
                        const std::vector<Fields>& chances,
                        const std::vector<Fields>& rules = {})
{
    Fields enemy = with(testEnemyWith({testMove(), feint()}, pattern),
                        "chances", objects(chances));
    return rules.empty() ? enemy : with(enemy, "rules", objects(rules));
}

// Test Card, which calls this many of this enemy
static Fields callingCard(const std::string& enemy, const std::string& amount)
{
    const Fields call = {{"do", R"("summon")"},
                         {"enemy", "\"" + enemy + "\""},
                         {"amount", amount}};
    return with(testCardWith({call}), "text", "\"Call " + amount + "\"");
}

// The fingerprint with this card and this enemy first in the real files,
// which must load with no problems
static std::uint64_t printOf(const Fields& card, const Fields& enemy)
{
    const Content loaded = content::loadText(
        withFirst(dataText("cards.json"), objectText(card)),
        withFirst(dataText("enemies.json"), objectText(enemy)),
        dataText("tuning.json"), dataText("finds.json"));
    REQUIRE(loaded.problems.empty());
    return loaded.fingerprint;
}

TEST_CASE("The fingerprint changes with each of Chapter 12's fields")
{
    // A change to the data, with the card and the enemy as they are after it
    struct Variant
    {
        std::string what;
        Fields card;
        Fields enemy;
    };
    const Fields card = testCard();
    const std::vector<std::string> pattern = {"flurry", "jab"};
    const Fields dodge =
        chanceOf("dodge", {pickOf("feint", "1"), pickOf("jab", "1")});
    const Fields alone = ruleOf("alone", "feint");
    const Fields dark = ruleOf("in_dark", "jab");
    const std::vector<Variant> variants = {
        {"nothing", card, enemyWith(pattern, {flurry()})},
        {"a chance's id", card,
         enemyWith({"gust", "jab"},
                   {chanceOf("gust", {pickOf("jab", "2"),
                                      pickOf("feint", "1")})})},
        {"a pick's move", card,
         enemyWith(pattern, {chanceOf("flurry", {pickOf("feint", "2"),
                                                 pickOf("feint", "1")})})},
        {"a pick's weight", card,
         enemyWith(pattern, {chanceOf("flurry", {pickOf("jab", "3"),
                                                 pickOf("feint", "1")})})},
        {"the order of a chance's picks", card,
         enemyWith(pattern, {chanceOf("flurry", {pickOf("feint", "1"),
                                                 pickOf("jab", "2")})})},
        {"a second chance", card, enemyWith(pattern, {flurry(), dodge})},
        {"the order of the chances", card,
         enemyWith(pattern, {dodge, flurry()})},
        {"a rule", card, enemyWith(pattern, {flurry()}, {alone})},
        {"a rule's when", card,
         enemyWith(pattern, {flurry()},
                   {ruleOf("health_below_half", "feint")})},
        {"a rule's move", card,
         enemyWith(pattern, {flurry()}, {ruleOf("alone", "flurry")})},
        {"two rules", card, enemyWith(pattern, {flurry()}, {alone, dark})},
        {"the order of the rules", card,
         enemyWith(pattern, {flurry()}, {dark, alone})},
        {"a card that calls", callingCard("drip_bat", "2"),
         enemyWith(pattern, {flurry()})},
        {"the enemy it calls", callingCard("pale_crawler", "2"),
         enemyWith(pattern, {flurry()})},
        {"how many it calls", callingCard("drip_bat", "3"),
         enemyWith(pattern, {flurry()})}};

    std::vector<std::uint64_t> prints;
    for (const Variant& variant : variants)
    {
        CAPTURE(variant.what);
        prints.push_back(printOf(variant.card, variant.enemy));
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

TEST_CASE("The fingerprint doesn't change with what Chapter 12 doesn't load")
{
    // Chances and rules written out as [], and a chance's, a pick's and a
    // rule's fields the other way round
    const Fields card = testCard();
    CHECK(printOf(card, with(with(testEnemy(), "chances", "[]"), "rules",
                             "[]")) == printOf(card, testEnemy()));

    const std::vector<std::string> pattern = {"flurry", "jab"};
    const Fields alone = ruleOf("alone", "feint");
    const Fields turned =
        with(reversed(flurry()), "picks",
             objects({reversed(pickOf("jab", "2")),
                      reversed(pickOf("feint", "1"))}));
    CHECK(printOf(card, enemyWith(pattern, {turned}, {reversed(alone)})) ==
          printOf(card, enemyWith(pattern, {flurry()}, {alone})));
    CHECK(printOf(card, enemyWith(pattern, {flurry()})) !=
          printOf(card, testEnemy()));
}
