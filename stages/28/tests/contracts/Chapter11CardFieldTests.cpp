// Chapter 11's tests of a card's new fields: gear, used up and Kept, and a
// gear card's triggers and perks, whose own fields are tested here for finds
// and enemies too. Each card is put first in the real cards.json, so the
// problems are all its own, checked with docs/DATA.md's exact words
#include <string>    // std::string, for JSON as text
#include <utility>   // std::pair, for words and what they load as
#include <vector>    // std::vector, for problems, triggers and perks
#include "content/Load.h"
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;
using content::Content;
using content::Problem;

// The problems with this card first in the real cards.json
static std::vector<Problem> problemsWith(const Fields& card)
{
    return loadWithCard(objectText(card)).problems;
}

// One problem with Test Card, whose entry is its id
static std::vector<Problem> testCardProblem(const std::string& what)
{
    return {{"cards.json", "test_card", what}};
}

// One problem with Test Gear, whose entry is its id
static std::vector<Problem> gearProblem(const std::string& what)
{
    return {{"cards.json", "test_gear", what}};
}

// The one problem with Test Gear when it has no triggers and no perks
static std::vector<Problem> idleGearProblem()
{
    return gearProblem("it's gear with no triggers and no perks, so it would "
                       "do nothing in play");
}

// Test Gear with these triggers and perks instead, each left out when it's
// empty, and this text
static Fields gearWith(const std::vector<Fields>& triggers,
                       const std::vector<Fields>& perks,
                       const std::string& text)
{
    Fields gear = with(without(testGear(), "triggers"), "text",
                       "\"" + text + "\"");
    std::vector<std::string> triggerList;
    for (const Fields& trigger : triggers)
    {
        triggerList.push_back(objectText(trigger));
    }
    std::vector<std::string> perkList;
    for (const Fields& perk : perks)
    {
        perkList.push_back(objectText(perk));
    }
    if (!triggerList.empty())
    {
        gear.push_back({"triggers", listText(triggerList)});
    }
    if (!perkList.empty())
    {
        gear.push_back({"perks", listText(perkList)});
    }
    return gear;
}

// Test Gear whose one trigger is this, with Test Gear's text
static Fields gearTriggered(const Fields& trigger)
{
    return gearWith({trigger},
                    {}, "At the start of each of your turns, gain 2 Guard");
}

// Test Gear whose one perk is this, with this text
static Fields gearPerked(const Fields& perk, const std::string& text)
{
    return gearWith({}, {perk}, text);
}

TEST_CASE("Test Gear breaks no rule, and loads as Gear")
{
    const Content loaded = loadWithCard(objectText(testGear()));
    CHECK(loaded.problems.empty());
    const CardDef& gear = loaded.catalog.cards.at("test_gear");
    CHECK(gear.kind == CardKind::Gear);
    CHECK(gear.cost == 1);
    CHECK(gear.effects.empty());
    CHECK(gear.triggers ==
          std::vector<Trigger>{
              Trigger{Moment::TurnStart,
                      {Effect{EffectKind::Guard, 2, 1, Target::Self}}}});
    CHECK(gear.perks.empty());
    CHECK_FALSE(gear.usedUp);
    CHECK_FALSE(gear.kept);
    CHECK_FALSE(needsTarget(gear));

    // Gear needs a trigger or a perk, since it stays in play: with neither,
    // it would do nothing there
    CHECK(problemsWith(gearWith({}, {}, "Does nothing")) == idleGearProblem());
}

TEST_CASE("A card may be used up and Kept, which are false when left out")
{
    const CardDef plain =
        loadWithCard(objectText(testCard())).catalog.cards.at("test_card");
    CHECK_FALSE(plain.usedUp);
    CHECK_FALSE(plain.kept);
    for (const bool usedUp : {false, true})
    {
        for (const bool kept : {false, true})
        {
            CAPTURE(usedUp);
            CAPTURE(kept);
            const Content loaded = loadWithCard(objectText(
                with(with(testCard(), "usedUp", usedUp ? "true" : "false"),
                     "kept", kept ? "true" : "false")));
            REQUIRE(loaded.problems.empty());
            CHECK(loaded.catalog.cards.at("test_card").usedUp == usedUp);
            CHECK(loaded.catalog.cards.at("test_card").kept == kept);
        }
    }

    const std::vector<Wrong> wrong = {{R"("true")", R"("true")"},
                                      {"1", "1"},
                                      {"0", "0"},
                                      {"null", "null"},
                                      {"[true]", "a list"}};
    for (const std::string field : {"usedUp", "kept"})
    {
        for (const Wrong& value : wrong)
        {
            CAPTURE(field);
            CAPTURE(value.written);
            CHECK(problemsWith(with(testCard(), field, value.written)) ==
                  testCardProblem("\"" + field +
                                  "\" must be true or false, not " +
                                  value.shown));
        }
    }
}

TEST_CASE("Gear stays in play, so it can't be used up, but it may be Kept")
{
    CHECK(problemsWith(with(testGear(), "usedUp", "true")) ==
          gearProblem(R"(it's gear, so "usedUp" must be false, not true)"));
    CHECK(problemsWith(with(testGear(), "usedUp", "false")).empty());
    CHECK(problemsWith(with(testGear(), "kept", "true")).empty());

    // With a kind that isn't one, whether it may be used up isn't judged
    CHECK(problemsWith(with(with(testCard(), "kind", R"("Gear")"), "usedUp",
                            "true")) ==
          testCardProblem(R"("kind" must be attack, skill or gear, )"
                          R"(not "Gear")"));
}

TEST_CASE("Gear has at least one trigger or perk, to do anything in play")
{
    // Effects alone aren't enough, since they act only as it's played, and
    // empty lists are as good as none
    const Fields idle = gearWith({}, {}, "Does nothing");
    CHECK(problemsWith(with(with(idle, "triggers", "[]"), "perks", "[]")) ==
          idleGearProblem());
    CHECK(problemsWith(with(with(idle, "text", R"("Gain 2 Guard")"), "effects",
                            listText({objectText(testEffect())}))) ==
          idleGearProblem());

    // A trigger alone is enough, and so is a perk alone
    CHECK(problemsWith(testGear()).empty());
    CHECK(problemsWith(gearPerked({{"kind", R"("see_intentions_in_dim")"}},
                                  "Sees in the Dim"))
              .empty());

    // A list that isn't one is a problem of its own, and then the card
    // isn't told it has none
    CHECK(problemsWith(with(idle, "triggers", R"("turn_start")")) ==
          gearProblem(
              R"("triggers" must be a list of triggers, not "turn_start")"));
    CHECK(problemsWith(with(idle, "perks", "{}")) ==
          gearProblem(R"("perks" must be a list of perks, not an object)"));
}

TEST_CASE("Only a gear card has triggers and perks")
{
    const std::string trigger =
        listText({objectText(triggerWith("turn_start", {testEffect()}))});
    CHECK(problemsWith(with(testCard(), "triggers", trigger)) ==
          testCardProblem(R"("triggers" isn't a field of a skill card)"));
    CHECK(problemsWith(with(testCard(), "triggers", "[]")) ==
          testCardProblem(R"("triggers" isn't a field of a skill card)"));
    CHECK(problemsWith(with(with(testCard(), "kind", R"("attack")"), "perks",
                            "[]")) ==
          testCardProblem(R"("perks" isn't a field of an attack card)"));

    // With a kind that isn't one, they aren't checked at all
    CHECK(problemsWith(with(with(testCard(), "kind", R"("potion")"),
                            "triggers", R"("bad")")) ==
          testCardProblem(R"("kind" must be attack, skill or gear, )"
                          R"(not "potion")"));
}

TEST_CASE("A trigger has a moment and at least one effect")
{
    // Each moment loads as the rules' own
    const std::vector<std::pair<std::string, Moment>> moments = {
        {"fight_start", Moment::FightStart},
        {"turn_start", Moment::TurnStart},
        {"turn_end", Moment::TurnEnd},
        {"card_played", Moment::CardPlayed},
        {"light_changed", Moment::LightChanged},
        {"hurt", Moment::Hurt},
        {"enemy_died", Moment::EnemyDied},
        {"fight_end", Moment::FightEnd},
        {"light_fell", Moment::LightFell}};
    for (const auto& moment : moments)
    {
        CAPTURE(moment.first);
        const Content loaded = loadWithCard(objectText(
            gearTriggered(triggerWith(moment.first, {testEffect()}))));
        REQUIRE(loaded.problems.empty());
        CHECK(loaded.catalog.cards.at("test_gear").triggers.at(0).moment ==
              moment.second);
    }

    // place_entered waits for the map, in Chapter 16
    const std::string rule =
        R"(trigger 1: "moment" must be fight_start, turn_start, turn_end, )"
        R"(card_played, light_changed, hurt, enemy_died, fight_end or )"
        R"(light_fell, not )";
    for (const std::string written :
         {R"("place_entered")", R"("TurnStart")", R"("turn start")", "3",
          "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(gearTriggered(
                  with(triggerWith("turn_start", {testEffect()}), "moment",
                       written))) == gearProblem(rule + written));
    }

    const Fields trigger = triggerWith("turn_start", {testEffect()});
    CHECK(problemsWith(gearTriggered(without(trigger, "moment"))) ==
          gearProblem(R"(trigger 1: "moment" is missing)"));
    CHECK(problemsWith(gearTriggered(without(trigger, "effects"))) ==
          gearProblem(R"(trigger 1: "effects" is missing)"));
    CHECK(problemsWith(gearTriggered(with(trigger, "effects", "5"))) ==
          gearProblem(
              R"(trigger 1: "effects" must be a list of effects, not 5)"));
    CHECK(problemsWith(gearTriggered(with(trigger, "effects", "[]"))) ==
          gearProblem(R"(trigger 1: "effects" must have at least one effect)"));
    CHECK(problemsWith(gearTriggered(with(trigger, "when", R"("dark")"))) ==
          gearProblem(R"(trigger 1: "when" isn't a field of a trigger)"));

    // Each trigger is an object, counted from 1, in a list
    CHECK(problemsWith(with(testGear(), "triggers", R"(["turn_start"])")) ==
          gearProblem(R"(trigger 1: must be an object, not "turn_start")"));
    CHECK(problemsWith(with(testGear(), "triggers",
                            listText({objectText(trigger), "7"}))) ==
          gearProblem("trigger 2: must be an object, not 7"));
    CHECK(problemsWith(with(testGear(), "triggers", "{}")) ==
          gearProblem(R"("triggers" must be a list of triggers, )"
                      "not an object"));
}

TEST_CASE("A trigger's effects are effects, never aimed at the chosen enemy")
{
    for (const std::string target :
         {"self", "all_enemies", "random_enemy", "hero"})
    {
        CAPTURE(target);
        const Fields aimed =
            with(testEffect(), "target", "\"" + target + "\"");
        CHECK(problemsWith(gearTriggered(triggerWith("turn_start", {aimed})))
                  .empty());
    }
    const std::string where = "trigger 1, effect 1: ";
    CHECK(problemsWith(gearTriggered(triggerWith(
              "turn_start",
              {with(testEffect(), "target", R"("chosen")")}))) ==
          gearProblem(where +
                      R"("target" must be self, all_enemies, random_enemy )"
                      R"(or hero, not "chosen")"));
    CHECK(problemsWith(gearTriggered(triggerWith(
              "turn_start", {with(testEffect(), "amount", "-1")}))) ==
          gearProblem(where + R"("amount" must be a whole number from 0 )"
                              "to 999, not -1"));
    CHECK(problemsWith(gearTriggered(
              with(triggerWith("turn_start", {testEffect()}), "effects",
                   listText({objectText(testEffect()), "5"})))) ==
          gearProblem("trigger 1, effect 2: must be an object, not 5"));
}

TEST_CASE("A gear card's perk has a kind, and an amount if it takes one")
{
    // A card's perks are the three that neither break nor reach the map
    const std::vector<std::pair<std::string, PerkKind>> kinds = {
        {"ignore_dark_damage", PerkKind::IgnoreDarkDamage},
        {"see_intentions_in_dim", PerkKind::SeeIntentionsInDim}};
    for (const auto& kind : kinds)
    {
        CAPTURE(kind.first);
        const Content loaded = loadWithCard(objectText(gearPerked(
            {{"kind", "\"" + kind.first + "\""}}, "Sees in the dark")));
        REQUIRE(loaded.problems.empty());
        CHECK(loaded.catalog.cards.at("test_gear").perks ==
              std::vector<Perk>{Perk{kind.second, 0}});
    }
    const Fields harder = {{"kind", R"("dark_hits_harder")"}, {"amount", "2"}};
    const Content loaded = loadWithCard(
        objectText(gearPerked(harder, "In the Dark, your hits deal 2 more")));
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.catalog.cards.at("test_gear").perks ==
          std::vector<Perk>{Perk{PerkKind::DarkHitsHarder, 2}});

    const std::string rule =
        R"(perk 1: "kind" must be ignore_dark_damage, dark_hits_harder or )"
        "see_intentions_in_dim, not ";
    for (const std::string written :
         {R"("map_sight")", R"("survive_once")", R"("IgnoreDarkDamage")",
          "7"})
    {
        CAPTURE(written);
        CHECK(problemsWith(gearPerked({{"kind", written}, {"amount", "2"}},
                                      "Has 2 of something")) ==
              gearProblem(rule + written));
    }
}

TEST_CASE("A perk's amount is from 1 to 999, and only some perks have one")
{
    const std::string text = "In the Dark, your hits deal 2 more";
    CHECK(problemsWith(gearPerked({{"kind", R"("dark_hits_harder")"}},
                                  text)) ==
          gearProblem(R"(perk 1: "amount" is missing)"));
    const std::vector<Wrong> wrong = {
        {"0", "0"}, {"1000", "1000"}, {R"("2")", R"("2")"}, {"2.5", "2.5"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(gearPerked({{"kind", R"("dark_hits_harder")"},
                                       {"amount", value.written}},
                                      text)) ==
              gearProblem(R"(perk 1: "amount" must be a whole number from 1 )"
                          "to 999, not " +
                          value.shown));
    }
    CHECK(problemsWith(gearPerked({{"kind", R"("ignore_dark_damage")"},
                                   {"amount", "2"}},
                                  text)) ==
          gearProblem(R"(perk 1: "amount" isn't a field of an )"
                      "ignore_dark_damage perk"));
    CHECK(problemsWith(gearPerked({{"kind", R"("see_intentions_in_dim")"},
                                   {"amount", "2"}},
                                  text)) ==
          gearProblem(R"(perk 1: "amount" isn't a field of a )"
                      "see_intentions_in_dim perk"));

    // With a kind that isn't one, its amount isn't checked
    CHECK(problemsWith(gearPerked({{"kind", R"("lucky")"}, {"amount", "-5"}},
                                  text)) ==
          gearProblem(R"(perk 1: "kind" must be ignore_dark_damage, )"
                      R"(dark_hits_harder or see_intentions_in_dim, )"
                      R"(not "lucky")"));

    // A perk is an object with its own fields, in a list
    CHECK(problemsWith(gearPerked({{"amount", "2"}}, text)) ==
          gearProblem(R"(perk 1: "kind" is missing)"));
    CHECK(problemsWith(gearPerked({{"kind", R"("ignore_dark_damage")"},
                                   {"level", "2"}},
                                  text)) ==
          gearProblem(R"(perk 1: "level" isn't a field of a perk)"));
    CHECK(problemsWith(with(testGear(), "perks", "[5]")) ==
          gearProblem("perk 1: must be an object, not 5"));
    CHECK(problemsWith(with(testGear(), "perks", R"("night")")) ==
          gearProblem(R"("perks" must be a list of perks, not "night")"));
}

TEST_CASE("A gear card's text has its effects', triggers' and perks' numbers")
{
    CHECK(sorted(problemsWith(with(
              testGear(), "text",
              R"("At the start of each of your turns, gain 3 Guard")"))) ==
          sorted({{"cards.json", "test_gear",
                   "the text has the number 3, which isn't the amount or "
                   "the times of any of its effects"},
                  {"cards.json", "test_gear",
                   "trigger 1, effect 1: its amount, 2, isn't in the text"}}));
    const Fields harder = {{"kind", R"("dark_hits_harder")"}, {"amount", "2"}};
    CHECK(problemsWith(gearPerked(harder, "In the Dark, hit harder")) ==
          gearProblem("perk 1: its amount, 2, isn't in the text"));

    // Its own effects and its triggers' share the text
    const Fields pitons = with(
        with(testGear(), "effects", listText({objectText(with(
                                         testEffect(), "amount", "3"))})),
        "text", R"("Gain 3 Guard, and 2 as each of your turns starts")");
    CHECK(problemsWith(pitons).empty());
    CHECK(problemsWith(with(pitons, "text", R"("Gain 3 Guard")")) ==
          gearProblem("trigger 1, effect 1: its amount, 2, isn't in the "
                      "text"));
}
