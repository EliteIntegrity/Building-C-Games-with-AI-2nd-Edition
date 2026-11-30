// Chapter 8's tests of the fingerprint: a hash of everything that was
// loaded, which changes when any name, number or text does, but not with
// spaces, line breaks or anything else that isn't loaded
#include <cstddef>   // std::size_t, for counting
#include <cstdint>   // std::uint64_t, for fingerprints
#include <string>    // std::string, for JSON as text
#include <utility>   // std::pair, for the run's numbers, from Chapter 16
#include <vector>    // std::vector, for variants and fingerprints
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/Tuning.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using content::Content;

// The JSON with each character outside its strings changed this way.
// Change is called with each such character, and gives what to write
template <typename Change>
static std::string outsideStrings(const std::string& json, Change change)
{
    std::string text;
    bool inString = false;
    bool escaped = false;
    for (const char letter : json)
    {
        if (inString)
        {
            text += letter;
            if (escaped)
            {
                escaped = false;
            }
            else if (letter == '\\')
            {
                escaped = true;
            }
            else if (letter == '"')
            {
                inString = false;
            }
            continue;
        }
        if (letter == '"')
        {
            inString = true;
            text += letter;
            continue;
        }
        text += change(letter);
    }
    return text;
}

// The JSON with no spaces or line breaks between its parts
static std::string squeezed(const std::string& json)
{
    return outsideStrings(json, [](char letter)
                          {
                              const bool space = letter == ' ' ||
                                                 letter == '\t' ||
                                                 letter == '\r' ||
                                                 letter == '\n';
                              return space ? std::string()
                                           : std::string(1, letter);
                          });
}

// The JSON with a Windows line end and some spaces after every brace,
// bracket, comma and colon
static std::string spread(const std::string& json)
{
    return outsideStrings(json, [](char letter)
                          {
                              std::string text(1, letter);
                              if (letter == '{' || letter == '[' ||
                                  letter == ',' || letter == ':')
                              {
                                  text += "\r\n    ";
                              }
                              return text;
                          });
}

// The fingerprint of the data in these texts, which must load with no
// problems. finds.json, from Chapter 11, is the real one unless it's given,
// and so are encounters.json and discoveries.json, from Chapter 16, always
static std::uint64_t fingerprintOf(
    const std::string& cards, const std::string& enemies,
    const std::string& tuning,
    const std::string& finds = dataText("finds.json"))
{
    const Content loaded =
        content::loadText(cards, enemies, tuning, finds,
                          realText("encounters.json"),
                          realText("discoveries.json"));
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.fingerprint != 0);
    return loaded.fingerprint;
}

// From Chapter 16: the fields, of these, whose numbers in the real data
// aren't as they are when they're left out, as they're written in
// tuning.json
template <typename Numbers>
static Fields givenOf(
    const Numbers& real,
    const std::vector<std::pair<std::string, int Numbers::*>>& fields)
{
    const Numbers plain{};
    Fields given;
    for (const auto& field : fields)
    {
        if (real.*field.second != plain.*field.second)
        {
            given.push_back(
                {field.first, std::to_string(real.*field.second)});
        }
    }
    return given;
}

// From Chapter 16: the run's numbers that the real tuning.json gives, and
// that aren't as they are when they're left out, as it would write them
static Fields realRunNumbers()
{
    using T = rules::RunTuning;
    const T& run = realData().tuning.run;
    Fields given = givenOf<T>(
        run, {{"lamp", &T::lamp},
              {"restHeal", &T::restHeal},
              {"trim", &T::trim},
              {"rewardCards", &T::rewardCards},
              {"traderCards", &T::traderCards},
              {"traderFinds", &T::traderFinds},
              {"mapSight", &T::mapSight},
              {"startingSilver", &T::startingSilver},
              {"fightSilver", &T::fightSilver},
              {"hardFightSilver", &T::hardFightSilver},
              {"commonPrice", &T::commonPrice},
              {"uncommonPrice", &T::uncommonPrice},
              {"rarePrice", &T::rarePrice},
              {"findPrice", &T::findPrice},
              {"leavePrice", &T::leavePrice}});
    using P = rules::PlaceWeights;
    const Fields places = givenOf<P>(
        run.places, {{"fight", &P::fight},
                     {"hardFight", &P::hardFight},
                     {"discovery", &P::discovery},
                     {"trader", &P::trader},
                     {"camp", &P::camp},
                     {"cache", &P::cache}});
    using R = rules::RarityWeights;
    const Fields rarities = givenOf<R>(
        run.rarities, {{"common", &R::common},
                       {"uncommon", &R::uncommon},
                       {"rare", &R::rare}});
    if (!places.empty())
    {
        given.push_back({"places", objectText(places)});
    }
    if (!rarities.empty())
    {
        given.push_back({"rarities", objectText(rarities)});
    }
    return given;
}

// The real tuning.json as fields, from what the real data folder loaded,
// and from Chapter 16, with the run's numbers it gives
static Fields realTuning()
{
    std::vector<std::string> ids;
    for (const std::string& id : realData().tuning.startingDeck)
    {
        ids.push_back("\"" + id + "\"");
    }
    Fields tuning = {{"startingHealth",
                      std::to_string(realData().tuning.startingHealth)},
                     {"startingDeck", listText(ids)}};
    for (const auto& field : realRunNumbers())
    {
        tuning.push_back(field);
    }
    return tuning;
}

TEST_CASE("The fingerprint is the same for the same data, however written")
{
    REQUIRE(realData().problems.empty());
    const std::uint64_t real = realData().fingerprint;
    REQUIRE(real != 0);
    const std::string cards = dataText("cards.json");
    const std::string enemies = dataText("enemies.json");
    const std::string tuning = dataText("tuning.json");
    const std::string finds = dataText("finds.json");

    // With no spaces and line breaks, or with more and Windows' own
    CHECK(fingerprintOf(squeezed(cards), squeezed(enemies), squeezed(tuning),
                        squeezed(finds)) == real);
    CHECK(fingerprintOf(spread(cards), spread(enemies), spread(tuning),
                        spread(finds)) == real);

    // Spaces inside text are part of it, so that's no squeeze
    CHECK(squeezed(cards).find("Pick Swing") != std::string::npos);

    // With tuning.json's fields the other way round
    CHECK(fingerprintOf(cards, enemies, objectText(realTuning())) == real);
    CHECK(fingerprintOf(cards, enemies,
                        objectText(reversed(realTuning()))) == real);

    // With Test Card and Test Enemy first, and with them last and every
    // object's fields the other way round, which isn't loaded either
    const std::uint64_t first =
        fingerprintOf(withFirst(cards, objectText(testCard())),
                      withFirst(enemies, objectText(testEnemy())), tuning);
    const Fields card = with(reversed(testCard()), "effects",
                             listText({objectText(reversed(testEffect()))}));
    const Fields move = with(reversed(testMove()), "effects",
                             listText({objectText(reversed(jabEffect()))}));
    const Fields enemy = with(reversed(testEnemy()), "moves",
                              listText({objectText(move)}));
    CHECK(fingerprintOf(withLast(cards, objectText(card)),
                        withLast(enemies, objectText(enemy)),
                        tuning) == first);

    // With times of 1 written out, as it is when it's left out
    const Fields once = with(testEffect(), "times", "1");
    CHECK(fingerprintOf(withFirst(cards, objectText(testCardWith({once}))),
                        withFirst(enemies, objectText(testEnemy())),
                        tuning) == first);
    CHECK(first != real);
}

TEST_CASE("The fingerprint changes with anything that's loaded")
{
    // A change to the data, with Test Card, Test Enemy and the test tuning
    // as they are after it
    struct Variant
    {
        std::string what;
        Fields card;
        Fields enemy;
        Fields tuning;
    };

    const Fields card = testCard();
    const Fields enemy = testEnemy();
    const Fields tuning = testTuning();
    const Fields draw = {{"do", R"("draw")"}, {"amount", "1"}};
    const Fields feint = {{"id", R"("feint")"},
                          {"name", R"("Feint")"},
                          {"kind", R"("trick")"},
                          {"effects",
                           R"([{"do": "change_light", "amount": -1}])"}};
    const std::string guardJab =
        R"([{"do": "guard", "amount": 2, "target": "self"}])";
    const std::string twice = R"("Gain 2 Guard, then draw a card")";

    const std::vector<Variant> variants = {
        {"nothing", card, enemy, tuning},
        {"a card's id", with(card, "id", R"("test_card_2")"), enemy, tuning},
        {"a card's name", with(card, "name", R"("Test Cards")"), enemy,
         tuning},
        {"a card's text", with(card, "text", R"("Gain 2 Guard.")"), enemy,
         tuning},
        {"where a name ends and its text begins",
         with(with(card, "name", R"("Test Card Gain")"), "text",
              R"("2 Guard")"),
         enemy, tuning},
        {"a card's kind", with(card, "kind", R"("attack")"), enemy, tuning},
        {"a card's rarity", with(card, "rarity", R"("uncommon")"), enemy,
         tuning},
        {"a card's cost", with(card, "cost", "2"), enemy, tuning},
        {"what an effect does",
         testCardWith({with(testEffect(), "do", R"("damage")")}), enemy,
         tuning},
        {"an effect's amount",
         with(testCardWith({with(testEffect(), "amount", "3")}), "text",
              R"("Gain 3 Guard")"),
         enemy, tuning},
        {"an effect's times",
         testCardWith({with(testEffect(), "times", "2")}), enemy, tuning},
        {"an effect's target",
         testCardWith({with(testEffect(), "target", R"("hero")")}), enemy,
         tuning},
        {"a card with two effects",
         with(testCardWith({testEffect(), draw}), "text", twice), enemy,
         tuning},
        {"the order of a card's effects",
         with(testCardWith({draw, testEffect()}), "text", twice), enemy,
         tuning},
        {"an enemy's id", card, with(enemy, "id", R"("test_enemy_2")"),
         tuning},
        {"an enemy's name", card, with(enemy, "name", R"("Test Foe")"),
         tuning},
        {"an enemy's health", card, with(enemy, "health", "13"), tuning},
        {"a move's id", card,
         testEnemyWith({with(testMove(), "id", R"("poke")")}, {"poke"}),
         tuning},
        {"a move's name", card,
         testEnemyWith({with(testMove(), "name", R"("Poke")")}, {"jab"}),
         tuning},
        {"a move's kind and effects", card,
         testEnemyWith({with(with(testMove(), "kind", R"("guard")"),
                             "effects", guardJab)},
                       {"jab"}),
         tuning},
        {"a move's amount", card,
         testEnemyWith(
             {with(testMove(), "effects",
                   R"([{"do": "damage", "amount": 3, "target": "hero"}])")},
             {"jab"}),
         tuning},
        {"an enemy with two moves", card,
         testEnemyWith({testMove(), feint}, {"jab", "feint"}), tuning},
        {"the order of an enemy's moves", card,
         testEnemyWith({feint, testMove()}, {"jab", "feint"}), tuning},
        {"the order of a pattern", card,
         testEnemyWith({testMove(), feint}, {"feint", "jab"}), tuning},
        {"a pattern's length", card,
         testEnemyWith({testMove()}, {"jab", "jab"}), tuning},
        {"the starting health", card, enemy,
         with(tuning, "startingHealth", "51")},
        {"the order of the starting deck", card, enemy,
         with(tuning, "startingDeck", R"(["pick_swing", "brace"])")},
        {"a card more in the starting deck", card, enemy,
         with(tuning, "startingDeck", R"(["brace", "pick_swing", "brace"])")}};

    std::vector<std::uint64_t> prints;
    for (const Variant& variant : variants)
    {
        CAPTURE(variant.what);
        prints.push_back(fingerprintOf(
            withFirst(dataText("cards.json"), objectText(variant.card)),
            withFirst(dataText("enemies.json"), objectText(variant.enemy)),
            objectText(variant.tuning)));
    }

    // No two are the same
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

TEST_CASE("The fingerprint is 0 when there are problems")
{
    const Content loaded =
        loadWithCard(objectText(with(testCard(), "cost", "-1")));
    REQUIRE_FALSE(loaded.problems.empty());
    CHECK(loaded.fingerprint == 0);
}
