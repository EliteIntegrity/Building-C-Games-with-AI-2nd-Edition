// Chapter 16's tests of a discovery's outcomes in discoveries.json: each
// outcome's do, amount, card and find, what an option may have of them, the
// option every discovery must have that can always be taken, and an
// option's text, whose numbers match its outcomes' amounts. Each discovery is
// put first among the good discoveries, so the problems are all its own,
// and each problem is checked with its file, its entry and docs/DATA.md's
// exact words
#include <optional>  // std::nullopt, for a file a load is handed none of
#include <string>    // std::string, for JSON as text
#include <vector>    // std::vector, for problems, options and outcomes
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16DataHelpers.h"
#include "TestHelpers.h"

using content::Content;
using content::Problem;

// The problems with this discovery first among the good discoveries
static std::vector<Problem> problemsWith(const Fields& discovery)
{
    return loadWithDiscovery(discovery).problems;
}

// These problems with Test Discovery, sorted, since their order is the
// code's
static std::vector<Problem> testDiscoveryProblems(
    const std::vector<std::string>& whats)
{
    std::vector<Problem> problems;
    for (const std::string& what : whats)
    {
        problems.push_back({"discoveries.json", "test_discovery", what});
    }
    return sorted(problems);
}

// The problems with Test Discovery whose first option has this text and
// these outcomes, and whose second walks away, sorted
static std::vector<Problem> firstOption(const std::string& text,
                                        const std::vector<Fields>& outcomes)
{
    return sorted(problemsWith(
        testDiscoveryWith({optionWith(text, outcomes), walkAway()})));
}

// An outcome with this do and this amount, as it's written
static Fields amounted(const std::string& word, const std::string& amount)
{
    return outcomeOf(word, {{"amount", amount}});
}

// An option with this text and these outcomes, as JSON
static std::string optionText(const std::string& text,
                              const std::vector<Fields>& outcomes)
{
    return objectText(optionWith(text, outcomes));
}

TEST_CASE("An outcome is an object whose do is one of its words")
{
    CHECK(firstOption("Walk", {}).empty());
    const Fields notObject = with(testOption(), "outcomes", "[5]");
    CHECK(problemsWith(testDiscoveryWith({notObject, walkAway()})) ==
          testDiscoveryProblems(
              {"option 1, outcome 1: must be an object, not 5"}));

    // With no do, or one that isn't its words, its other fields aren't
    // checked, so its amount isn't, and nor is its option's text
    CHECK(firstOption("Take 12", {{{"amount", "-1"}}}) ==
          testDiscoveryProblems({R"(option 1, outcome 1: "do" is missing)"}));
    const std::string rule =
        R"(option 1, outcome 1: "do" must be heal, lose_health, )"
        R"(gain_silver, pay_silver, gain_find, add_card, pick_card, )"
        R"(leave_card, mend_card or trim_lamp, not )";
    for (const std::string written : {R"("damage")", R"("Heal")",
                                      R"("gain silver")", R"("trim")", "5"})
    {
        CAPTURE(written);
        CHECK(firstOption("Take 12", {{{"do", written}, {"amount", "-1"},
                                       {"card", "5"}, {"find", "7"}}}) ==
              testDiscoveryProblems({rule + written}));
    }

    // but a field that's no outcome's still is
    CHECK(firstOption("Jump", {{{"do", R"("jump")"},
                                {"target", R"("self")"}}}) ==
          testDiscoveryProblems(
              {rule + R"("jump")",
               R"(option 1, outcome 1: "target" isn't a field of an )"
               "outcome"}));
}

TEST_CASE("An outcome's amount is needed for those that have one, in range")
{
    struct Ranged
    {
        std::string word;
        int least;
        int most;
    };
    const std::vector<Ranged> ranged = {
        {"heal", 1, 999},        {"lose_health", 1, 999},
        {"gain_silver", 1, 999}, {"pay_silver", 1, 999},
        {"pick_card", 1, 5},     {"trim_lamp", 1, 10}};
    for (const Ranged& one : ranged)
    {
        CAPTURE(one.word);
        for (const int value : {one.least, one.most})
        {
            const std::string amount = std::to_string(value);
            CHECK(firstOption("By " + amount, {amounted(one.word, amount)})
                      .empty());
        }
        CHECK(firstOption("By 5", {outcomeOf(one.word)}) ==
              testDiscoveryProblems(
                  {R"(option 1, outcome 1: "amount" is missing)"}));

        const std::string rule =
            R"(option 1, outcome 1: "amount" must be a whole number from )" +
            std::to_string(one.least) + " to " + std::to_string(one.most) +
            ", not ";
        const std::vector<Wrong> wrong = {
            {std::to_string(one.least - 1), std::to_string(one.least - 1)},
            {std::to_string(one.most + 1), std::to_string(one.most + 1)},
            {"2.5", "2.5"},
            {R"("2")", R"("2")"},
            {"null", "null"}};
        for (const Wrong& value : wrong)
        {
            CAPTURE(value.written);
            CHECK(firstOption("By 2", {amounted(one.word, value.written)}) ==
                  testDiscoveryProblems({rule + value.shown}));
        }
    }

    // The others have none
    const std::string none = R"(option 1, outcome 1: "amount" isn't a field )";
    CHECK(firstOption("Search", {amounted("gain_find", "2")}) ==
          testDiscoveryProblems({none + "of a gain_find outcome"}));
    CHECK(firstOption("Take it", {outcomeOf("add_card",
                                            {{"card", R"("heavy_hammer")"},
                                             {"amount", "2"}})}) ==
          testDiscoveryProblems({none + "of an add_card outcome"}));
    CHECK(firstOption("Leave it", {amounted("leave_card", "1")}) ==
          testDiscoveryProblems({none + "of a leave_card outcome"}));
    CHECK(firstOption("Mend it", {amounted("mend_card", "1")}) ==
          testDiscoveryProblems({none + "of a mend_card outcome"}));
}

TEST_CASE("An add_card outcome names a card, and a gain_find may name a find")
{
    // An add_card outcome, or a gain_find, naming this, as it's written
    const auto adding = [](const std::string& written)
    {
        return outcomeOf("add_card", {{"card", written}});
    };
    const auto finding = [](const std::string& written)
    {
        return outcomeOf("gain_find", {{"find", written}});
    };
    CHECK(firstOption("Take it", {outcomeOf("add_card")}) ==
          testDiscoveryProblems(
              {R"(option 1, outcome 1: "card" is missing)"}));
    const std::string card =
        R"(option 1, outcome 1: "card" must be the id of a card in )"
        "cards.json, not ";
    const std::string find =
        R"(option 1, outcome 1: "find" must be the id of a find in )"
        "finds.json, not ";
    const std::vector<Wrong> wrong = {
        {R"("spade")", R"("spade")"},
        {R"("pale_crawler")", R"("pale_crawler")"},
        {R"("")", R"("")"},
        {"5", "5"}};
    for (const Wrong& value : wrong)
    {
        CAPTURE(value.written);
        CHECK(firstOption("Take it", {adding(value.written)}) ==
              testDiscoveryProblems({card + value.shown}));
        CHECK(firstOption("Take it", {finding(value.written)}) ==
              testDiscoveryProblems({find + value.shown}));
    }

    // A card's id isn't a find's, nor a find's a card's
    CHECK(firstOption("Take it", {finding(R"("brace")")}) ==
          testDiscoveryProblems({find + R"("brace")"}));
    CHECK(firstOption("Take it", {adding(R"("glowstone")")}) ==
          testDiscoveryProblems({card + R"("glowstone")"}));

    // and only they have them
    const std::string field = "option 1, outcome 1: ";
    const Fields brace = {{"card", R"("brace")"}};
    const Fields stone = {{"find", R"("glowstone")"}};
    CHECK(firstOption("Heal 5",
                      {outcomeOf("heal", {{"amount", "5"}, brace[0]})}) ==
          testDiscoveryProblems(
              {field + R"("card" isn't a field of a heal outcome)"}));
    CHECK(firstOption("Search", {outcomeOf("gain_find", brace)}) ==
          testDiscoveryProblems(
              {field + R"("card" isn't a field of a gain_find outcome)"}));
    CHECK(firstOption("Take it",
                      {outcomeOf("add_card", {brace[0], stone[0]})}) ==
          testDiscoveryProblems(
              {field + R"("find" isn't a field of an add_card outcome)"}));
    CHECK(firstOption("Leave it", {outcomeOf("leave_card", stone)}) ==
          testDiscoveryProblems(
              {field + R"("find" isn't a field of a leave_card outcome)"}));
}

TEST_CASE("A card or a find an outcome names is judged as it's written")
{
    // Against the cards as they're written, even one with problems of its
    // own, so that's all that's wrong
    const Fields broken = with(testCard(), "cost", "-1");
    const std::string discoveries = withFirst(
        goodDiscoveriesText(),
        objectText(testDiscoveryWith(
            {optionWith("Take it",
                        {outcomeOf("add_card", {{"card", R"("test_card")"}})}),
             walkAway()})));
    const Content named = content::loadText(
        withFirst(dataText("cards.json"), objectText(broken)),
        dataText("enemies.json"), dataText("tuning.json"),
        dataText("finds.json"), std::nullopt, discoveries);
    CHECK(named.problems ==
          std::vector<Problem>{
              {"cards.json", "test_card",
               R"("cost" must be a whole number from 0 to 999, not -1)"}});

    // and not at all when cards.json, or finds.json, isn't a list
    const std::string strange = withFirst(
        goodDiscoveriesText(),
        objectText(testDiscoveryWith(
            {optionWith("Take it",
                        {outcomeOf("add_card", {{"card", R"("spade")"}}),
                         outcomeOf("gain_find", {{"find", R"("spade")"}})}),
             walkAway()})));
    CHECK(content::loadText("{}", dataText("enemies.json"),
                            dataText("tuning.json"), dataText("finds.json"),
                            std::nullopt, strange)
              .problems ==
          std::vector<Problem>{
              {"cards.json", "", "must be a list of cards, not an object"},
              {"discoveries.json", "test_discovery",
               R"(option 1, outcome 2: "find" must be the id of a find in )"
               R"(finds.json, not "spade")"}});
    CHECK(content::loadText(dataText("cards.json"), dataText("enemies.json"),
                            dataText("tuning.json"), "{}", std::nullopt,
                            strange)
              .problems ==
          std::vector<Problem>{
              {"finds.json", "", "must be a list of finds, not an object"},
              {"discoveries.json", "test_discovery",
               R"(option 1, outcome 1: "card" must be the id of a card in )"
               R"(cards.json, not "spade")"}});
}

TEST_CASE("An option leaves behind or mends one card, and offers cards once")
{
    CHECK(firstOption("Leave a card, then choose one of 2",
                      {outcomeOf("leave_card"), amounted("pick_card", "2")})
              .empty());

    const std::string oneCard =
        "option 1: it has more than one leave_card or mend_card outcome, "
        "but it's taken with one card";
    CHECK(firstOption("Leave one, mend one",
                      {outcomeOf("leave_card"), outcomeOf("mend_card")}) ==
          testDiscoveryProblems({oneCard}));
    CHECK(firstOption("Mend two", {outcomeOf("mend_card"),
                                   outcomeOf("mend_card")}) ==
          testDiscoveryProblems({oneCard}));
    CHECK(firstOption("Choose from 2, then 3",
                      {amounted("pick_card", "2"),
                       amounted("pick_card", "3")}) ==
          testDiscoveryProblems(
              {"option 1: it has more than one pick_card outcome, but it can "
               "offer cards only once"}));
}

TEST_CASE("A discovery always has an option that can be taken")
{
    const std::string stuck =
        "it has no option without a pay_silver, leave_card or mend_card "
        "outcome, so the hero could be stuck there";
    const Fields pay =
        optionWith("Pay 5", {amounted("pay_silver", "5")});
    const Fields leave = optionWith("Leave a card", {outcomeOf("leave_card")});
    const Fields mend = optionWith("Mend a card", {outcomeOf("mend_card")});
    CHECK(problemsWith(testDiscoveryWith({pay, leave})) ==
          testDiscoveryProblems({stuck}));
    CHECK(problemsWith(testDiscoveryWith(
              {mend, optionWith("Pay 3 to heal 3",
                                {amounted("pay_silver", "3"),
                                 amounted("heal", "3")})})) ==
          testDiscoveryProblems({stuck}));

    // Losing health, or nothing at all, can always be done
    CHECK(problemsWith(testDiscoveryWith(
              {pay, optionWith("Lose 6", {amounted("lose_health", "6")})}))
              .empty());
    CHECK(problemsWith(testDiscoveryWith({pay, leave, walkAway()})).empty());

    // It's judged when its outcomes' dos can all be read, whatever else is
    // wrong with them
    CHECK(sorted(problemsWith(testDiscoveryWith(
              {pay, optionWith("Leave a card",
                               {amounted("leave_card", "2")})}))) ==
          testDiscoveryProblems(
              {stuck, R"(option 2, outcome 1: "amount" isn't a field of a )"
                      "leave_card outcome"}));

    // and not when one can't, or an option isn't an object, or its
    // outcomes aren't a list of objects, since it might have been the one
    CHECK(problemsWith(testDiscoveryWith(
              {pay, optionWith("Jump", {outcomeOf("jump")})})) ==
          testDiscoveryProblems(
              {R"(option 2, outcome 1: "do" must be heal, lose_health, )"
               R"(gain_silver, pay_silver, gain_find, add_card, pick_card, )"
               R"(leave_card, mend_card or trim_lamp, not "jump")"}));
    const auto afterPay = [&pay](const std::string& second)
    {
        return with(testDiscovery(), "options",
                    listText({objectText(pay), second}));
    };
    CHECK(problemsWith(afterPay("5")) ==
          testDiscoveryProblems({"option 2: must be an object, not 5"}));
    CHECK(problemsWith(afterPay(R"({"text": "Walk", "outcomes": {}})")) ==
          testDiscoveryProblems(
              {R"(option 2: "outcomes" must be a list of outcomes, not an )"
               "object"}));
    CHECK(problemsWith(afterPay(R"({"text": "Walk", "outcomes": [5]})")) ==
          testDiscoveryProblems(
              {"option 2, outcome 1: must be an object, not 5"}));
}

TEST_CASE("An option's text has its outcomes' amounts")
{
    const Fields ten = amounted("gain_silver", "10");
    CHECK(firstOption("Take 12 silver", {ten}) ==
          testDiscoveryProblems(
              {"option 1: the text has the number 12, which isn't the amount "
               "of any of its outcomes",
               "option 1, outcome 1: its amount, 10, isn't in the text"}));

    // 1 needn't be in it, and may always be
    CHECK(firstOption("Trim the lamp once more", {amounted("trim_lamp", "1")})
              .empty());
    CHECK(firstOption("Take 10 silver, 1 coin at a time", {ten}).empty());

    // A number is named once, however often it's there, and an outcome with
    // no amount adds none
    CHECK(firstOption("Take 7 silver, then 7 more", {ten}) ==
          testDiscoveryProblems(
              {"option 1: the text has the number 7, which isn't the amount "
               "of any of its outcomes",
               "option 1, outcome 1: its amount, 10, isn't in the text"}));
    CHECK(firstOption("Take 2 hammers", {outcomeOf("add_card",
                                                   {{"card",
                                                     R"("heavy_hammer")"}})}) ==
          testDiscoveryProblems(
              {"option 1: the text has the number 2, which isn't the amount "
               "of any of its outcomes"}));

    // The second option's second outcome
    CHECK(problemsWith(testDiscoveryWith(
              {walkAway(), optionWith("Heal 5", {amounted("heal", "5"),
                                                 amounted("lose_health",
                                                          "6")})})) ==
          testDiscoveryProblems(
              {"option 2, outcome 2: its amount, 6, isn't in the text"}));

    // It's checked only when the text and every outcome are otherwise fine
    CHECK(firstOption("Take 12 silver", {amounted("gain_silver", "0")}) ==
          testDiscoveryProblems(
              {R"(option 1, outcome 1: "amount" must be a whole number )"
               "from 1 to 999, not 0"}));
    CHECK(problemsWith(testDiscoveryWith(
              {with(optionWith("Take", {ten}), "text", "12"), walkAway()})) ==
          testDiscoveryProblems(
              {R"(option 1: "text" must be some text, not 12)"}));
}

TEST_CASE("An outcome's problems name its option and its place, from 1")
{
    // Option 3's second outcome, with the walk away first
    const std::string options = listText(
        {objectText(walkAway()), objectText(testOption()),
         optionText("Heal 5", {amounted("heal", "5"),
                               amounted("trim_lamp", "11")})});
    CHECK(problemsWith(with(testDiscovery(), "options", options)) ==
          testDiscoveryProblems(
              {R"(option 3, outcome 2: "amount" must be a whole number )"
               "from 1 to 10, not 11"}));
}
