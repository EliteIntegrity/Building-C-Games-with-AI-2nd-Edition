// Chapter 11's tests of finds.json: the file, a find's fields, its id and
// its text, and what the loader hands over. Each find is put first in the
// real finds.json, so the problems are all its own. A trigger's and a perk's
// own fields are in Chapter11CardFieldTests.cpp, where Gear has them too.
// Each problem is checked with its file, its entry and docs/DATA.md's words
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for problems, triggers and perks
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;
using content::Problem;

// The problems with this find first in the real finds.json
static std::vector<Problem> problemsWith(const Fields& find)
{
    return loadWithFind(objectText(find)).problems;
}

// One problem with Test Find, whose entry is its id
static std::vector<Problem> testFindProblem(const std::string& what)
{
    return {{"finds.json", "test_find", what}};
}

// A find that does nothing: Test Find with no triggers and no perks
static Fields idleFind()
{
    return testFindWith({}, {}, "Does nothing");
}

TEST_CASE("The real data loads with its finds, from a folder or from text")
{
    const Content data = content::loadFolder(DATA_DIR);
    CHECK(data.problems.empty());
    CHECK(data.catalog.findFind("glowstone") != nullptr);

    // The folder's fingerprint has the encounters and discoveries Chapter
    // 16 brought, so their text comes too
    const Content text = content::loadText(
        dataText("cards.json"), dataText("enemies.json"),
        dataText("tuning.json"), dataText("finds.json"),
        realText("encounters.json"), realText("discoveries.json"));
    CHECK(text.problems.empty());
    CHECK(text.fingerprint == data.fingerprint);
    CHECK(text.catalog.finds.size() == data.catalog.finds.size());

    // Handed no finds.json, as Chapter 8's tests are, loadText() has no
    // finds, which is another fingerprint
    const Content none = content::loadText(dataText("cards.json"),
                                           dataText("enemies.json"),
                                           dataText("tuning.json"));
    CHECK(none.problems.empty());
    CHECK(none.catalog.finds.empty());
    CHECK(none.fingerprint != data.fingerprint);
}

TEST_CASE("finds.json is a list of finds, whose problems come last")
{
    const std::string cards = dataText("cards.json");
    const std::string enemies = dataText("enemies.json");
    const std::string tuning = dataText("tuning.json");
    CHECK(content::loadText(cards, enemies, tuning, "{}").problems ==
          std::vector<Problem>{
              {"finds.json", "", "must be a list of finds, not an object"}});
    CHECK(content::loadText(cards, enemies, tuning, R"("glowstone")")
              .problems ==
          std::vector<Problem>{
              {"finds.json", "",
               R"(must be a list of finds, not "glowstone")"}});
    CHECK(content::loadText(cards, enemies, tuning, "").problems ==
          std::vector<Problem>{
              {"finds.json", "",
               "isn't valid JSON: reading stopped at line 1"}});

    // An empty list is a list
    CHECK(content::loadText(cards, enemies, tuning, "[]").problems.empty());

    // finds.json comes after tuning.json, and with any problem, nothing is
    // handed over
    const Content both = content::loadText(
        cards, enemies, R"({"startingHealth": 0, "startingDeck": ["brace"]})",
        "5");
    CHECK(both.problems ==
          std::vector<Problem>{
              {"tuning.json", "",
               R"("startingHealth" must be a whole number from 1 to 999, )"
               "not 0"},
              {"finds.json", "", "must be a list of finds, not 5"}});
    CHECK(both.catalog.finds.empty());
    CHECK(both.fingerprint == 0);
}

TEST_CASE("Test Find breaks no rule, and loads as the rules have it")
{
    const Content loaded = loadWithFind(objectText(testFind()));
    CHECK(loaded.problems.empty());
    const FindDef* find = loaded.catalog.findFind("test_find");
    REQUIRE(find != nullptr);
    CHECK(find->id == "test_find");
    CHECK(find->name == "Test Find");
    CHECK(find->text == "Start each fight with 2 Guard");
    CHECK(find->triggers ==
          std::vector<Trigger>{
              Trigger{Moment::FightStart,
                      {Effect{EffectKind::Guard, 2, 1, Target::Self}}}});
    CHECK(find->perks.empty());
    CHECK(loaded.catalog.findFind("glowstone") != nullptr);

    // and with a perk
    const Fields harder = {{"kind", R"("dark_hits_harder")"}, {"amount", "2"}};
    const Content perked = loadWithFind(objectText(
        testFindWith({triggerWith("hurt", {testEffect()})}, {harder},
                     "Whenever you're hurt, gain 2 Guard, and in the Dark "
                     "your hits deal 2 more")));
    REQUIRE(perked.problems.empty());
    const FindDef& both = perked.catalog.finds.at("test_find");
    CHECK(triggersText(both.triggers) == "hurt: guard 2 x1 at self");
    CHECK(both.perks == std::vector<Perk>{Perk{PerkKind::DarkHitsHarder, 2}});
}

TEST_CASE("A find has its five fields, and no others")
{
    for (const std::string field : {"name", "text"})
    {
        CAPTURE(field);
        CHECK(problemsWith(without(testFind(), field)) ==
              testFindProblem("\"" + field + "\" is missing"));
    }
    CHECK(problemsWith(without(testFind(), "id")) ==
          std::vector<Problem>{{"finds.json", "#1", R"("id" is missing)"}});
    CHECK(problemsWith(with(testFind(), "rarity", R"("rare")")) ==
          testFindProblem(R"("rarity" isn't a field of a find)"));
    CHECK(problemsWith(with(testFind(), "effects", "[]")) ==
          testFindProblem(R"("effects" isn't a field of a find)"));
}

TEST_CASE("A find has at least one trigger or perk")
{
    const std::string never =
        "it has no triggers and no perks, so it would never do anything";
    CHECK(problemsWith(idleFind()) == testFindProblem(never));
    CHECK(problemsWith(with(idleFind(), "triggers", "[]")) ==
          testFindProblem(never));
    CHECK(problemsWith(with(with(idleFind(), "triggers", "[]"), "perks",
                            "[]")) == testFindProblem(never));

    // A perk alone is enough, and so is a trigger alone
    CHECK(problemsWith(testFindWith({}, {{{"kind", R"("survive_once")"}}},
                                    "Saves you once"))
              .empty());
    CHECK(problemsWith(testFind()).empty());

    // A list that isn't one is a problem of its own, and then the find
    // isn't told it has none
    CHECK(problemsWith(with(idleFind(), "triggers", R"("fight_start")")) ==
          testFindProblem(
              R"("triggers" must be a list of triggers, not "fight_start")"));
    CHECK(problemsWith(with(idleFind(), "perks", "{}")) ==
          testFindProblem(R"("perks" must be a list of perks, not an object)"));
}

TEST_CASE("A find's id is an id that no other find has")
{
    // Test Find goes first, so the real Glowstone is the later of two
    CHECK(problemsWith(with(testFind(), "id", R"("glowstone")")) ==
          std::vector<Problem>{
              {"finds.json", "glowstone", "an earlier find has the same id"}});

    // A card or an enemy may have it too
    CHECK(problemsWith(with(testFind(), "id", R"("brace")")).empty());
    CHECK(problemsWith(with(testFind(), "id", R"("drip_bat")")).empty());

    CHECK(problemsWith(with(testFind(), "id", R"("Test Find")")) ==
          std::vector<Problem>{
              {"finds.json", "#1",
               R"("id" must be lowercase letters, digits and underscores, )"
               R"(starting with a letter, not "Test Find")"}});
}

TEST_CASE("A find's name and text are some text")
{
    for (const std::string field : {"name", "text"})
    {
        CAPTURE(field);
        const std::string rule = "\"" + field + "\" must be some text, not ";
        const std::vector<Wrong> wrong = {{R"("")", R"("")"},
                                          {"5", "5"},
                                          {"null", "null"},
                                          {R"(["Wick"])", "a list"}};
        for (const Wrong& value : wrong)
        {
            CAPTURE(value.written);
            CHECK(problemsWith(with(testFind(), field, value.written)) ==
                  testFindProblem(rule + value.shown));
        }
    }
}

TEST_CASE("A find's text has its triggers' and its perks' numbers")
{
    // A number that's none of its numbers, and an amount not in the text
    CHECK(sorted(problemsWith(with(testFind(), "text",
                                   R"("Start each fight with 3 Guard")"))) ==
          sorted({{"finds.json", "test_find",
                   "the text has the number 3, which isn't the amount or "
                   "the times of any of its effects"},
                  {"finds.json", "test_find",
                   "trigger 1, effect 1: its amount, 2, isn't in the text"}}));

    // A condition's amount is one of its numbers, and must be in the text
    const Fields lit = with(with(testEffect(), "condition", R"("light_is")"),
                            "conditionAmount", "3");
    const std::vector<Fields> atThree = {triggerWith("light_changed", {lit})};
    CHECK(problemsWith(testFindWith(atThree, {},
                                    "When the Light is 3, gain 2 Guard"))
              .empty());
    CHECK(problemsWith(testFindWith(atThree, {},
                                    "When the Light changes, gain 2 Guard")) ==
          testFindProblem(
              "trigger 1, effect 1: its conditionAmount, 3, isn't in the "
              "text"));

    // and so is a perk's
    const Fields harder = {{"kind", R"("dark_hits_harder")"}, {"amount", "2"}};
    CHECK(problemsWith(testFindWith({}, {harder},
                                    "In the Dark, your hits deal 2 more"))
              .empty());
    CHECK(problemsWith(testFindWith({}, {harder},
                                    "In the Dark, your hits deal more")) ==
          testFindProblem("perk 1: its amount, 2, isn't in the text"));

    // A times may be in it, and the second trigger is trigger 2
    const Fields thrice = with(testEffect(), "times", "3");
    CHECK(problemsWith(testFindWith({triggerWith("fight_start", {thrice})},
                                    {},
                                    "Start each fight with 2 Guard, 3 times"))
              .empty());
    const Fields four = with(testEffect(), "amount", "4");
    CHECK(problemsWith(testFindWith({triggerWith("fight_start", {testEffect()}),
                                     triggerWith("fight_end", {four})},
                                    {}, "Start each fight with 2 Guard")) ==
          testFindProblem(
              "trigger 2, effect 1: its amount, 4, isn't in the text"));
}

TEST_CASE("A find may have any perk, but no trigger at a place, yet")
{
    // map_sight and survive_once are a find's alone
    CHECK(problemsWith(testFindWith({}, {{{"kind", R"("map_sight")"},
                                          {"amount", "2"}}},
                                    "See 2 more levels"))
              .empty());
    CHECK(problemsWith(testFindWith({}, {{{"kind", R"("survive_once")"}}},
                                    "Survive once"))
              .empty());
    CHECK(problemsWith(testFindWith({}, {{{"kind", R"("lucky")"}}},
                                    "Be lucky")) ==
          testFindProblem(
              R"(perk 1: "kind" must be ignore_dark_damage, )"
              R"(dark_hits_harder, see_intentions_in_dim, map_sight or )"
              R"(survive_once, not "lucky")"));

    // place_entered waits for the map, in Chapter 16
    CHECK(problemsWith(testFindWith(
              {triggerWith("place_entered", {testEffect()})}, {},
              "Gain 2 Guard at each place")) ==
          testFindProblem(
              R"(trigger 1: "moment" must be fight_start, turn_start, )"
              R"(turn_end, card_played, light_changed, hurt, enemy_died, )"
              R"(fight_end or light_fell, not "place_entered")"));

    // A find's trigger has no chosen enemy
    CHECK(problemsWith(testFindWith(
              {triggerWith("fight_start",
                           {with(testEffect(), "target", R"("chosen")")})},
              {}, "Start each fight with 2 Guard")) ==
          testFindProblem(
              R"(trigger 1, effect 1: "target" must be self, all_enemies, )"
              R"(random_enemy or hero, not "chosen")"));
}

TEST_CASE("Problems come file by file, and in finds.json find by find")
{
    // A bad card, then two bad finds, the first in finds.json first
    const std::string cards = withFirst(
        dataText("cards.json"), objectText(with(testCard(), "cost", "-1")));
    const std::string second = objectText(
        with(with(testFind(), "id", R"("second_find")"), "name", "5"));
    const std::string first =
        objectText(with(testFind(), "rarity", R"("rare")"));
    const std::string finds =
        withFirst(withFirst(dataText("finds.json"), second), first);
    const Content loaded =
        content::loadText(cards, dataText("enemies.json"),
                          dataText("tuning.json"), finds);
    CHECK(loaded.problems ==
          std::vector<Problem>{
              {"cards.json", "test_card",
               R"("cost" must be a whole number from 0 to 999, not -1)"},
              {"finds.json", "test_find",
               R"("rarity" isn't a field of a find)"},
              {"finds.json", "second_find",
               R"("name" must be some text, not 5)"}});
    CHECK(loaded.catalog.finds.empty());
    CHECK(loaded.catalog.cards.empty());
}
