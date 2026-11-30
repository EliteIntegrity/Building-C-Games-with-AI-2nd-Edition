// Chapter 8's tests of a card's effects: their fields, what they may do,
// their amounts and times, and who they're aimed at, each broken in Test
// Card's one effect, with Test Card first in the real cards.json. A move's
// effects keep the same rules, but for its targets, as
// Chapter08EnemyTests.cpp shows. Each problem is checked with its file, its
// entry and docs/DATA.md's exact words
#include <cstdlib>   // std::abs, for an amount without its sign
#include <string>    // std::string, for JSON as text
#include <utility>   // std::pair, for words and what they load as
#include <vector>    // std::vector, for problems and effects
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

// An effect with this do and this amount, and no target
static Fields effect(const std::string& word, const std::string& amount)
{
    return {{"do", "\"" + word + "\""}, {"amount", amount}};
}

TEST_CASE("An effect needs do and amount, may have times, and nothing else")
{
    CHECK(problemsWith(testCardWith({without(testEffect(), "do")})) ==
          testCardProblem(R"(effect 1: "do" is missing)"));
    CHECK(problemsWith(testCardWith({without(testEffect(), "amount")})) ==
          testCardProblem(R"(effect 1: "amount" is missing)"));

    // A misspelled field is two problems: one it isn't, and one it lacks
    const Fields misspelled =
        with(without(testEffect(), "amount"), "amout", "2");
    CHECK(sorted(problemsWith(testCardWith({misspelled}))) ==
          sorted({{"cards.json", "test_card",
                   R"(effect 1: "amout" isn't a field of an effect)"},
                  {"cards.json", "test_card",
                   R"(effect 1: "amount" is missing)"}}));

    // A condition is a field the format doesn't have yet, and the second
    // effect is effect 2
    CHECK(problemsWith(testCardWith(
              {testEffect(), with(testEffect(), "when", R"("dark")")})) ==
          testCardProblem(R"(effect 2: "when" isn't a field of an effect)"));

    // times, left out, is 1
    const Content loaded = loadWithCard(objectText(testCard()));
    REQUIRE(loaded.problems.empty());
    CHECK(loaded.catalog.cards.at("test_card").effects.at(0).times == 1);
}

TEST_CASE("An effect does one of the rules' things")
{
    // Each of Chapter 8's six loads as the rules' own. Chapter 11's three,
    // and Chapter 12's summon, which need fields of their own, are tested
    // with them
    const std::vector<std::pair<std::string, EffectKind>> words = {
        {"damage", EffectKind::Damage},
        {"guard", EffectKind::Guard},
        {"draw", EffectKind::Draw},
        {"gain_stamina", EffectKind::GainStamina},
        {"change_light", EffectKind::ChangeLight},
        {"set_light", EffectKind::SetLight}};
    for (const auto& word : words)
    {
        CAPTURE(word.first);
        Fields done = effect(word.first, "2");
        if (word.second == EffectKind::Damage ||
            word.second == EffectKind::Guard)
        {
            done = with(done, "target", R"("self")");
        }
        const Content loaded = loadWithCard(objectText(testCardWith({done})));
        CHECK(loaded.problems.empty());
        CHECK(loaded.catalog.cards.at("test_card").effects.at(0).kind ==
              word.second);
    }

    // Heal has been one of them since Chapter 11, so a punch stands for a
    // word that isn't, and summon has been since Chapter 12
    const std::string rule = R"(effect 1: "do" must be damage, guard, draw, )"
                             "gain_stamina, change_light, set_light, "
                             "apply_status, add_card, heal or summon, not ";
    for (const std::string written :
         {R"("punch")", R"("Damage")", R"("gain stamina")",
          R"("gainStamina")", "1", "null"})
    {
        CAPTURE(written);
        CHECK(problemsWith(
                  testCardWith({with(testEffect(), "do", written)})) ==
              testCardProblem(rule + written));
    }

    // With no do to go by, the effect's amount, times and target aren't
    // checked, not even for being there, but a field that isn't an
    // effect's still is
    const Fields punch = {{"do", R"("punch")"}, {"amount", "-5"},
                          {"times", "0"}, {"target", R"("everyone")"}};
    CHECK(problemsWith(testCardWith({punch})) ==
          testCardProblem(rule + R"("punch")"));
    CHECK(problemsWith(testCardWith({{{"do", R"("punch")"}}})) ==
          testCardProblem(rule + R"("punch")"));
    const Fields sized = {{"amount", "2"}, {"size", "2"}};
    CHECK(sorted(problemsWith(testCardWith({sized}))) ==
          sorted({{"cards.json", "test_card", R"(effect 1: "do" is missing)"},
                  {"cards.json", "test_card",
                   R"(effect 1: "size" isn't a field of an effect)"}}));
}

TEST_CASE("Each kind of effect has its own range of amounts")
{
    // Each do, its least and most amounts, and the range its problem gives
    struct Range
    {
        std::string word;
        int least;
        int most;
        std::string words;
    };
    const std::vector<Range> ranges = {
        {"damage", 0, 999, "from 0 to 999"},
        {"guard", 0, 999, "from 0 to 999"},
        {"draw", 1, 999, "from 1 to 999"},
        {"gain_stamina", 1, 999, "from 1 to 999"},
        {"set_light", 0, MAX_LIGHT, "from 0 to 10"},
        {"change_light", 1, MAX_LIGHT, "from 1 to 10 or from -10 to -1"}};
    for (const Range& range : ranges)
    {
        CAPTURE(range.word);
        const bool aimed = range.word == "damage" || range.word == "guard";

        // The amounts at the ends of the range load, with a text that says
        // them. A change of Light may go down as far as it goes up
        std::vector<int> ends = {range.least, range.most};
        if (range.word == "change_light")
        {
            ends.push_back(-1);
            ends.push_back(-MAX_LIGHT);
        }
        for (const int amount : ends)
        {
            CAPTURE(amount);
            Fields done = effect(range.word, std::to_string(amount));
            if (aimed)
            {
                done = with(done, "target", R"("chosen")");
            }
            const std::string text = "\"Do it " +
                                     std::to_string(std::abs(amount)) +
                                     " times over\"";
            CHECK(problemsWith(with(testCardWith({done}), "text", text))
                      .empty());
        }

        // The amounts just past them don't, and nor does anything that
        // isn't a whole number. A number too big for 32 bits isn't let in
        // by being cut down to fit, nor one too big to be signed
        std::vector<Wrong> wrong = {{std::to_string(range.least - 1),
                                     std::to_string(range.least - 1)},
                                    {std::to_string(range.most + 1),
                                     std::to_string(range.most + 1)},
                                    {"2.5", "2.5"},
                                    {R"("2")", R"("2")"},
                                    {"4294967298", "4294967298"}};
        if (range.word == "change_light")
        {
            wrong.push_back({"-11", "-11"});
            wrong.push_back({"18446744073709551615", "18446744073709551615"});
        }
        for (const Wrong& value : wrong)
        {
            CAPTURE(value.written);
            Fields done = effect(range.word, value.written);
            if (aimed)
            {
                done = with(done, "target", R"("chosen")");
            }
            CHECK(problemsWith(testCardWith({done})) ==
                  testCardProblem(R"(effect 1: "amount" must be a whole )"
                                  "number " +
                                  range.words + ", not " + value.shown));
        }
    }
}

TEST_CASE("times is a whole number from 1 to 999")
{
    for (const std::string times : {"1", "2", "999"})
    {
        CAPTURE(times);
        CHECK(problemsWith(testCardWith({with(testEffect(), "times", times)}))
                  .empty());
    }
    const Content twice = loadWithCard(
        objectText(testCardWith({with(testEffect(), "times", "2")})));
    CHECK(twice.catalog.cards.at("test_card").effects.at(0).times == 2);

    const std::vector<Wrong> wrong = {{"0", "0"},
                                      {"-1", "-1"},
                                      {"1000", "1000"},
                                      {"1.5", "1.5"},
                                      {R"("2")", R"("2")"},
                                      {"4294967297", "4294967297"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(problemsWith(testCardWith(
                  {with(testEffect(), "times", value.written)})) ==
              testCardProblem(R"(effect 1: "times" must be a whole number )"
                              "from 1 to 999, not " +
                              value.shown));
    }
}

TEST_CASE("Damage and Guard are aimed, and the other effects aren't")
{
    // On a card, either may be aimed at any of the five
    const std::vector<std::pair<std::string, Target>> targets = {
        {"chosen", Target::Chosen},
        {"self", Target::Self},
        {"all_enemies", Target::AllEnemies},
        {"random_enemy", Target::RandomEnemy},
        {"hero", Target::Hero}};
    for (const std::string word : {"damage", "guard"})
    {
        for (const auto& target : targets)
        {
            CAPTURE(word);
            CAPTURE(target.first);
            const Fields aimed = with(effect(word, "2"), "target",
                                      "\"" + target.first + "\"");
            const Content loaded =
                loadWithCard(objectText(testCardWith({aimed})));
            CHECK(loaded.problems.empty());
            const CardDef& card = loaded.catalog.cards.at("test_card");
            CHECK(card.effects.at(0).target == target.second);
            CHECK(needsTarget(card) == (target.second == Target::Chosen));
        }
    }

    CHECK(problemsWith(testCardWith({without(testEffect(), "target")})) ==
          testCardProblem(R"(effect 1: "target" is missing)"));
    const std::string rule = R"(effect 1: "target" must be chosen, self, )"
                             "all_enemies, random_enemy or hero, not ";
    for (const std::string written :
         {R"("enemy")", R"("Self")", R"("allEnemies")", R"("all enemies")",
          "0"})
    {
        CAPTURE(written);
        CHECK(problemsWith(
                  testCardWith({with(testEffect(), "target", written)})) ==
              testCardProblem(rule + written));
    }

    // The other four take no target, and the loader aims them at self, so
    // a card with only those needs no enemy to be played at
    for (const std::string word :
         {"draw", "gain_stamina", "change_light", "set_light"})
    {
        CAPTURE(word);
        const Content loaded =
            loadWithCard(objectText(testCardWith({effect(word, "2")})));
        CHECK(loaded.problems.empty());
        const CardDef& card = loaded.catalog.cards.at("test_card");
        CHECK(card.effects.at(0).target == Target::Self);
        CHECK_FALSE(needsTarget(card));

        CHECK(problemsWith(testCardWith(
                  {with(effect(word, "2"), "target", R"("self")")})) ==
              testCardProblem("effect 1: \"target\" isn't a field of a " +
                              word + " effect"));
    }
}
