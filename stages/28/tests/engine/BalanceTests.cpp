// Our own tests of Chapter 27's balance runs, beside the contract's in
// contracts/Chapter27Tests.cpp and Chapter27JudgeTests.cpp: what runner
// numbers and runner compare refuse that the contract doesn't try, a
// --stall given twice, and starting finds named twice or by what isn't an
// id; and from Part 5's review, lines and summaries their records don't
// bear out, a stopped run's unfinished fight and targets, and the decks
// target with a copied tuning's starting deck.
#include <cstddef>   // std::size_t, for places in lists
#include <cstdint>   // std::uint64_t, for a hash
#include <cstdio>    // std::remove and std::snprintf
#include <optional>  // std::optional, for a record that may not read
#include <string>    // std::string, for folders and words
#include <utility>   // std::pair, for cases
#include <vector>    // std::vector, for runs' lines and problems
#include "doctest/doctest.h"
#include "content/Load.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "../contracts/Chapter26Helpers.h"
#include "../contracts/Chapter27Helpers.h"
#include "../contracts/DataHelpers.h"

namespace
{

// runner numbers, run on this folder, with what it said beside it
Checked numbersOf(const std::string& folder)
{
    return runRunner("numbers " + quotedWord(folder),
                     folder + ".numbers.txt");
}

// A hash as runs.txt writes it, in 16 hexadecimal digits
std::string hexOf(std::uint64_t hash)
{
    char text[17] = {};
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(hash));
    return text;
}

// A run's record, and the line runs.txt would give it, ended as end says
struct Stopped
{
    std::string record;
    RunLine line;
};

// The run of the record in this file, played with the real data, as a
// stopped run's would be: cut once the hero has been hurt in a fight still
// going, as endless, and cut just before that fight began, as stuck
struct Cuts
{
    Stopped inFight;
    Stopped before;
};

// The run of the record in this file cut, as Cuts says
Cuts cutsOf(const std::string& file)
{
    const content::Content& data = realData();
    const std::optional<rules::Record> record =
        rules::Record::fromText(fileText(file));
    REQUIRE(record.has_value());
    rules::Run run(data.catalog,
                   rules::newRun(data.catalog, data.tuning.run,
                                 data.tuning.startingDeck,
                                 data.tuning.startingHealth, record->seed,
                                 data.fingerprint));
    Cuts cuts;
    bool hurt = false;   // whether the fight going on has hurt the hero
    for (const rules::Choice& choice : record->choices)
    {
        const Stopped now{run.record().toText(),
                          RunLine{record->seed, "stuck", run.view().level,
                                  hexOf(run.hash())}};
        const std::size_t first = run.events().size();
        REQUIRE(run.apply(choice));
        for (std::size_t at = first; at < run.events().size(); ++at)
        {
            const rules::Event& event = run.events()[at];
            if (event.kind == rules::EventKind::FightStarted)
            {
                cuts.before = now;
                hurt = false;
            }
            hurt = hurt || (event.kind == rules::EventKind::Damaged &&
                            event.who == rules::HERO && event.amount > 0);
        }
        if (hurt && run.view().phase == rules::RunPhase::Fight)
        {
            cuts.inFight = {run.record().toText(),
                            RunLine{record->seed, "endless",
                                    run.view().level, hexOf(run.hash())}};
            return cuts;
        }
    }
    FAIL("the run's hero was never hurt in a fight that went on");
    return cuts;
}

// The lines of numbers.txt that start with these words
std::vector<std::string> linesStarting(const std::string& numbers,
                                       const std::string& words)
{
    std::vector<std::string> found;
    for (const std::string& line : linesOf(numbers))
    {
        if (line.rfind(words, 0) == 0)
        {
            found.push_back(line);
        }
    }
    return found;
}

}

TEST_CASE("runner numbers refuses a batch whose runs.txt holds fewer runs "
          "than its summary says, or whose record isn't there")
{
    const std::string folder = freshFolder("balance_short");
    REQUIRE(runBatch("3 1 " + quotedWord(folder), folder + ".txt").code == 0);
    const std::string runs = fileText(folder + "/runs.txt");
    std::vector<RunLine> lines = runLinesOf(runs);
    REQUIRE(lines.size() == 3);

    // A line short, as a runs.txt cut off would be
    writeFile(folder, "numbers.txt", "stale\n");
    writeFile(folder, "runs.txt",
              runsText({lines.begin(), lines.begin() + 2}));
    Checked checked = numbersOf(folder);
    CHECK(checked.code != 0);
    CHECK(saidLine(checked, folder +
                                "/runs.txt holds 2 runs, and its summary "
                                "says 3"));
    CHECK_FALSE(fileThere(folder + "/numbers.txt"));

    // A record taken away
    writeFile(folder, "runs.txt", runs);
    std::remove((folder + "/run-2.txt").c_str());
    checked = numbersOf(folder);
    CHECK(checked.code != 0);
    CHECK(saidLine(checked, "Run 2's record doesn't replay: " + folder +
                                "/run-2.txt isn't there"));
    CHECK_FALSE(fileThere(folder + "/numbers.txt"));
}

TEST_CASE("runner numbers and runner compare refuse words they can't use, "
          "and a runs.txt they can't read")
{
    const std::string folder = freshFolder("balance_words");
    for (const char* words :
         {"numbers", "numbers a b", "numbers a --data", "compare a",
          "compare a b c"})
    {
        CAPTURE(words);
        const Checked checked = runRunner(words, folder + "/said.txt");
        CHECK(checked.code != 0);
        const std::string command = std::string(words).substr(0, 7);
        CHECK(saidLine(checked, "Usage: runner " + command));
    }

    // A folder with no runs.txt, and one with a line that isn't a run's
    const std::string none = freshFolder("balance_none");
    const std::string bad = freshFolder("balance_bad");
    writeFile(bad, "runs.txt", "1 won 13 0123456789abcdef\n2 drawn 3 x\n");
    Checked checked = runRunner("compare " + quotedWord(bad) + " " +
                                    quotedWord(none),
                                folder + "/none.txt");
    CHECK(checked.code != 0);
    CHECK(saidLine(checked, none + " holds no runs.txt"));
    checked = runRunner("compare " + quotedWord(bad) + " " + quotedWord(bad),
                        folder + "/bad.txt");
    CHECK(checked.code != 0);
    CHECK(saidLine(checked,
                   bad + "/runs.txt has a line that isn't a run's: 2 drawn"));
}

TEST_CASE("A batch refuses --stall given twice")
{
    const std::string folder = freshFolder("balance_stall_twice");
    const Checked checked =
        runBatch("2 1 " + quotedWord(folder) + " --stall --stall",
                 folder + ".txt");
    CHECK(checked.code != 0);
    CHECK(saidLine(checked, "Usage: runner batch"));
    CHECK_FALSE(fileThere(folder + "/runs.txt"));
}

TEST_CASE("The starting finds may name a find twice, but nothing that "
          "isn't a find's id")
{
    const content::Content twice = loadWithTuning(
        R"({"startingHealth": 50, "startingDeck": ["brace"], )"
        R"("startingFinds": ["seep_flask", "seep_flask"]})");
    REQUIRE(twice.problems.empty());
    CHECK(twice.tuning.run.startingFinds ==
          std::vector<std::string>{"seep_flask", "seep_flask"});
    const content::Content number = loadWithTuning(
        R"({"startingHealth": 50, "startingDeck": ["brace"], )"
        R"("startingFinds": [7]})");
    CHECK(number.problems ==
          std::vector<content::Problem>{
              {"tuning.json", "",
               R"("startingFinds" names 7, which isn't a find in )"
               R"(finds.json)"}});
}

TEST_CASE("runner numbers refuses a run's line that its record doesn't bear "
          "out, and a summary that doesn't count the lines")
{
    // Seeds 1 to 3 are lost, on levels 9, 13 and 13, as the golden batch
    // has them
    const std::string played = freshFolder("balance_lines");
    REQUIRE(runBatch("3 1 " + quotedWord(played), played + ".txt").code == 0);
    const std::vector<RunLine> lines =
        runLinesOf(fileText(played + "/runs.txt"));
    REQUIRE(lines.size() == 3);
    for (const RunLine& line : lines)
    {
        REQUIRE(line.end == "lost");
    }

    // Each a line changed, with the original hash, in a batch whose summary
    // counts the lines as they are, so only the record can refuse it
    struct Case
    {
        const char* name;
        RunLine line;
        std::string why;
    };
    RunLine won = lines[1];
    won.end = "won";
    RunLine moved = lines[0];
    moved.level = lines[0].level >= 9 ? 8 : 9;
    RunLine stuck = lines[2];
    stuck.end = "stuck";
    RunLine endless = lines[2];
    endless.end = "endless";
    const std::vector<Case> cases = {
        {"balance_won", won,
         "Run 2's record doesn't replay: it ends lost on level 13, and "
         "runs.txt says won on level 13"},
        {"balance_level", moved,
         "Run 1's record doesn't replay: it ends lost on level " +
             std::to_string(lines[0].level) +
             ", and runs.txt says lost on level " +
             std::to_string(moved.level)},
        {"balance_stuck", stuck,
         "Run 3's record doesn't replay: it ends lost on level 13, and "
         "runs.txt says stuck on level 13"},
        {"balance_endless", endless,
         "Run 3's record doesn't replay: it ends lost on level 13, and "
         "runs.txt says endless on level 13"},
    };
    for (const Case& one : cases)
    {
        CAPTURE(one.name);
        const std::string folder = batchOf(one.name, played, {one.line});
        writeFile(folder, "numbers.txt", "stale\n");
        const Checked checked = numbersOf(folder);
        CAPTURE(checked.said);
        CHECK(checked.code != 0);
        CHECK(saidLine(checked, one.why));
        CHECK_FALSE(fileThere(folder + "/numbers.txt"));
    }

    // The lines as they are, under a summary that doesn't count them
    const std::string summary = fileText(played + "/summary.txt");
    REQUIRE(summary ==
            "runs 3\nseeds 1 to 3\nwon 0\nlost 3\nstuck 0\nendless 0\n");
    const std::string said = played + "/summary.txt ";
    const std::vector<std::pair<std::string, std::string>> summaries = {
        {"runs 3\nseeds 1 to 4\nwon 0\nlost 3\nstuck 0\nendless 0\n",
         said + "says seeds 1 to 4, and runs.txt's first and last runs are "
                "of seeds 1 and 3"},
        {"runs 3\nseeds 0 to 3\nwon 0\nlost 3\nstuck 0\nendless 0\n",
         said + "says seeds 0 to 3, and runs.txt's first and last runs are "
                "of seeds 1 and 3"},
        {"runs 3\nseeds 1 to 3\nwon 1\nlost 2\nstuck 0\nendless 0\n",
         said + "says won 1, lost 2, stuck 0 and endless 0, and runs.txt's "
                "lines say won 0, lost 3, stuck 0 and endless 0"},
        {"runs 3\nseeds 1 to 3\nwon 0\nlost 2\nstuck 0\nendless 1\n",
         said + "says won 0, lost 2, stuck 0 and endless 1, and runs.txt's "
                "lines say won 0, lost 3, stuck 0 and endless 0"},
        {"runs 3\nwon 0\nlost 3\nstuck 0\nendless 0\n",
         said + "doesn't say its seeds and how its runs ended after its "
                "runs, as a batch writes it"},
    };
    for (const auto& [text, why] : summaries)
    {
        CAPTURE(text);
        writeFile(played, "summary.txt", text);
        const Checked checked = numbersOf(played);
        CAPTURE(checked.said);
        CHECK(checked.code != 0);
        CHECK(saidLine(checked, why));
        CHECK_FALSE(fileThere(played + "/numbers.txt"));
    }
    writeFile(played, "summary.txt", summary);
    CHECK(numbersOf(played).code == 0);

    // Out of order, a run outside the summary's seeds is refused too
    const std::string mixed = batchOf("balance_mixed", played, lines);
    writeFile(mixed, "runs.txt", runsText({lines[0], lines[2], lines[1]}));
    writeFile(mixed, "summary.txt",
              "runs 3\nseeds 1 to 2\nwon 0\nlost 3\nstuck 0\nendless 0\n");
    const Checked checked = numbersOf(mixed);
    CHECK(checked.code != 0);
    CHECK(saidLine(checked, mixed + "/runs.txt holds seed 3, which isn't "
                                    "one of its summary's seeds 1 to 2"));
}

TEST_CASE("A stopped run's unfinished fight costs no health, and a batch "
          "with a stopped run meets no target")
{
    // Seeds 1 to 3 lost and 4 won, as the golden batch has them; seeds 2 to
    // 4 alone; and they with seed 1's run stopped in a fight, once the hero
    // was hurt there, or just before that fight began
    const std::string played = freshFolder("balance_stop_played");
    REQUIRE(runBatch("4 1 " + quotedWord(played), played + ".txt").code == 0);
    const std::vector<RunLine> lines =
        runLinesOf(fileText(played + "/runs.txt"));
    REQUIRE(lines.size() == 4);
    REQUIRE(lines[3].end == "won");
    const Cuts cuts = cutsOf(played + "/run-1.txt");
    const std::vector<RunLine> others(lines.begin() + 1, lines.end());
    const std::string finished =
        batchOf("balance_stop_finished", played, others);
    std::vector<RunLine> runs = others;
    runs.push_back(cuts.inFight.line);
    const std::string stopped = batchOf("balance_stop", played, runs);
    writeFile(stopped, "run-1.txt", cuts.inFight.record);
    runs.back() = cuts.before.line;
    const std::string before = batchOf("balance_stop_before", played, runs);
    writeFile(before, "run-1.txt", cuts.before.record);
    for (const std::string& folder : {finished, stopped, before})
    {
        const Checked counted = numbersOf(folder);
        CAPTURE(counted.said);
        REQUIRE(counted.code == 0);
    }
    const std::string without = fileText(finished + "/numbers.txt");
    const std::string with = fileText(stopped + "/numbers.txt");

    // The fight it was stopped in counts no fight, turn or health
    CHECK(linesStarting(with, "fight ") ==
          linesStarting(fileText(before + "/numbers.txt"), "fight "));

    // The batch without it meets two targets, and with it, none
    CHECK(numbersLine(without, "target wins") == "yes");
    CHECK(numbersLine(without, "target losses") == "yes");
    CHECK(numbersLine(with, "target wins") == "no");
    CHECK(numbersLine(with, "target losses") == "no");
    CHECK(numbersLine(with, "target decks") == "no");

    // Every other line is still counted, the stopped run's map among them
    CHECK(linesOf(with).size() == linesOf(without).size());
    CHECK(numbersLine(with, "endless") == "1");
    CHECK(numbersLine(with, "place fight") !=
          numbersLine(without, "place fight"));
    CHECK(with == countedNumbers(stopped, realData()));
}

TEST_CASE("The decks target leaves out a copied tuning's starting cards, "
          "even of a rarity that's offered, at the edge of 9 in 10")
{
    // A copy of the data whose runs start with 999 health and a Heavy
    // Hammer, a common card, beside the starting deck, played taking the
    // Thrown Rock whenever it's offered, and never any other card, so each
    // won run's deck is the starting deck's cards, with or without a rock
    const std::string data = freshFolder("balance_decks_data") + "/data";
    for (const char* file : {"cards.json", "enemies.json", "finds.json",
                             "encounters.json", "discoveries.json"})
    {
        writeFile(data, file, dataText(file));
    }
    std::string deck;
    for (const std::string& card : realData().tuning.startingDeck)
    {
        deck += "\"" + card + "\", ";
    }
    writeFile(data, "tuning.json",
              "{\n  \"startingHealth\": 999,\n  \"startingDeck\": [" + deck +
                  "\"heavy_hammer\"]\n}\n");
    const content::Content copy = content::loadFolder(data);
    REQUIRE(copy.problems.empty());
    REQUIRE(copy.catalog.findCard("heavy_hammer")->rarity ==
            rules::Rarity::Common);
    std::string never;
    for (const auto& [id, card] : copy.catalog.cards)
    {
        const bool offered = card.rarity == rules::Rarity::Common ||
                             card.rarity == rules::Rarity::Uncommon ||
                             card.rarity == rules::Rarity::Rare;
        never += offered && id != "thrown_rock" ? " --never " + id : "";
    }
    const std::string played = freshFolder("balance_decks_played");
    runBatch("40 1 " + quotedWord(played) + " --data " + quotedWord(data) +
                 " --take thrown_rock" + never,
             played + ".txt");

    // The won runs that ended with the hammer, by whether a rock was taken
    std::vector<RunLine> rock;
    std::vector<RunLine> noRock;
    for (const RunLine& line : runLinesOf(fileText(played + "/runs.txt")))
    {
        if (line.end != "won")
        {
            continue;
        }
        const std::optional<rules::Record> record = rules::Record::fromText(
            fileText(played + "/run-" + std::to_string(line.seed) + ".txt"));
        REQUIRE(record.has_value());
        rules::Run run(copy.catalog,
                       rules::newRun(copy.catalog, copy.tuning.run,
                                     copy.tuning.startingDeck,
                                     copy.tuning.startingHealth,
                                     record->seed, copy.fingerprint));
        REQUIRE(rules::replay(run, *record));
        bool hammer = false;
        bool thrown = false;
        for (const std::string& id : run.view().deck)
        {
            hammer = hammer || id.rfind("heavy_hammer", 0) == 0;
            thrown = thrown || id.rfind("thrown_rock", 0) == 0;
        }
        if (hammer)
        {
            (thrown ? rock : noRock).push_back(line);
        }
    }
    REQUIRE_MESSAGE(rock.size() >= 9, "too few won runs took a rock");
    REQUIRE_MESSAGE(noRock.size() >= 1, "every won run took a rock");

    // The hammer is in every won deck, but it's a starting card. With a rock
    // in 9 of 10 won decks, the target isn't met, and in 8 of 9, it is
    std::vector<RunLine> nine(rock.begin(), rock.begin() + 9);
    nine.push_back(noRock[0]);
    std::vector<RunLine> eight(rock.begin(), rock.begin() + 8);
    eight.push_back(noRock[0]);
    const std::vector<std::pair<std::vector<RunLine>, std::string>> edges = {
        {nine, "no"}, {eight, "yes"}};
    for (const auto& [runs, met] : edges)
    {
        CAPTURE(met);
        const std::string folder = batchOf("balance_decks_" + met, played,
                                           runs);
        REQUIRE(runRunner("numbers " + quotedWord(folder) + " --data " +
                              quotedWord(data),
                          folder + ".numbers.txt")
                    .code == 0);
        const std::string numbers = fileText(folder + "/numbers.txt");
        CHECK(numbersLine(numbers, "card heavy_hammer")
                  .find(" won " + std::to_string(runs.size())) !=
              std::string::npos);
        CHECK(numbersLine(numbers, "target decks") == met);
        CHECK(numbers == countedNumbers(folder, copy));
    }
}
