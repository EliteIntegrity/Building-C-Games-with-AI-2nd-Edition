// Chapter 8's tests of the data files as a whole: reading them, JSON, each
// file's shape, a field named twice, tuning.json, and the order of the
// problems. Every problem is checked with its file, its entry and its exact
// words, which are the ones docs/DATA.md gives
#include <string>    // std::string, for the files' text
#include <vector>    // std::vector, for problems
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using content::Content;
using content::Problem;
using content::Tuning;

// Checks that nothing was handed over, as with any problem: no catalog, no
// tuning and no fingerprint
static void checkNothingHandedOver(const Content& loaded)
{
    CHECK(loaded.catalog.cards.empty());
    CHECK(loaded.catalog.enemies.empty());
    CHECK(loaded.tuning == Tuning{});
    CHECK(loaded.fingerprint == 0);
}

// The problems with this as tuning.json, and the real cards and enemies
static std::vector<Problem> tuningProblems(const Fields& tuning)
{
    return loadWithTuning(objectText(tuning)).problems;
}

// One problem in tuning.json, whose problems have no entry
static std::vector<Problem> inTuning(const std::string& what)
{
    return {{"tuning.json", "", what}};
}

// The message for a file that isn't valid JSON, stopped at this line
static std::string notJson(int line)
{
    return "isn't valid JSON: reading stopped at line " +
           std::to_string(line);
}

TEST_CASE("loadFolder() names each file it can't read")
{
    // finds.json, from Chapter 11, is the fourth, and encounters.json and
    // discoveries.json, from Chapter 16, the last two
    const Content loaded =
        content::loadFolder(std::string(DATA_DIR) + "/no_such_folder");
    CHECK(loaded.problems ==
          std::vector<Problem>{
              {"cards.json", "", "is missing, or can't be read"},
              {"enemies.json", "", "is missing, or can't be read"},
              {"tuning.json", "", "is missing, or can't be read"},
              {"finds.json", "", "is missing, or can't be read"},
              {"encounters.json", "", "is missing, or can't be read"},
              {"discoveries.json", "", "is missing, or can't be read"}});
    checkNothingHandedOver(loaded);
}

TEST_CASE("A file that isn't JSON says the line reading stopped at")
{
    // A comma missing on line 3, a comma after the last item on line 2, and
    // a comment on line 2. JSON has none of them
    const std::string cards = "[\n"
                              "  {\"id\": \"brace\",\n"
                              "   \"kind\": \"skill\" \"rarity\": \"rare\"}\n"
                              "]\n";
    const std::string enemies = "[{\"id\": \"one\"},\n"
                                " {\"id\": \"two\"}, ]\n";
    const std::string tuning = "{\n"
                               "  // the caver's\n"
                               "  \"startingHealth\": 50\n"
                               "}\n";
    const Content loaded = content::loadText(cards, enemies, tuning);
    CHECK(loaded.problems == std::vector<Problem>{
                                 {"cards.json", "", notJson(3)},
                                 {"enemies.json", "", notJson(2)},
                                 {"tuning.json", "", notJson(2)}});
    checkNothingHandedOver(loaded);

    // That's all that's wrong with a file that can't be read, so the
    // starting deck isn't checked against cards that weren't read
    CHECK(content::loadText(cards, dataText("enemies.json"),
                            dataText("tuning.json"))
              .problems ==
          std::vector<Problem>{{"cards.json", "", notJson(3)}});

    // Nothing at all isn't JSON either
    CHECK(content::loadText(dataText("cards.json"), "",
                            dataText("tuning.json"))
              .problems ==
          std::vector<Problem>{{"enemies.json", "", notJson(1)}});
}

TEST_CASE("A byte order mark and Windows' line ends are allowed")
{
    // The real data's fingerprint has its finds, from Chapter 11, and its
    // encounters and discoveries, from Chapter 16, so they come too
    const std::string mark = "\xEF\xBB\xBF";
    const Content marked =
        content::loadText(mark + dataText("cards.json"),
                          mark + dataText("enemies.json"),
                          mark + dataText("tuning.json"),
                          mark + dataText("finds.json"),
                          mark + realText("encounters.json"),
                          mark + realText("discoveries.json"));
    CHECK(marked.problems.empty());
    CHECK(marked.fingerprint == realData().fingerprint);

    std::string windows;
    for (const char letter : dataText("enemies.json"))
    {
        if (letter == '\n')
        {
            windows += '\r';
        }
        windows += letter;
    }
    const Content crlf =
        content::loadText(dataText("cards.json"), windows,
                          dataText("tuning.json"), dataText("finds.json"),
                          realText("encounters.json"),
                          realText("discoveries.json"));
    CHECK(crlf.problems.empty());
    CHECK(crlf.fingerprint == realData().fingerprint);
}

TEST_CASE("Each file has its shape: a list, or for tuning.json an object")
{
    const Content loaded = content::loadText("{}", R"("bats")", "[50]");
    CHECK(loaded.problems ==
          std::vector<Problem>{
              {"cards.json", "", "must be a list of cards, not an object"},
              {"enemies.json", "", R"(must be a list of enemies, not "bats")"},
              {"tuning.json", "", "must be an object, not a list"}});
    checkNothingHandedOver(loaded);

    // An empty list of enemies is a list
    CHECK(content::loadText("null", "[]", "5").problems ==
          std::vector<Problem>{
              {"cards.json", "", "must be a list of cards, not null"},
              {"tuning.json", "", "must be an object, not 5"}});
}

TEST_CASE("Each card and enemy is an object, named by its place if need be")
{
    CHECK(loadWithCard("5").problems ==
          std::vector<Problem>{
              {"cards.json", "#1", "must be an object, not 5"}});
    CHECK(loadWithEnemy(R"(["test_enemy"])").problems ==
          std::vector<Problem>{
              {"enemies.json", "#1", "must be an object, not a list"}});

    // The place is counted from 1, in the whole file
    const std::string cards = withFirst(
        withFirst(dataText("cards.json"), "true"), objectText(testCard()));
    CHECK(content::loadText(cards, dataText("enemies.json"),
                            dataText("tuning.json"))
              .problems ==
          std::vector<Problem>{
              {"cards.json", "#2", "must be an object, not true"}});
}

TEST_CASE("An object names each field once, and its last value counts")
{
    // In a card, and in one of its effects
    Fields card = testCard();
    card.push_back({"cost", "2"});
    CHECK(loadWithCard(objectText(card)).problems ==
          std::vector<Problem>{{"cards.json", "test_card",
                                R"("cost" appears twice in one object)"}});

    Fields effect = testEffect();
    effect.push_back({"target", R"("hero")"});
    const Content aimed = loadWithCard(objectText(testCardWith({effect})));
    CHECK(aimed.problems ==
          std::vector<Problem>{{"cards.json", "test_card",
                                R"("target" appears twice in one object)"}});

    // The last value is the one checked, so a wrong one is another problem
    Fields worse = testCard();
    worse.push_back({"cost", "-2"});
    CHECK(sorted(loadWithCard(objectText(worse)).problems) ==
          sorted({{"cards.json", "test_card",
                   R"("cost" appears twice in one object)"},
                  {"cards.json", "test_card",
                   R"("cost" must be a whole number from 0 to 999, )"
                   "not -2"}}));

    // In tuning.json, which has no entries
    Fields tuning = testTuning();
    tuning.push_back({"startingHealth", "40"});
    CHECK(tuningProblems(tuning) ==
          inTuning(R"("startingHealth" appears twice in one object)"));
}

TEST_CASE("tuning.json needs its first two fields, and refuses unknown ones")
{
    const Content loaded = loadWithTuning(objectText(testTuning()));
    CHECK(loaded.problems.empty());
    CHECK(loaded.tuning.startingHealth == 50);
    CHECK(loaded.tuning.startingDeck ==
          std::vector<std::string>{"brace", "pick_swing"});

    CHECK(tuningProblems(without(testTuning(), "startingHealth")) ==
          inTuning(R"("startingHealth" is missing)"));
    CHECK(tuningProblems(without(testTuning(), "startingDeck")) ==
          inTuning(R"("startingDeck" is missing)"));
    CHECK(tuningProblems(with(testTuning(), "startingLight", "6")) ==
          inTuning(R"("startingLight" isn't a field of tuning.json)"));
}

TEST_CASE("startingHealth is a whole number from 1 to 999")
{
    CHECK(tuningProblems(with(testTuning(), "startingHealth", "1")).empty());
    CHECK(
        tuningProblems(with(testTuning(), "startingHealth", "999")).empty());

    const std::vector<Wrong> wrong = {
        {"0", "0"},         {"-50", "-50"},       {"1000", "1000"},
        {"50.5", "50.5"},   {"5e1", "50.0"},      {R"("50")", R"("50")"},
        {"null", "null"},   {"[50]", "a list"},   {"4294967346", "4294967346"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(tuningProblems(
                  with(testTuning(), "startingHealth", value.written)) ==
              inTuning(R"("startingHealth" must be a whole number from 1 )"
                       "to 999, not " +
                       value.shown));
    }
}

TEST_CASE("The starting deck is a list of the ids of cards in cards.json")
{
    CHECK(tuningProblems(with(testTuning(), "startingDeck",
                              R"(["trim_the_wick", "brace", "brace"])"))
              .empty());

    const std::string list = R"("startingDeck" must be a list of card ids, )";
    CHECK(tuningProblems(with(testTuning(), "startingDeck", R"("brace")")) ==
          inTuning(list + R"(not "brace")"));
    CHECK(tuningProblems(with(testTuning(), "startingDeck", "{}")) ==
          inTuning(list + "not an object"));
    CHECK(tuningProblems(with(testTuning(), "startingDeck", "[]")) ==
          inTuning(R"("startingDeck" must have at least one card)"));

    // Each id that isn't a card's is named once, however often it's there.
    // An enemy's id isn't a card's, and nor is anything but text
    const std::vector<Problem> problems = tuningProblems(
        with(testTuning(), "startingDeck",
             R"(["brace", "spade", "pale_crawler", "spade", 7, "Brace"])"));
    const std::string notCard = ", which isn't a card in cards.json";
    CHECK(sorted(problems) ==
          sorted({{"tuning.json", "",
                   R"("startingDeck" names "spade")" + notCard},
                  {"tuning.json", "",
                   R"("startingDeck" names "pale_crawler")" + notCard},
                  {"tuning.json", "", R"("startingDeck" names 7)" + notCard},
                  {"tuning.json", "",
                   R"("startingDeck" names "Brace")" + notCard}}));
}

TEST_CASE("The starting deck may name cards with problems of their own")
{
    // This Brace's cost is wrong, and this Pick Swing's id isn't an id, but
    // the deck can still name them as they're written, so that's all that's
    // wrong
    const std::string cards =
        "[" +
        objectText(
            with(with(testCard(), "id", R"("brace")"), "cost", "-1")) +
        ", " + objectText(with(testCard(), "id", R"("Pick_Swing")")) + "]";
    const Content loaded = content::loadText(
        cards, dataText("enemies.json"),
        R"({"startingHealth": 50, "startingDeck": ["brace", "Pick_Swing"]})");
    CHECK(loaded.problems ==
          std::vector<Problem>{
              {"cards.json", "brace",
               R"("cost" must be a whole number from 0 to 999, not -1)"},
              {"cards.json", "#2",
               R"("id" must be lowercase letters, digits and underscores, )"
               R"(starting with a letter, not "Pick_Swing")"}});
}

TEST_CASE("The loader reports every problem, file by file and entry by entry")
{
    // Two bad cards first in cards.json, one with two problems and then one
    // with one. Then a bad enemy, and a tuning.json with two problems. Gear
    // has been a kind since Chapter 11, so the second card's is a potion
    const std::string first = objectText(
        with(with(testCard(), "cost", "-1"), "rarity", R"("epic")"));
    const std::string second = objectText(with(
        with(testCard(), "id", R"("second_card")"), "kind", R"("potion")"));
    const std::string cards =
        withFirst(withFirst(dataText("cards.json"), second), first);
    const std::string enemies =
        withFirst(dataText("enemies.json"),
                  objectText(with(testEnemy(), "health", "0")));
    const std::string tuning =
        objectText(with(with(testTuning(), "startingHealth", "0"),
                        "startingDeck", R"(["brace", "spade"])"));
    const Content loaded = content::loadText(cards, enemies, tuning);

    // The first card's two come first, in the code's order, then the second
    // card's, then the enemy's, then tuning.json's two
    REQUIRE(loaded.problems.size() == 6);
    const std::vector<Problem> both(loaded.problems.begin(),
                                    loaded.problems.begin() + 2);
    CHECK(sorted(both) ==
          sorted({{"cards.json", "test_card",
                   R"("cost" must be a whole number from 0 to 999, not -1)"},
                  {"cards.json", "test_card",
                   R"("rarity" must be starter, common, uncommon, rare or )"
                   R"(mended, not "epic")"}}));
    CHECK(loaded.problems[2] ==
          Problem{"cards.json", "second_card",
                  R"("kind" must be attack, skill or gear, not "potion")"});
    CHECK(loaded.problems[3] ==
          Problem{"enemies.json", "test_enemy",
                  R"("health" must be a whole number from 1 to 999, not 0)"});
    const std::vector<Problem> last(loaded.problems.begin() + 4,
                                    loaded.problems.end());
    CHECK(sorted(last) ==
          sorted({{"tuning.json", "",
                   R"("startingHealth" must be a whole number from 1 to )"
                   "999, not 0"},
                  {"tuning.json", "",
                   R"("startingDeck" names "spade", which isn't a card in )"
                   "cards.json"}}));

    // With any problem, nothing is handed over, so nothing half loaded can
    // be played
    checkNothingHandedOver(loaded);
}
