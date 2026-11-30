// Chapter 16's tests of the fingerprint: it changes with each of Chapter
// 16's fields, an encounter's, a discovery's, an option's and an outcome's,
// each of the run's numbers and weights, and a card's mended form and the
// mended rarity, and not with what isn't loaded, such as the order of the
// encounters or the discoveries, their fields' order, or a run's number
// written as it is when it's left out. Handed no encounters.json or
// discoveries.json, it's another fingerprint from one with them
#include <cstddef>   // std::size_t, for counting variants
#include <cstdint>   // std::uint64_t, for fingerprints
#include <optional>  // std::optional, for the files a load is handed none of
#include <string>    // std::string, for JSON as text
#include <utility>   // std::pair, for the run's numbers
#include <vector>    // std::vector, for variants and fingerprints
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using content::Content;

// A mended card that breaks no rule, Test Mended, which gains 3 Guard
static Fields testMended()
{
    return {{"id", R"("test_mended")"},
            {"name", R"("Test Mended")"},
            {"kind", R"("skill")"},
            {"rarity", R"("mended")"},
            {"cost", "0"},
            {"text", R"("Gain 3 Guard")"},
            {"effects",
             R"([{"do": "guard", "amount": 3, "target": "self"}])"}};
}

// The fingerprint of the real data with Test Mended and this card first in
// cards.json, this as tuning.json, and this encounter and this discovery
// first among the good ones, which must load with no problems
static std::uint64_t printOf(const Fields& card, const Fields& tuning,
                             const Fields& encounter,
                             const Fields& discovery)
{
    const Content loaded = content::loadText(
        withFirst(withFirst(dataText("cards.json"), objectText(testMended())),
                  objectText(card)),
        dataText("enemies.json"), objectText(tuning),
        dataText("finds.json"),
        withFirst(goodEncountersText(), objectText(encounter)),
        withFirst(goodDiscoveriesText(), objectText(discovery)));
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.fingerprint != 0);
    return loaded.fingerprint;
}

// Test Discovery whose first option has this text and these outcomes
static Fields firstIs(const std::string& text,
                      const std::vector<Fields>& outcomes)
{
    return testDiscoveryWith({optionWith(text, outcomes), walkAway()});
}

// An outcome with this do and this amount
static Fields amounted(const std::string& word, const std::string& amount)
{
    return outcomeOf(word, {{"amount", amount}});
}

// Each of the run's numbers in tuning.json, and what it is when it's left
// out
static std::vector<std::pair<std::string, int>> runNumbers()
{
    return {{"lamp", 6},          {"restHeal", 15},
            {"trim", 1},          {"rewardCards", 3},
            {"traderCards", 5},   {"traderFinds", 2},
            {"mapSight", 3},      {"startingSilver", 50},
            {"fightSilver", 15},  {"hardFightSilver", 30},
            {"commonPrice", 45},  {"uncommonPrice", 70},
            {"rarePrice", 110},   {"findPrice", 120},
            {"leavePrice", 60}};
}

TEST_CASE("The fingerprint changes with each of Chapter 16's fields")
{
    // A change to the data, with the card, the tuning, the encounter and
    // the discovery as they are after it
    struct Variant
    {
        std::string what;
        Fields card;
        Fields tuning;
        Fields encounter;
        Fields discovery;
    };
    const Fields card = testCard();
    const Fields tuning = testTuning();
    const Fields fight = testEncounter();
    const Fields found = testDiscovery();
    const Fields silver = amounted("gain_silver", "10");
    const Fields heal = amounted("heal", "5");
    const auto finding = [](const std::string& id)
    {
        return outcomeOf("gain_find", {{"find", id}});
    };
    const auto adding = [](const std::string& id)
    {
        return outcomeOf("add_card", {{"card", id}});
    };
    std::vector<Variant> variants = {
        {"nothing", card, tuning, fight, found},
        {"a card's mended form", with(card, "mended", R"("test_mended")"),
         tuning, fight, found},
        {"the mended rarity", with(card, "rarity", R"("mended")"), tuning,
         fight, found},
        {"an encounter's id", card, tuning,
         with(fight, "id", R"("test_encounter_2")"), found},
        {"an encounter's zone", card, tuning,
         with(fight, "zone", R"("flooded")"), found},
        {"an encounter's kind", card, tuning,
         with(fight, "kind", R"("hard_fight")"), found},
        {"an encounter's enemy", card, tuning,
         with(fight, "enemies", R"(["drip_bat"])"), found},
        {"an encounter with an enemy more", card, tuning,
         with(fight, "enemies", R"(["pale_crawler", "drip_bat"])"), found},
        {"the order of an encounter's enemies", card, tuning,
         with(fight, "enemies", R"(["drip_bat", "pale_crawler"])"), found},
        {"a discovery's id", card, tuning, fight,
         with(found, "id", R"("test_discovery_2")")},
        {"a discovery's name", card, tuning, fight,
         with(found, "name", R"("Test Discoveries")")},
        {"a discovery's scene", card, tuning, fight,
         with(found, "text", R"("A test scene.")")},
        {"where a name ends and its scene begins", card, tuning, fight,
         with(with(found, "name", R"("Test Discovery A")"), "text",
              R"("test scene")")},
        {"an option's text", card, tuning, fight,
         firstIs("Take 10 silver now", {silver})},
        {"an option more", card, tuning, fight,
         testDiscoveryWith(
             {testOption(), walkAway(), optionWith("Heal 5", {heal})})},
        {"the order of the options", card, tuning, fight,
         testDiscoveryWith({walkAway(), testOption()})},
        {"an outcome's do", card, tuning, fight,
         firstIs("Take 10 silver", {amounted("pay_silver", "10")})},
        {"an outcome's amount", card, tuning, fight,
         firstIs("Take 11 silver", {amounted("gain_silver", "11")})},
        {"an outcome more", card, tuning, fight,
         firstIs("Take 10 silver, and heal 5", {silver, heal})},
        {"the order of the outcomes", card, tuning, fight,
         firstIs("Take 10 silver, and heal 5", {heal, silver})},
        {"an outcome's card", card, tuning, fight,
         firstIs("Take it", {adding(R"("heavy_hammer")")})},
        {"another card", card, tuning, fight,
         firstIs("Take it", {adding(R"("brace")")})},
        {"an outcome's find", card, tuning, fight,
         firstIs("Take it", {finding(R"("glowstone")")})},
        {"another find", card, tuning, fight,
         firstIs("Take it", {finding(R"("old_helmet")")})},
        {"no find, for one at random", card, tuning, fight,
         firstIs("Take it", {outcomeOf("gain_find")})},
        {"the silvers swapped", card,
         with(with(tuning, "fightSilver", "30"), "hardFightSilver", "15"),
         fight, found}};

    // and each of the run's numbers and weights, one more than it is when
    // it's left out
    for (const auto& number : runNumbers())
    {
        variants.push_back({"the run's " + number.first, card,
                            with(tuning, number.first,
                                 std::to_string(number.second + 1)),
                            fight, found});
    }
    const std::vector<std::pair<std::string, std::string>> weights = {
        {"places", R"({"fight": 46})"},    {"places", R"({"hardFight": 13})"},
        {"places", R"({"discovery": 23})"}, {"places", R"({"trader": 10})"},
        {"places", R"({"camp": 13})"},     {"places", R"({"cache": 1})"},
        {"rarities", R"({"common": 61})"}, {"rarities", R"({"uncommon": 31})"},
        {"rarities", R"({"rare": 11})"}};
    for (const auto& weight : weights)
    {
        variants.push_back({weight.first + " " + weight.second, card,
                            with(tuning, weight.first, weight.second), fight,
                            found});
    }

    std::vector<std::uint64_t> prints;
    for (const Variant& variant : variants)
    {
        CAPTURE(variant.what);
        prints.push_back(printOf(variant.card, variant.tuning,
                                 variant.encounter, variant.discovery));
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

TEST_CASE("The fingerprint doesn't change with what Chapter 16 doesn't load")
{
    const std::uint64_t first = printOf(testCard(), testTuning(),
                                        testEncounter(), testDiscovery());

    // The encounters and the discoveries in the other order, with their
    // fields, their options' and their outcomes' the other way round
    const Fields option = optionWith(
        "Take 10 silver",
        {reversed(outcomeOf("gain_silver", {{"amount", "10"}}))});
    const Fields discovery =
        with(reversed(testDiscovery()), "options",
             objectsText({reversed(option), walkAway()}));
    std::vector<Fields> encounters = goodEncounters();
    std::vector<Fields> backwards;
    for (auto one = encounters.rbegin(); one != encounters.rend(); ++one)
    {
        backwards.push_back(reversed(*one));
    }
    const Content loaded = content::loadText(
        withLast(withFirst(dataText("cards.json"), objectText(testCard())),
                 objectText(testMended())),
        dataText("enemies.json"), objectText(testTuning()),
        dataText("finds.json"),
        withLast(objectsText(backwards), objectText(reversed(testEncounter()))),
        withLast(goodDiscoveriesText(), objectText(discovery)));
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.fingerprint == first);

    // An option's outcomes written out as [], and the run's numbers and
    // weights written out as they are when they're left out
    Fields written = with(with(testTuning(), "places", "{}"), "rarities",
                          R"({"common": 60, "uncommon": 30})");
    for (const auto& number : runNumbers())
    {
        written.push_back({number.first, std::to_string(number.second)});
    }
    CHECK(printOf(testCard(), written, testEncounter(),
                  testDiscoveryWith(
                      {testOption(), optionWith("Walk on", {})})) == first);
    CHECK(printOf(testCard(),
                  with(testTuning(), "places",
                       R"({"fight": 45, "cache": 0, "camp": 12})"),
                  testEncounter(), testDiscovery()) == first);
}

TEST_CASE("Handed no encounters.json or discoveries.json, it's another")
{
    const std::string cards = dataText("cards.json");
    const std::string enemies = dataText("enemies.json");
    const std::string tuning = dataText("tuning.json");
    const std::string finds = dataText("finds.json");
    const std::vector<std::optional<std::string>> encounters = {
        std::nullopt, goodEncountersText()};
    const std::vector<std::optional<std::string>> discoveries = {
        std::nullopt, goodDiscoveriesText()};
    std::vector<std::uint64_t> prints;
    for (const auto& encounter : encounters)
    {
        for (const auto& discovery : discoveries)
        {
            const Content loaded = content::loadText(
                cards, enemies, tuning, finds, encounter, discovery);
            REQUIRE(loaded.problems.empty());
            prints.push_back(loaded.fingerprint);
        }
    }
    for (std::size_t one = 0; one < prints.size(); ++one)
    {
        for (std::size_t other = one + 1; other < prints.size(); ++other)
        {
            CAPTURE(one);
            CAPTURE(other);
            CHECK(prints[one] != prints[other]);
        }
    }
}
