// Chapter 26's tests of the bot in whole runs, as docs/BOT.md says: the
// fronts' allowed(), which the bot's callers hand it; the include check,
// which keeps the bot to the Views; and runs with the real data, played in
// the test, which replay, go deeper than chance and than the first Choice,
// and lean as they're told.
#include <cstddef>   // std::size_t, for places in lists
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for trees and ids
#include <vector>    // std::vector, for lists of choices
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "Chapter16Helpers.h"
#include "Chapter26Helpers.h"
#include "DataHelpers.h"

using namespace rules;

namespace
{

// A fight's allowed Choices, as Fight.h orders them, made from canApply()
std::vector<Choice> fightOrder(const Fight& fight)
{
    std::vector<Choice> all = {Choice::endTurn()};
    const FightState& state = fight.state();
    for (int card = 0; card < static_cast<int>(state.hand.size()); ++card)
    {
        all.push_back(Choice::play(card, NO_TARGET));
        for (int enemy = 0; enemy < static_cast<int>(state.enemies.size());
             ++enemy)
        {
            all.push_back(Choice::play(card, enemy));
        }
    }
    std::vector<Choice> allowed;
    for (const Choice& choice : all)
    {
        if (fight.canApply(choice))
        {
            allowed.push_back(choice);
        }
    }
    return allowed;
}

// A run's allowed Choices, as Run.h orders them, made from canApply()
std::vector<Choice> runOrder(const Run& run)
{
    const RunState& state = run.state();
    if (state.phase == RunPhase::Fight)
    {
        return fightOrder(*run.fight());
    }
    const int deck = static_cast<int>(state.deck.size());
    std::vector<Choice> all;
    for (int column = 0; column < COLUMNS; ++column)
    {
        all.push_back(Choice::path(column));
    }
    all.push_back(Choice::skipCards());
    for (int place = 0; place < static_cast<int>(state.offer.size()); ++place)
    {
        all.push_back(Choice::takeCard(place));
    }

    // From Chapter 31, with the owner's OK, the packs, after the takes
    for (int place = 0; place < static_cast<int>(state.offer.size()); ++place)
    {
        all.push_back(Choice::packCard(place));
    }
    all.push_back(Choice::rest());
    for (int card = 0; card < deck; ++card)
    {
        all.push_back(Choice::mend(card));
    }
    all.push_back(Choice::trim());
    all.push_back(Choice::moveOn());
    for (int place = 0; place < 10; ++place)
    {
        all.push_back(Choice::buyCard(place));
    }
    for (int place = 0; place < 10; ++place)
    {
        all.push_back(Choice::buyFind(place));
    }
    for (int card = 0; card < deck; ++card)
    {
        all.push_back(Choice::leaveCard(card));
    }
    for (int option = 0; option < 3; ++option)
    {
        for (int card = NO_CARD; card < deck; ++card)
        {
            all.push_back(Choice::option(option, card));
        }
    }
    std::vector<Choice> allowed;
    for (const Choice& choice : all)
    {
        if (run.canApply(choice))
        {
            allowed.push_back(choice);
        }
    }
    return allowed;
}

// A file of this name holding these #include lines, as a C++ file of the
// bot's would have them, with its first comment
std::string withIncludes(const std::vector<std::string>& includes)
{
    std::string text = "// A file of the bot's\n";
    for (const std::string& include : includes)
    {
        text += "#include " + include + "\n";
    }
    return text;
}

// The include check, tests/CheckIncludes.cmake, run on a small tree of the
// bot's, with this file of its own, and the rules' headers it may name
Checked checkBotIncludes(const std::string& name, const std::string& file)
{
    const std::string tree = freshFolder(name);
    for (const char* header :
         {"View.h", "RunView.h", "Choice.h", "Catalog.h", "Run.h", "Fight.h",
          "Record.h", "Amounts.h"})
    {
        writeFile(tree, std::string("src/rules/") + header,
                  "// A header of the rules\n#pragma once\n");
    }
    writeFile(tree, "src/content/Load.h", "// The loader\n#pragma once\n");
    writeFile(tree, "src/bot/Bot.cpp", file);
    return runCheck(INCLUDE_CHECK, {"ROOT=" + tree}, tree + ".said.txt");
}

// The real data's card ids that a bot leaning towards them takes: five of
// the design's commons
const std::vector<std::string> LEANED = {"heavy_hammer", "thrown_rock",
                                         "chisel_strike", "rope_line",
                                         "chalk_the_wall"};

}

TEST_CASE("A fight's allowed() is every Choice it allows but the dev "
          "screen's, in order")
{
    const Catalog catalog = testCatalog();
    for (const FightSetup& setup :
         {firstFight(),
          setupWith(mixedDeck(), {"drip_bat", "drip_bat", "husk"})})
    {
        Fight fight(catalog, setup);
        for (int made = 0; made < 200 && !fight.state().over; ++made)
        {
            CAPTURE(made);
            const std::vector<Choice> expected = fightOrder(fight);
            REQUIRE(fight.allowed() == expected);
            REQUIRE(fight.apply(expected[expected.size() > 1 ? 1 : 0]));
        }
        CHECK(fight.state().over);
        CHECK(fight.allowed().empty());
    }
}

TEST_CASE("A run's allowed() is every Choice it allows but the dev screen's, "
          "in its phase's order")
{
    const Catalog catalog = chapter16Catalog();
    for (std::uint32_t seed = 1; seed <= 12; ++seed)
    {
        CAPTURE(seed);
        Run run(catalog,
                newRun(catalog, RunTuning{}, starterDeck(), 50, seed, 99));
        Rng dice(seed);
        int made = 0;
        for (; made < 3000; ++made)
        {
            const RunPhase phase = run.state().phase;
            if (phase == RunPhase::Won || phase == RunPhase::Lost)
            {
                break;
            }
            CAPTURE(phase);
            const std::vector<Choice> expected = runOrder(run);
            REQUIRE(run.allowed() == expected);
            const int last = static_cast<int>(expected.size()) - 1;
            REQUIRE(run.apply(
                expected[static_cast<std::size_t>(dice.range(0, last))]));
        }
        REQUIRE(made < 3000);
        CHECK(run.allowed().empty());
    }
}

TEST_CASE("The include check lets the bot read the Views, and refuses it "
          "the fronts")
{
    CHECK(passedSaying(
        checkBotIncludes("bot_views",
                         withIncludes({"<vector>", "\"rules/View.h\"",
                                       "\"rules/RunView.h\"",
                                       "\"rules/Choice.h\"",
                                       "\"rules/Catalog.h\""})),
        "The include check passed"));
    for (const char* refused :
         {"rules/Run.h", "rules/Fight.h", "rules/Record.h", "rules/Amounts.h",
          "content/Load.h"})
    {
        CAPTURE(refused);
        const std::string include = std::string("\"") + refused + "\"";
        const Checked checked =
            checkBotIncludes("bot_front", withIncludes({include}));
        CHECK(checked.code != 0);
        CHECK(saidLine(checked, "src/bot/Bot.cpp includes " + include));
    }
}

TEST_CASE("A run the bot plays is a record like any other, which replays")
{
    const content::Content& data = realData();
    for (const std::uint32_t seed : {7u, 23u})
    {
        CAPTURE(seed);
        const Played played = playByBot(seed);
        CHECK_FALSE(played.stopped);
        CHECK((played.phase == RunPhase::Won ||
               played.phase == RunPhase::Lost));
        CHECK(playByBot(seed).record == played.record);

        Run again(data.catalog,
                  newRun(data.catalog, data.tuning.run,
                         data.tuning.startingDeck, data.tuning.startingHealth,
                         seed, data.fingerprint));
        REQUIRE(replay(again, played.record));
        CHECK(again.hash() == played.hash);
    }
}

TEST_CASE("The bot goes deeper than Choices at random, and than always the "
          "first")
{
    int bot = 0;
    int random = 0;
    int first = 0;
    int botWon = 0;
    int randomWon = 0;
    for (std::uint32_t seed = 1; seed <= 10; ++seed)
    {
        CAPTURE(seed);
        const Played played = playByBot(seed);
        CHECK_FALSE(played.stopped);
        bot += played.level;
        botWon += played.phase == RunPhase::Won ? 1 : 0;
        const Played chance = playAtRandom(seed);
        random += chance.level;
        randomWon += chance.phase == RunPhase::Won ? 1 : 0;
        first += playFirst(seed).level;
    }
    CHECK(bot > random);
    CHECK(bot > first);
    CHECK(botWon >= randomWon);
}

TEST_CASE("Leaning, the bot takes a card whenever it's offered, and never "
          "one it never takes")
{
    int offered = 0;
    for (std::uint32_t seed = 1; seed <= 10; ++seed)
    {
        CAPTURE(seed);
        const Played leaning = playByBot(seed, {LEANED, {}});
        CHECK_FALSE(leaning.stopped);
        for (const Reward& reward : leaning.rewards)
        {
            std::string wanted;
            for (const std::string& id : reward.offer)
            {
                for (const std::string& leaned : LEANED)
                {
                    if (wanted.empty() && id == leaned)
                    {
                        wanted = id;
                    }
                }
            }
            if (!wanted.empty())
            {
                ++offered;
                CHECK(reward.taken == wanted);
            }
        }

        const Played shunning = playByBot(seed, {{}, LEANED});
        CHECK_FALSE(shunning.stopped);
        for (const std::string& gained : shunning.gained)
        {
            for (const std::string& leaned : LEANED)
            {
                CHECK(gained != leaned);
            }
        }
    }
    CHECK(offered > 0);
}
