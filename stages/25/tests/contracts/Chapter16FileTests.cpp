// Chapter 16's tests of encounters.json: the file, an encounter's fields,
// its id, zone, kind and enemies, the boss's zone, what every zone must
// have, and what the loader hands over. Each encounter is put first among
// the good encounters, which have everything a run needs, so the problems
// are all its own, and each problem is checked with its file, its entry and
// docs/DATA.md's words. cards.json's mended cards are in
// Chapter16MendedTests.cpp
#include <string>    // std::string, for JSON as text
#include <utility>   // std::pair, for words and what they load as
#include <vector>    // std::vector, for problems, zones and enemies
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;
using content::Problem;

// The problems with this encounter first among the good encounters
static std::vector<Problem> problemsWith(const Fields& encounter)
{
    return loadWithEncounter(encounter).problems;
}

// One problem with Test Encounter, whose entry is its id
static std::vector<Problem> testEncounterProblem(const std::string& what)
{
    return {{"encounters.json", "test_encounter", what}};
}

// One problem with the whole of encounters.json, whose entry is empty
static Problem wholeFile(const std::string& what)
{
    return {"encounters.json", "", what};
}

// Test Encounter against these enemies, each as it's written
static Fields against(const std::string& enemies)
{
    return with(testEncounter(), "enemies", enemies);
}

TEST_CASE("The good encounters load, each as the rules have it")
{
    const Content loaded = loadWithEncounters(goodEncountersText());
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.fingerprint != 0);
    CHECK(loaded.catalog.encounters.size() == 7);
    const EncounterDef* bats = loaded.catalog.findEncounter("upper_bats");
    REQUIRE(bats != nullptr);
    CHECK(bats->id == "upper_bats");
    CHECK(bats->zone == Zone::Upper);
    CHECK(bats->kind == PlaceKind::HardFight);
    CHECK(bats->enemies == std::vector<std::string>{"drip_bat", "drip_bat"});
    const EncounterDef& boss = loaded.catalog.encounters.at("the_mother");
    CHECK(boss.zone == Zone::Deep);
    CHECK(boss.kind == PlaceKind::Boss);
    CHECK(boss.enemies == std::vector<std::string>{"swarm_mother"});
    const EncounterDef& worms = loaded.catalog.encounters.at("deep_worms");
    CHECK(worms.kind == PlaceKind::Fight);
    CHECK(worms.enemies ==
          std::vector<std::string>{"tunnel_worm", "tunnel_worm"});
    CHECK(loaded.catalog.findEncounter("no_such") == nullptr);

    // Handed no encounters.json, as the tests from before Chapter 16 are,
    // the catalog has none, and nothing is asked of them
    const Content none = content::loadText(
        dataText("cards.json"), dataText("enemies.json"),
        dataText("tuning.json"), dataText("finds.json"));
    CHECK(none.problems.empty());
    CHECK(none.catalog.encounters.empty());
}

TEST_CASE("encounters.json is a list of encounters, whose problems come last")
{
    CHECK(loadWithEncounters("{}").problems ==
          std::vector<Problem>{
              wholeFile("must be a list of encounters, not an object")});
    CHECK(loadWithEncounters(R"("pale_crawler")").problems ==
          std::vector<Problem>{wholeFile(
              R"(must be a list of encounters, not "pale_crawler")")});
    CHECK(loadWithEncounters("").problems ==
          std::vector<Problem>{
              wholeFile("isn't valid JSON: reading stopped at line 1")});

    // encounters.json comes after finds.json, and with any problem, nothing
    // is handed over
    const Content both = content::loadText(
        dataText("cards.json"), dataText("enemies.json"),
        dataText("tuning.json"), "5", "7");
    CHECK(both.problems ==
          std::vector<Problem>{
              {"finds.json", "", "must be a list of finds, not 5"},
              wholeFile("must be a list of encounters, not 7")});
    CHECK(both.catalog.encounters.empty());
    CHECK(both.catalog.cards.empty());
    CHECK(both.fingerprint == 0);

    const Content bad = loadWithEncounter(with(testEncounter(), "zone", "1"));
    REQUIRE_FALSE(bad.problems.empty());
    CHECK(bad.catalog.encounters.empty());
    CHECK(bad.fingerprint == 0);
}

TEST_CASE("Each encounter is an object, named by its place if need be")
{
    CHECK(loadWithEncounters(withFirst(goodEncountersText(), "5")).problems ==
          std::vector<Problem>{
              {"encounters.json", "#1", "must be an object, not 5"}});
    const std::string second =
        withFirst(withFirst(goodEncountersText(), "true"),
                  objectText(testEncounter()));
    CHECK(loadWithEncounters(second).problems ==
          std::vector<Problem>{
              {"encounters.json", "#2", "must be an object, not true"}});
    CHECK(problemsWith(without(testEncounter(), "id")) ==
          std::vector<Problem>{
              {"encounters.json", "#1", R"("id" is missing)"}});
    CHECK(problemsWith(with(testEncounter(), "id", R"("Test Fight")")) ==
          std::vector<Problem>{
              {"encounters.json", "#1",
               R"("id" must be lowercase letters, digits and underscores, )"
               R"(starting with a letter, not "Test Fight")"}});
}

TEST_CASE("An encounter has its four fields, and no others")
{
    for (const std::string field : {"zone", "kind", "enemies"})
    {
        CAPTURE(field);
        CHECK(problemsWith(without(testEncounter(), field)) ==
              testEncounterProblem("\"" + field + "\" is missing"));
    }
    CHECK(problemsWith(with(testEncounter(), "name", R"("Crawler")")) ==
          testEncounterProblem(R"("name" isn't a field of an encounter)"));
    CHECK(problemsWith(with(testEncounter(), "level", "3")) ==
          testEncounterProblem(R"("level" isn't a field of an encounter)"));
}

TEST_CASE("An encounter's zone and kind are each one of their words")
{
    const std::vector<std::pair<std::string, Zone>> zones = {
        {"upper", Zone::Upper},
        {"flooded", Zone::Flooded},
        {"deep", Zone::Deep}};
    for (const auto& zone : zones)
    {
        CAPTURE(zone.first);
        const Content loaded = loadWithEncounter(
            with(testEncounter(), "zone", "\"" + zone.first + "\""));
        REQUIRE(loaded.problems.empty());
        CHECK(loaded.catalog.encounters.at("test_encounter").zone ==
              zone.second);
    }
    const Content hard = loadWithEncounter(
        with(testEncounter(), "kind", R"("hard_fight")"));
    REQUIRE(hard.problems.empty());
    CHECK(hard.catalog.encounters.at("test_encounter").kind ==
          PlaceKind::HardFight);
    const Content boss = loadWithEncounter(with(
        with(testEncounter(), "kind", R"("boss")"), "zone", R"("deep")"));
    REQUIRE(boss.problems.empty());
    CHECK(boss.catalog.encounters.at("test_encounter").kind ==
          PlaceKind::Boss);

    const std::string zone = R"("zone" must be upper, flooded or deep, not )";
    for (const std::string written :
         {R"("Upper")", R"("middle")", R"("flooded_middle")", "1", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(with(testEncounter(), "zone", written)) ==
              testEncounterProblem(zone + written));
    }

    // A trader or a camp is a place, but no fight is against one
    const std::string kind = R"("kind" must be fight, hard_fight or boss, )";
    for (const std::string written :
         {R"("Fight")", R"("hardFight")", R"("hard fight")", R"("trader")",
          R"("camp")", "2"})
    {
        CAPTURE(written);
        CHECK(problemsWith(with(testEncounter(), "kind", written)) ==
              testEncounterProblem(kind + "not " + written));
    }
}

TEST_CASE("A boss is in the deep, at the bottom of the cave")
{
    const Fields boss = with(testEncounter(), "kind", R"("boss")");
    for (const std::string written : {R"("upper")", R"("flooded")"})
    {
        CAPTURE(written);
        CHECK(problemsWith(with(boss, "zone", written)) ==
              testEncounterProblem(R"(it's a boss, so "zone" must be deep, )"
                                   "not " +
                                   written));
    }

    // A fight and a hard fight may be in any zone
    for (const std::string written : {R"("fight")", R"("hard_fight")"})
    {
        CAPTURE(written);
        CHECK(problemsWith(with(with(testEncounter(), "kind", written),
                                "zone", R"("deep")"))
                  .empty());
    }
}

TEST_CASE("An encounter's enemies are 1 to 5 enemies in enemies.json")
{
    CHECK(problemsWith(against(R"(["drip_bat"])")).empty());
    const std::string five = R"(["drip_bat", "pale_crawler", "drip_bat", )"
                             R"("tunnel_worm", "drip_bat"])";
    const Content loaded = loadWithEncounter(against(five));
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.catalog.encounters.at("test_encounter").enemies ==
          std::vector<std::string>{"drip_bat", "pale_crawler", "drip_bat",
                                   "tunnel_worm", "drip_bat"});

    CHECK(problemsWith(against("[]")) ==
          testEncounterProblem(R"("enemies" must name at least one enemy)"));
    const std::string six = R"(["drip_bat", "drip_bat", "drip_bat", )"
                            R"("drip_bat", "drip_bat", "drip_bat"])";
    CHECK(problemsWith(against(six)) ==
          testEncounterProblem(
              R"("enemies" must name no more than 5 enemies)"));
    const std::string list = R"("enemies" must be a list of enemy ids, not )";
    const std::vector<Wrong> wrong = {{R"("drip_bat")", R"("drip_bat")"},
                                      {"{}", "an object"},
                                      {"5", "5"},
                                      {"null", "null"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(against(value.written)) ==
              testEncounterProblem(list + value.shown));
    }
}

TEST_CASE("Each enemy an encounter names that isn't one is named once")
{
    // A card's id isn't an enemy's, an enemy's id is written in lower case,
    // and nothing but text is an id
    const std::string notEnemy = ", which isn't an enemy in enemies.json";
    CHECK(sorted(problemsWith(against(
              R"(["spade", "spade", 7, "Pale_Crawler", "brace"])"))) ==
          sorted({{"encounters.json", "test_encounter",
                   R"("enemies" names "spade")" + notEnemy},
                  {"encounters.json", "test_encounter",
                   R"("enemies" names 7)" + notEnemy},
                  {"encounters.json", "test_encounter",
                   R"("enemies" names "Pale_Crawler")" + notEnemy},
                  {"encounters.json", "test_encounter",
                   R"("enemies" names "brace")" + notEnemy}}));

    // They're checked against the enemies as they're written, even one with
    // problems of its own, so that's all that's wrong
    const Content named = content::loadText(
        dataText("cards.json"),
        withFirst(dataText("enemies.json"),
                  objectText(with(testEnemy(), "health", "0"))),
        dataText("tuning.json"), dataText("finds.json"),
        withFirst(goodEncountersText(),
                  objectText(against(R"(["test_enemy"])"))));
    CHECK(named.problems ==
          std::vector<Problem>{
              {"enemies.json", "test_enemy",
               R"("health" must be a whole number from 1 to 999, not 0)"}});

    // and aren't judged at all when enemies.json isn't a list
    const Content unjudged = content::loadText(
        dataText("cards.json"), "{}", dataText("tuning.json"),
        dataText("finds.json"),
        withFirst(goodEncountersText(), objectText(against(R"(["spade"])"))));
    CHECK(unjudged.problems ==
          std::vector<Problem>{{"enemies.json", "",
                                "must be a list of enemies, not an object"}});
}

TEST_CASE("An encounter's id is an id that no other encounter has")
{
    const std::string twice =
        withFirst(withFirst(goodEncountersText(), objectText(testEncounter())),
                  objectText(testEncounter()));
    CHECK(loadWithEncounters(twice).problems ==
          std::vector<Problem>{{"encounters.json", "test_encounter",
                                "an earlier encounter has the same id"}});

    // An enemy, a card or a find may have it too
    for (const std::string id :
         {R"("pale_crawler")", R"("brace")", R"("glowstone")"})
    {
        CAPTURE(id);
        CHECK(problemsWith(with(testEncounter(), "id", id)).empty());
    }
}

TEST_CASE("Every zone has a fight and a hard fight, and there's a boss")
{
    // With none at all, each is missing, in the zones' order, and the boss
    // last
    std::vector<Problem> all;
    for (const std::string zone : {"upper", "flooded", "deep"})
    {
        all.push_back(wholeFile("has no fight in the " + zone + " zone"));
        all.push_back(wholeFile("has no hard_fight in the " + zone + " zone"));
    }
    all.push_back(wholeFile("has no boss"));
    CHECK(loadWithEncounters("[]").problems == all);
    CHECK(loadWithEncounters(goodEncountersWithout("upper_bats")).problems ==
          std::vector<Problem>{
              wholeFile("has no hard_fight in the upper zone")});
    CHECK(loadWithEncounters(goodEncountersWithout("flooded_worm")).problems ==
          std::vector<Problem>{wholeFile("has no fight in the flooded zone")});
    CHECK(loadWithEncounters(goodEncountersWithout("the_mother")).problems ==
          std::vector<Problem>{wholeFile("has no boss")});

    // A hard fight isn't a fight, and a boss isn't a deep zone's hard fight
    const std::string swapped = withFirst(
        goodEncountersWithout("deep_mother"),
        objectText(encounterOf("deep_bats", "deep", "fight", {"drip_bat"})));
    CHECK(loadWithEncounters(swapped).problems ==
          std::vector<Problem>{
              wholeFile("has no hard_fight in the deep zone")});

    // An encounter's own problems come first
    const std::string broken =
        withLast(goodEncountersWithout("the_mother"),
                 objectText(with(testEncounter(), "name", R"("Crawler")")));
    CHECK(loadWithEncounters(broken).problems ==
          std::vector<Problem>{
              {"encounters.json", "test_encounter",
               R"("name" isn't a field of an encounter)"},
              wholeFile("has no boss")});
}

TEST_CASE("What every zone has isn't judged with an encounter it can't read")
{
    // An encounter that isn't an object, or whose zone or kind isn't one of
    // their words, might have been the missing boss, so the boss isn't
    // missed
    const std::string noBoss = goodEncountersWithout("the_mother");
    CHECK(loadWithEncounters(withFirst(noBoss, "5")).problems ==
          std::vector<Problem>{
              {"encounters.json", "#1", "must be an object, not 5"}});
    CHECK(loadWithEncounters(withFirst(
              noBoss, objectText(with(testEncounter(), "zone", R"("down")"))))
              .problems ==
          testEncounterProblem(
              R"("zone" must be upper, flooded or deep, not "down")"));
    CHECK(loadWithEncounters(withFirst(
              noBoss,
              objectText(with(testEncounter(), "kind", R"("bosses")"))))
              .problems ==
          testEncounterProblem(
              R"("kind" must be fight, hard_fight or boss, not "bosses")"));
    CHECK(loadWithEncounters(
              withFirst(noBoss, objectText(without(testEncounter(), "zone"))))
              .problems == testEncounterProblem(R"("zone" is missing)"));

    // but one with other problems still counts
    CHECK(loadWithEncounters(withFirst(
              noBoss, objectText(against("[]"))))
              .problems ==
          std::vector<Problem>{
              {"encounters.json", "test_encounter",
               R"("enemies" must name at least one enemy)"},
              wholeFile("has no boss")});
}
