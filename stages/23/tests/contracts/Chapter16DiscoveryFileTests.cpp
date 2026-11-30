// Chapter 16's tests of discoveries.json: the file, a discovery's fields,
// its id, name and text, its two or three options, and an option's fields,
// and what the loader hands over. Each discovery is put first among the good
// discoveries, so the problems are all its own, and each problem is checked
// with its file, its entry and docs/DATA.md's exact words. The outcomes, and
// what an option and a discovery must have of them, are in
// Chapter16OutcomeFileTests.cpp
#include <optional>  // std::nullopt, for a file a load is handed none of
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for problems, options and outcomes
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/Outcome.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;
using content::Problem;

// The problems with this discovery first among the good discoveries
static std::vector<Problem> problemsWith(const Fields& discovery)
{
    return loadWithDiscovery(discovery).problems;
}

// One problem with Test Discovery, whose entry is its id
static std::vector<Problem> testDiscoveryProblem(const std::string& what)
{
    return {{"discoveries.json", "test_discovery", what}};
}

// One problem with the whole of discoveries.json, whose entry is empty
static Problem wholeFile(const std::string& what)
{
    return {"discoveries.json", "", what};
}

// Test Discovery whose options are these, each as it's written
static Fields optionsAre(const std::vector<std::string>& options)
{
    return with(testDiscovery(), "options", listText(options));
}

TEST_CASE("Test Discovery breaks no rule, and loads as the rules have it")
{
    const Content loaded = loadWithDiscovery(testDiscovery());
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.fingerprint != 0);
    CHECK(loaded.catalog.discoveries.size() == 2);
    const DiscoveryDef* found =
        loaded.catalog.findDiscovery("test_discovery");
    REQUIRE(found != nullptr);
    CHECK(found->id == "test_discovery");
    CHECK(found->name == "Test Discovery");
    CHECK(found->text == "A test scene");
    CHECK(found->options ==
          std::vector<OptionDef>{
              {"Take 10 silver", {Outcome{OutcomeKind::GainSilver, 10}}},
              {"Walk on", {}}});
    CHECK(loaded.catalog.findDiscovery("no_such") == nullptr);

    // The Old Camp's find is left out, for one at random
    const DiscoveryDef& camp = loaded.catalog.discoveries.at("old_camp");
    CHECK(camp.name == "The Old Camp");
    CHECK(camp.options ==
          std::vector<OptionDef>{
              {"Search the pack", {Outcome{OutcomeKind::GainFind}}},
              {"Take their 25 silver",
               {Outcome{OutcomeKind::GainSilver, 25}}}});

    // Handed no discoveries.json, as the tests from before Chapter 16 are,
    // the catalog has none, and nothing is asked of them
    const Content none = content::loadText(
        dataText("cards.json"), dataText("enemies.json"),
        dataText("tuning.json"), dataText("finds.json"),
        goodEncountersText());
    CHECK(none.problems.empty());
    CHECK(none.catalog.discoveries.empty());
    CHECK(none.catalog.encounters.size() == 7);
}

TEST_CASE("Every outcome's do is one of its words, as the rules have it")
{
    // What each one is, with the text its option needs, and what it loads
    // as
    struct Word
    {
        std::string word;
        Fields rest;
        std::string text;
        Outcome loads;
    };
    using O = OutcomeKind;
    const std::vector<Word> words = {
        {"heal", {{"amount", "5"}}, "Heal 5", {O::Heal, 5}},
        {"lose_health", {{"amount", "6"}}, "Lose 6", {O::LoseHealth, 6}},
        {"gain_silver", {{"amount", "7"}}, "Take 7", {O::GainSilver, 7}},
        {"pay_silver", {{"amount", "8"}}, "Pay 8", {O::PaySilver, 8}},
        {"gain_find", {{"find", R"("glowstone")"}}, "Take the stone",
         {O::GainFind, 0, "", "glowstone"}},
        {"gain_find", {}, "Search", {O::GainFind}},
        {"add_card", {{"card", R"("heavy_hammer")"}}, "Take the hammer",
         {O::AddCard, 0, "heavy_hammer"}},
        {"pick_card", {{"amount", "3"}}, "Choose one of 3", {O::PickCard, 3}},
        {"leave_card", {}, "Leave a card", {O::LeaveCard}},
        {"mend_card", {}, "Mend a card", {O::MendCard}},
        {"trim_lamp", {{"amount", "2"}}, "Trim it by 2", {O::TrimLamp, 2}}};
    for (const Word& word : words)
    {
        CAPTURE(word.word);
        const Content loaded = loadWithDiscovery(testDiscoveryWith(
            {optionWith(word.text, {outcomeOf(word.word, word.rest)}),
             walkAway()}));
        REQUIRE(loaded.problems.empty());
        REQUIRE(loaded.catalog.discoveries.at("test_discovery")
                    .options.size() == 2);
        const OptionDef& option =
            loaded.catalog.discoveries.at("test_discovery").options[0];
        CHECK(option.text == word.text);
        CHECK(option.outcomes == std::vector<Outcome>{word.loads});
    }
}

TEST_CASE("discoveries.json is a list of discoveries, whose problems come last")
{
    CHECK(loadWithDiscoveries("{}").problems ==
          std::vector<Problem>{
              wholeFile("must be a list of discoveries, not an object")});
    CHECK(loadWithDiscoveries(R"("old_camp")").problems ==
          std::vector<Problem>{
              wholeFile(R"(must be a list of discoveries, not "old_camp")")});
    CHECK(loadWithDiscoveries("").problems ==
          std::vector<Problem>{
              wholeFile("isn't valid JSON: reading stopped at line 1")});

    // It has at least one discovery, since a map may have a place for one
    CHECK(loadWithDiscoveries("[]").problems ==
          std::vector<Problem>{wholeFile("must have at least one discovery")});

    // discoveries.json comes after encounters.json, and with any problem,
    // nothing is handed over
    const Content both = content::loadText(
        dataText("cards.json"), dataText("enemies.json"),
        dataText("tuning.json"), dataText("finds.json"), "7", "8");
    CHECK(both.problems ==
          std::vector<Problem>{
              {"encounters.json", "", "must be a list of encounters, not 7"},
              wholeFile("must be a list of discoveries, not 8")});
    CHECK(both.catalog.discoveries.empty());
    CHECK(both.fingerprint == 0);

    const Content bad = loadWithDiscovery(with(testDiscovery(), "name", "5"));
    REQUIRE_FALSE(bad.problems.empty());
    CHECK(bad.catalog.discoveries.empty());
    CHECK(bad.fingerprint == 0);
}

TEST_CASE("Each discovery is an object, named by its place if need be")
{
    CHECK(loadWithDiscoveries(withFirst(goodDiscoveriesText(), "5"))
              .problems ==
          std::vector<Problem>{
              {"discoveries.json", "#1", "must be an object, not 5"}});
    const std::string second =
        withFirst(withFirst(goodDiscoveriesText(), "null"),
                  objectText(testDiscovery()));
    CHECK(loadWithDiscoveries(second).problems ==
          std::vector<Problem>{
              {"discoveries.json", "#2", "must be an object, not null"}});
    CHECK(problemsWith(without(testDiscovery(), "id")) ==
          std::vector<Problem>{
              {"discoveries.json", "#1", R"("id" is missing)"}});
    CHECK(problemsWith(with(testDiscovery(), "id", R"("Old Camp")")) ==
          std::vector<Problem>{
              {"discoveries.json", "#1",
               R"("id" must be lowercase letters, digits and underscores, )"
               R"(starting with a letter, not "Old Camp")"}});
}

TEST_CASE("A discovery has its four fields, and no others")
{
    for (const std::string field : {"name", "text", "options"})
    {
        CAPTURE(field);
        CHECK(problemsWith(without(testDiscovery(), field)) ==
              testDiscoveryProblem("\"" + field + "\" is missing"));
    }
    CHECK(problemsWith(with(testDiscovery(), "zone", R"("deep")")) ==
          testDiscoveryProblem(R"("zone" isn't a field of a discovery)"));
    CHECK(problemsWith(with(testDiscovery(), "outcomes", "[]")) ==
          testDiscoveryProblem(R"("outcomes" isn't a field of a discovery)"));
}

TEST_CASE("A discovery's name and its scene are some text")
{
    for (const std::string field : {"name", "text"})
    {
        CAPTURE(field);
        const std::string rule = "\"" + field + "\" must be some text, not ";
        const std::vector<Wrong> wrong = {{R"("")", R"("")"},
                                          {"5", "5"},
                                          {"null", "null"},
                                          {R"(["Camp"])", "a list"}};
        for (const Wrong& value : wrong)
        {
            CAPTURE(value.written);
            CHECK(problemsWith(with(testDiscovery(), field, value.written)) ==
                  testDiscoveryProblem(rule + value.shown));
        }
    }

    // Only an option's text is checked against numbers, so the scene and
    // the name may have any
    CHECK(problemsWith(with(with(testDiscovery(), "text",
                                 R"("Twelve feet down, 12 steps")"),
                            "name", R"("Chamber 101")"))
              .empty());
}

TEST_CASE("A discovery has two or three options")
{
    const Fields heal =
        optionWith("Heal 5", {outcomeOf("heal", {{"amount", "5"}})});
    const Content three = loadWithDiscovery(
        testDiscoveryWith({testOption(), walkAway(), heal}));
    REQUIRE(three.problems.empty());
    CHECK(three.catalog.discoveries.at("test_discovery").options.size() == 3);

    const std::string count = R"("options" must have two or three options)";
    CHECK(problemsWith(testDiscoveryWith({walkAway()})) ==
          testDiscoveryProblem(count));
    CHECK(problemsWith(testDiscoveryWith(
              {walkAway(), walkAway(), walkAway(), walkAway()})) ==
          testDiscoveryProblem(count));

    const std::string list = R"("options" must be a list of options, not )";
    const std::vector<Wrong> wrong = {{"{}", "an object"},
                                      {R"("walk on")", R"("walk on")"},
                                      {"5", "5"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(with(testDiscovery(), "options", value.written)) ==
              testDiscoveryProblem(list + value.shown));
    }
}

TEST_CASE("An option is an object with its text, and outcomes if it has any")
{
    // Left out or empty, it has no outcomes
    const Content empty = loadWithDiscovery(
        testDiscoveryWith({testOption(), optionWith("Rest a while", {})}));
    REQUIRE(empty.problems.empty());
    REQUIRE(empty.catalog.discoveries.at("test_discovery").options.size() ==
            2);
    CHECK(empty.catalog.discoveries.at("test_discovery").options[1] ==
          OptionDef{"Rest a while", {}});

    CHECK(problemsWith(optionsAre({objectText(testOption()), "5"})) ==
          testDiscoveryProblem("option 2: must be an object, not 5"));
    CHECK(problemsWith(optionsAre({R"("Walk")", objectText(walkAway())})) ==
          testDiscoveryProblem(R"(option 1: must be an object, not "Walk")"));
    CHECK(problemsWith(testDiscoveryWith(
              {without(testOption(), "text"), walkAway()})) ==
          testDiscoveryProblem(R"(option 1: "text" is missing)"));
    const std::string notField = " isn't a field of an option";
    CHECK(problemsWith(testDiscoveryWith(
              {testOption(), with(walkAway(), "cost", "1")})) ==
          testDiscoveryProblem(R"(option 2: "cost")" + notField));
    CHECK(problemsWith(testDiscoveryWith(
              {with(testOption(), "name", R"("Silver")"), walkAway()})) ==
          testDiscoveryProblem(R"(option 1: "name")" + notField));

    const std::vector<Wrong> texts = {{R"("")", R"("")"},
                                      {"10", "10"},
                                      {"null", "null"}};
    for (const Wrong& value : texts)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(testDiscoveryWith(
                  {with(testOption(), "text", value.written), walkAway()})) ==
              testDiscoveryProblem(R"(option 1: "text" must be some text, )"
                                   "not " +
                                   value.shown));
    }
    const std::vector<Wrong> lists = {{"{}", "an object"},
                                      {R"("gain_silver")", R"("gain_silver")"},
                                      {"10", "10"}};
    for (const Wrong& value : lists)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(testDiscoveryWith(
                  {with(testOption(), "outcomes", value.written),
                   walkAway()})) ==
              testDiscoveryProblem(
                  R"(option 1: "outcomes" must be a list of outcomes, not )" +
                  value.shown));
    }
}

TEST_CASE("A discovery's id is an id that no other discovery has")
{
    const std::string twice =
        withFirst(withFirst(goodDiscoveriesText(), objectText(testDiscovery())),
                  objectText(testDiscovery()));
    CHECK(loadWithDiscoveries(twice).problems ==
          std::vector<Problem>{{"discoveries.json", "test_discovery",
                                "an earlier discovery has the same id"}});

    // A card, an enemy, a find or an encounter may have it too
    for (const std::string id : {R"("brace")", R"("pale_crawler")",
                                 R"("glowstone")", R"("upper_crawler")"})
    {
        CAPTURE(id);
        CHECK(problemsWith(with(testDiscovery(), "id", id)).empty());
    }
}

TEST_CASE("Problems come file by file, and discovery by discovery")
{
    // A bad card, a bad encounters.json, and then two bad discoveries
    const std::string cards = withFirst(
        dataText("cards.json"), objectText(with(testCard(), "cost", "-1")));
    const std::string second = objectText(
        with(with(testDiscovery(), "id", R"("second_one")"), "name", "5"));
    const std::string first =
        objectText(with(testDiscovery(), "zone", R"("deep")"));
    const std::string discoveries =
        withFirst(withFirst(goodDiscoveriesText(), second), first);
    const Content loaded = content::loadText(
        cards, dataText("enemies.json"), dataText("tuning.json"),
        dataText("finds.json"), "{}", discoveries);
    CHECK(loaded.problems ==
          std::vector<Problem>{
              {"cards.json", "test_card",
               R"("cost" must be a whole number from 0 to 999, not -1)"},
              {"encounters.json", "",
               "must be a list of encounters, not an object"},
              {"discoveries.json", "test_discovery",
               R"("zone" isn't a field of a discovery)"},
              {"discoveries.json", "second_one",
               R"("name" must be some text, not 5)"}});
    CHECK(loaded.catalog.discoveries.empty());
    CHECK(loaded.catalog.cards.empty());

    // Handed no encounters.json, its problems are only discoveries.json's
    CHECK(content::loadText(dataText("cards.json"), dataText("enemies.json"),
                            dataText("tuning.json"), dataText("finds.json"),
                            std::nullopt, discoveries)
              .problems.size() == 2);
}
