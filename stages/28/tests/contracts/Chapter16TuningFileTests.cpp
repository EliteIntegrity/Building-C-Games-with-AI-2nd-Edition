// Chapter 16's tests of tuning.json's run numbers: each is the design's
// number, or the contract's placeholder, when it's left out, as
// rules::RunTuning has it; each loads as it's given, in its range; and the
// place and rarity weights are objects of their own, each weight from 0 to
// 999. The real cards, enemies and finds come with each tuning.json, and
// each problem is checked with docs/DATA.md's exact words
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for the numbers and problems
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/Map.h"
#include "rules/Tuning.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;
using content::Problem;

namespace
{

// One of the run's numbers: its field's name in tuning.json, the least and
// the most it may be, what it is when it's left out, and where RunTuning
// keeps it
struct RunNumber
{
    std::string field;
    int least;
    int most;
    int leftOut;
    int RunTuning::*member;
};

// One of the place weights: its field's name, what it is when it's left
// out, and where PlaceWeights keeps it
struct PlaceWeight
{
    std::string field;
    int leftOut;
    int PlaceWeights::*member;
};

// One of the rarity weights, in the same way
struct RarityWeight
{
    std::string field;
    int leftOut;
    int RarityWeights::*member;
};

}

// The run's numbers, as docs/DATA.md lists them
static std::vector<RunNumber> runNumbers()
{
    using T = RunTuning;
    return {{"lamp", 0, 10, 6, &T::lamp},
            {"restHeal", 1, 999, 15, &T::restHeal},
            {"trim", 1, 10, 1, &T::trim},
            {"rewardCards", 1, 5, 3, &T::rewardCards},
            {"traderCards", 0, 10, 5, &T::traderCards},
            {"traderFinds", 0, 5, 2, &T::traderFinds},
            {"mapSight", 0, 12, 3, &T::mapSight},
            {"startingSilver", 0, 999, 50, &T::startingSilver},
            {"fightSilver", 0, 999, 15, &T::fightSilver},
            {"hardFightSilver", 0, 999, 30, &T::hardFightSilver},
            {"commonPrice", 0, 999, 45, &T::commonPrice},
            {"uncommonPrice", 0, 999, 70, &T::uncommonPrice},
            {"rarePrice", 0, 999, 110, &T::rarePrice},
            {"findPrice", 0, 999, 120, &T::findPrice},
            {"leavePrice", 0, 999, 60, &T::leavePrice}};
}

// The place weights, as docs/DATA.md lists them
static std::vector<PlaceWeight> placeWeights()
{
    using W = PlaceWeights;
    return {{"fight", 45, &W::fight},         {"hardFight", 12, &W::hardFight},
            {"discovery", 22, &W::discovery}, {"trader", 9, &W::trader},
            {"camp", 12, &W::camp},           {"cache", 0, &W::cache}};
}

// The rarity weights, as docs/DATA.md lists them
static std::vector<RarityWeight> rarityWeights()
{
    using W = RarityWeights;
    return {{"common", 60, &W::common},
            {"uncommon", 30, &W::uncommon},
            {"rare", 10, &W::rare}};
}

// The problems with this as tuning.json, and the real cards, enemies and
// finds
static std::vector<Problem> tuningProblems(const Fields& tuning)
{
    return loadWithTuning(objectText(tuning)).problems;
}

// One problem in tuning.json, whose problems have no entry
static std::vector<Problem> inTuning(const std::string& what)
{
    return {{"tuning.json", "", what}};
}

// The run's numbers with this as tuning.json, which must load with no
// problems
static RunTuning runOf(const Fields& tuning)
{
    const Content loaded = loadWithTuning(objectText(tuning));
    REQUIRE(loaded.problems.empty());
    return loaded.tuning.run;
}

// The values a whole number from least to most is refused for, as they're
// written and as a problem shows them
static std::vector<Wrong> outside(int least, int most)
{
    return {{std::to_string(least - 1), std::to_string(least - 1)},
            {std::to_string(most + 1), std::to_string(most + 1)},
            {"1.5", "1.5"},
            {"2e0", "2.0"},
            {R"("2")", R"("2")"},
            {"null", "null"},
            {"true", "true"},
            {"[2]", "a list"}};
}

TEST_CASE("Left out, the run's numbers are the design's and placeholders")
{
    const RunTuning run = runOf(testTuning());
    CHECK(run == RunTuning{});

    // The design's: the lamp at 6, a rest of 15, a trim of 1, three cards
    // after a fight, a trader's five cards and two finds, and a lamplight
    // that reaches three levels down the map
    CHECK(run.lamp == 6);
    CHECK(run.restHeal == 15);
    CHECK(run.trim == 1);
    CHECK(run.rewardCards == 3);
    CHECK(run.traderCards == 5);
    CHECK(run.traderFinds == 2);
    CHECK(run.mapSight == 3);

    // and the placeholders, as the table in docs/DATA.md has them
    for (const RunNumber& number : runNumbers())
    {
        CAPTURE(number.field);
        CHECK(run.*number.member == number.leftOut);
    }
    for (const PlaceWeight& weight : placeWeights())
    {
        CAPTURE(weight.field);
        CHECK(run.places.*weight.member == weight.leftOut);
    }
    for (const RarityWeight& weight : rarityWeights())
    {
        CAPTURE(weight.field);
        CHECK(run.rarities.*weight.member == weight.leftOut);
    }

    // and the tuning's other numbers are as they were
    const Content loaded = loadWithTuning(objectText(testTuning()));
    CHECK(loaded.tuning.startingHealth == 50);
    CHECK(loaded.tuning.startingDeck ==
          std::vector<std::string>{"brace", "pick_swing"});
}

TEST_CASE("tuning.json may give each of the run's numbers, in its range")
{
    for (const RunNumber& number : runNumbers())
    {
        CAPTURE(number.field);
        for (const int value : {number.least, number.most})
        {
            CAPTURE(value);
            RunTuning expected;
            expected.*number.member = value;
            CHECK(runOf(with(testTuning(), number.field,
                             std::to_string(value))) == expected);
        }

        // Written as it is when it's left out, it loads the same
        CHECK(runOf(with(testTuning(), number.field,
                         std::to_string(number.leftOut))) == RunTuning{});
    }

    // All of them at once
    Fields all = testTuning();
    RunTuning expected;
    for (const RunNumber& number : runNumbers())
    {
        all.push_back({number.field, std::to_string(number.least)});
        expected.*number.member = number.least;
    }
    CHECK(runOf(all) == expected);
}

TEST_CASE("Each of the run's numbers is a whole number in its range")
{
    for (const RunNumber& number : runNumbers())
    {
        CAPTURE(number.field);
        const std::string rule =
            "\"" + number.field + "\" must be a whole number from " +
            std::to_string(number.least) + " to " +
            std::to_string(number.most) + ", not ";
        for (const Wrong& value : outside(number.least, number.most))
        {
            CAPTURE(value.written);
            CHECK(tuningProblems(with(testTuning(), number.field,
                                      value.written)) ==
                  inTuning(rule + value.shown));
        }
    }
}

TEST_CASE("The weights are objects, and each weight left out is its own")
{
    // Given in full
    Fields places;
    Fields rarities;
    PlaceWeights placed;
    RarityWeights rared;
    int next = 1;
    for (const PlaceWeight& weight : placeWeights())
    {
        places.push_back({weight.field, std::to_string(next)});
        placed.*weight.member = next++;
    }
    for (const RarityWeight& weight : rarityWeights())
    {
        rarities.push_back({weight.field, std::to_string(next)});
        rared.*weight.member = next++;
    }
    const RunTuning full =
        runOf(with(with(testTuning(), "places", objectText(places)),
                   "rarities", objectText(rarities)));
    CHECK(full.places == placed);
    CHECK(full.rarities == rared);

    // Given in part, the rest are as they are when they're left out
    PlaceWeights some;
    some.camp = 0;
    some.cache = 7;
    CHECK(runOf(with(testTuning(), "places", R"({"camp": 0, "cache": 7})"))
              .places == some);
    RarityWeights rare;
    rare.rare = 999;
    CHECK(runOf(with(testTuning(), "rarities", R"({"rare": 999})"))
              .rarities == rare);

    // and as {}, they're all as they are when they're left out
    CHECK(runOf(with(with(testTuning(), "places", "{}"), "rarities", "{}")) ==
          RunTuning{});
}

TEST_CASE("Each weight is a whole number from 0 to 999")
{
    for (const PlaceWeight& weight : placeWeights())
    {
        CAPTURE(weight.field);
        for (const int value : {0, 999})
        {
            PlaceWeights expected;
            expected.*weight.member = value;
            CHECK(runOf(with(testTuning(), "places",
                             "{\"" + weight.field + "\": " +
                                 std::to_string(value) + "}"))
                      .places == expected);
        }
        const std::string rule = "places: \"" + weight.field +
                                 "\" must be a whole number from 0 to 999, "
                                 "not ";
        for (const Wrong& value : outside(0, 999))
        {
            CAPTURE(value.written);
            CHECK(tuningProblems(with(testTuning(), "places",
                                      "{\"" + weight.field + "\": " +
                                          value.written + "}")) ==
                  inTuning(rule + value.shown));
        }
    }
    for (const RarityWeight& weight : rarityWeights())
    {
        CAPTURE(weight.field);
        const std::string rule = "rarities: \"" + weight.field +
                                 "\" must be a whole number from 0 to 999, "
                                 "not ";
        for (const Wrong& value : outside(0, 999))
        {
            CAPTURE(value.written);
            CHECK(tuningProblems(with(testTuning(), "rarities",
                                      "{\"" + weight.field + "\": " +
                                          value.written + "}")) ==
                  inTuning(rule + value.shown));
        }
    }
}

TEST_CASE("The weights' objects have only the weights' fields")
{
    for (const std::string object : {"places", "rarities"})
    {
        CAPTURE(object);
        const std::string rule = "\"" + object + "\" must be an object, not ";
        const std::vector<Wrong> wrong = {{"5", "5"},
                                          {"[]", "a list"},
                                          {R"("fight")", R"("fight")"},
                                          {"null", "null"}};
        for (const Wrong& value : wrong)
        {
            CAPTURE(value.written);
            CHECK(tuningProblems(with(testTuning(), object, value.written)) ==
                  inTuning(rule + value.shown));
        }
    }

    // A kind of place's word isn't a weight's field, and nor is a boss, or a
    // rarity that's never offered
    for (const std::string field : {"boss", "Fight", "hard_fight", "map"})
    {
        CAPTURE(field);
        CHECK(tuningProblems(with(testTuning(), "places",
                                  "{\"" + field + "\": 1}")) ==
              inTuning("places: \"" + field +
                       "\" isn't a field of the place weights"));
    }
    for (const std::string field : {"starter", "mended", "Common"})
    {
        CAPTURE(field);
        CHECK(tuningProblems(with(testTuning(), "rarities",
                                  "{\"" + field + "\": 1}")) ==
              inTuning("rarities: \"" + field +
                       "\" isn't a field of the rarity weights"));
    }

    // A weight's field isn't tuning.json's own
    CHECK(tuningProblems(with(testTuning(), "camp", "12")) ==
          inTuning(R"("camp" isn't a field of tuning.json)"));
}

TEST_CASE("A field twice among the weights is tuning.json's problem")
{
    CHECK(tuningProblems(with(testTuning(), "places",
                              R"({"camp": 1, "camp": 2})")) ==
          inTuning(R"("camp" appears twice in one object)"));
    CHECK(tuningProblems(with(testTuning(), "rarities",
                              R"({"rare": 1, "common": 3, "rare": 2})")) ==
          inTuning(R"("rare" appears twice in one object)"));

    // and so is one of the run's numbers twice
    Fields twice = testTuning();
    twice.push_back({"lamp", "4"});
    twice.push_back({"lamp", "5"});
    CHECK(tuningProblems(twice) ==
          inTuning(R"("lamp" appears twice in one object)"));
}

TEST_CASE("The run's numbers' problems are tuning.json's, with its others")
{
    const Fields tuning =
        with(with(with(testTuning(), "startingHealth", "0"), "lamp", "11"),
             "places", R"({"camp": -1})");
    CHECK(sorted(tuningProblems(tuning)) ==
          sorted({{"tuning.json", "",
                   R"("startingHealth" must be a whole number from 1 to )"
                   "999, not 0"},
                  {"tuning.json", "",
                   R"("lamp" must be a whole number from 0 to 10, not 11)"},
                  {"tuning.json", "",
                   R"(places: "camp" must be a whole number from 0 to 999, )"
                   "not -1"}}));

    // With any problem, nothing is handed over, the run's numbers too
    const Content loaded = loadWithTuning(objectText(tuning));
    CHECK(loaded.tuning == content::Tuning{});
    CHECK(loaded.tuning.run == RunTuning{});
    CHECK(loaded.fingerprint == 0);
}
