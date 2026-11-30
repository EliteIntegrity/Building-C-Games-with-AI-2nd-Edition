// Chapter 27's tests of the balance runs' numbers, as docs/BALANCE.md
// says, run with this build's runner, on Windows, under AddressSanitizer
// and in Node: runner numbers, which counts a batch's numbers from its
// files, the numbers it writes, which the test counts again, what it
// refuses, and the targets it says a batch meets.
#include <cstdint>   // std::uint64_t, for a fingerprint
#include <cstdio>    // std::snprintf, for a fingerprint in hexadecimal
#include <sstream>   // std::istringstream, to read the silver's line
#include <string>    // std::string, for paths and lines
#include <vector>    // std::vector, for runs' lines
#include "doctest/doctest.h"
#include "content/Load.h"
#include "rules/Card.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "Chapter26Helpers.h"
#include "Chapter27Helpers.h"
#include "DataHelpers.h"

namespace
{

// The fingerprint as runner numbers writes it, in 16 hexadecimal digits
std::string hexFingerprint(std::uint64_t fingerprint)
{
    char text[17] = {};
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(fingerprint));
    return text;
}

// runner numbers, run on this folder with these words after it, such as
// "--data <folder>", with what it said beside the folder
Checked numbersOf(const std::string& folder, const std::string& words = "")
{
    return runRunner("numbers " + quotedWord(folder) + " " + words,
                     folder + ".numbers.txt");
}

// Whether the deck the run of this record ended with, played with the
// real data, holds a card that isn't one of the starting deck's
bool holdsNewCard(const std::string& recordFile)
{
    const content::Content& data = realData();
    const std::optional<rules::Record> record =
        rules::Record::fromText(fileText(recordFile));
    REQUIRE(record.has_value());
    rules::Run run(data.catalog,
                   rules::newRun(data.catalog, data.tuning.run,
                                 data.tuning.startingDeck,
                                 data.tuning.startingHealth, record->seed,
                                 data.fingerprint));
    REQUIRE(rules::replay(run, *record));
    // A mended card counts as the card it was mended from
    for (const std::string& id : run.state().deck)
    {
        rules::Rarity rarity = data.catalog.findCard(id)->rarity;
        for (const auto& [other, card] : data.catalog.cards)
        {
            rarity = card.mended == id ? card.rarity : rarity;
        }
        if (rarity != rules::Rarity::Starter)
        {
            return true;
        }
    }
    return false;
}

// The runs of a batch, sorted by how they ended: won, lost on level 9 or
// deeper, and lost above it
struct Sorted
{
    std::vector<RunLine> won;
    std::vector<RunLine> lostLate;
    std::vector<RunLine> lostEarly;
};

// This batch's runs, sorted by how they ended
Sorted sortedRuns(const std::string& folder)
{
    Sorted sorted;
    for (const RunLine& line : runLinesOf(fileText(folder + "/runs.txt")))
    {
        if (line.end == "won")
        {
            sorted.won.push_back(line);
        }
        else if (line.end == "lost")
        {
            (line.level >= 9 ? sorted.lostLate : sorted.lostEarly)
                .push_back(line);
        }
    }
    return sorted;
}

// These runs, and then those, in one list
std::vector<RunLine> joined(std::vector<RunLine> runs,
                            const std::vector<RunLine>& more)
{
    runs.insert(runs.end(), more.begin(), more.end());
    return runs;
}

// The first count of these runs
std::vector<RunLine> firstOf(const std::vector<RunLine>& runs,
                             std::size_t count)
{
    REQUIRE(runs.size() >= count);
    return {runs.begin(), runs.begin() + static_cast<long>(count)};
}

}

TEST_CASE("runner numbers counts a batch from its files, as "
          "docs/BALANCE.md says")
{
    const std::string folder = freshFolder("numbers_eight");
    REQUIRE(runBatch("8 1 " + quotedWord(folder), folder + ".txt").code == 0);
    const Checked counted = numbersOf(folder);
    CHECK(counted.code == 0);
    REQUIRE(fileThere(folder + "/numbers.txt"));
    const std::string numbers = fileText(folder + "/numbers.txt");

    // It opens with the batch's summary, as it is, and the data's
    // fingerprint, and ends with the three targets
    const std::string summary = fileText(folder + "/summary.txt");
    CHECK(numbers.rfind(summary, 0) == 0);
    CHECK(numbersLine(numbers, "data") ==
          hexFingerprint(realData().fingerprint));
    const std::vector<std::string> lines = linesOf(numbers);
    REQUIRE(lines.size() > 3);
    CHECK(lines[lines.size() - 3].rfind("target wins ", 0) == 0);
    CHECK(lines[lines.size() - 2].rfind("target losses ", 0) == 0);
    CHECK(lines[lines.size() - 1].rfind("target decks ", 0) == 0);

    // The silver adds up: what the runs started with and earned, less what
    // they spent, is what they ended with
    std::istringstream silver(numbersLine(numbers, "silver"));
    std::string word;
    long long start = 0;
    long long earned = 0;
    long long spent = 0;
    long long end = 0;
    silver >> word >> start >> word >> earned >> word >> spent >> word >> end;
    CHECK(start == 8 * realData().tuning.run.startingSilver);
    CHECK(start + earned - spent == end);

    // Every number is as the test counts it again from the same files
    CHECK(numbers == countedNumbers(folder, realData()));

    // Counted again, it writes the same, replacing what was there
    writeFile(folder, "numbers.txt", "stale\n");
    CHECK(numbersOf(folder).code == 0);
    CHECK(fileText(folder + "/numbers.txt") == numbers);
}

TEST_CASE("runner numbers counts a batch that leans, with a copy of the "
          "data, and refuses one it can't replay")
{
    const std::string data =
        dataStartingWith("numbers_seep_data", {"seep_flask"});
    const content::Content copy = content::loadFolder(data);
    REQUIRE(copy.problems.empty());
    const std::string folder = freshFolder("numbers_seep");
    REQUIRE(runBatch("3 1 " + quotedWord(folder) + " --data " +
                         quotedWord(data) + " --take heavy_hammer",
                     folder + ".txt")
                .code == 0);

    // With the data it was played with, it counts it, the leaning in its
    // summary, and every run holding the find it started with
    REQUIRE(numbersOf(folder, "--data " + quotedWord(data)).code == 0);
    const std::string numbers = fileText(folder + "/numbers.txt");
    CHECK(numbers == countedNumbers(folder, copy));
    CHECK(numbersLine(numbers, "take") == "heavy_hammer");
    CHECK(numbersLine(numbers, "data") == hexFingerprint(copy.fingerprint));
    const std::string seep = numbersLine(numbers, "find seep_flask");
    CHECK(seep.find(" runs 3 ") != std::string::npos);

    // With the game's own data, its records don't replay, so it counts
    // nothing, and leaves no numbers, not even the ones it wrote before
    const Checked other = numbersOf(folder);
    CHECK(other.code != 0);
    CHECK(saidLine(other, "Run 1's record doesn't replay"));
    CHECK_FALSE(fileThere(folder + "/numbers.txt"));

    // A planted mistake: one digit of a run's hash in runs.txt changed
    std::vector<RunLine> runs = runLinesOf(fileText(folder + "/runs.txt"));
    REQUIRE(runs.size() == 3);
    runs[1].hash[15] = runs[1].hash[15] == '0' ? '1' : '0';
    writeFile(folder, "runs.txt", runsText(runs));
    const Checked planted = numbersOf(folder, "--data " + quotedWord(data));
    CHECK(planted.code != 0);
    CHECK(saidLine(planted, "Run 2's record doesn't replay"));
    CHECK_FALSE(fileThere(folder + "/numbers.txt"));

    // A batch with no summary isn't finished, as one that crashed isn't
    const std::string crashed = freshFolder("numbers_crashed");
    REQUIRE(runBatch("3 1 " + quotedWord(crashed) + " --crash-at 2",
                     crashed + ".txt")
                .code != 0);
    const Checked unfinished = numbersOf(crashed);
    CHECK(unfinished.code != 0);
    CHECK(saidLine(unfinished, crashed + " holds no finished batch"));
    CHECK_FALSE(fileThere(crashed + "/numbers.txt"));
}

TEST_CASE("numbers.txt says whether a batch meets each of the targets")
{
    // Runs to choose from, which the bot played with the real data
    const std::string played = freshFolder("targets_played");
    REQUIRE(runBatch("60 1 " + quotedWord(played), played + ".txt").code ==
            0);
    const Sorted runs = sortedRuns(played);
    REQUIRE_MESSAGE(runs.won.size() >= 2, "too few of the 60 runs were won");
    REQUIRE_MESSAGE(runs.lostLate.size() >= 5,
                    "too few of the 60 runs were lost on level 9 or deeper");
    REQUIRE_MESSAGE(runs.lostEarly.size() >= 1,
                    "none of the 60 runs was lost above level 9");

    // Each batch, put together from chosen runs, and what each target is
    struct Case
    {
        const char* name;
        std::vector<RunLine> runs;
        const char* wins;
        const char* losses;
    };
    const std::vector<RunLine> won1 = firstOf(runs.won, 1);
    const std::vector<RunLine> won2 = firstOf(runs.won, 2);
    const std::vector<RunLine> early1 = firstOf(runs.lostEarly, 1);
    const std::vector<Case> cases = {
        {"targets_quarter", joined(won1, firstOf(runs.lostLate, 3)), "yes",
         "yes"},
        {"targets_fifth", joined(won1, firstOf(runs.lostLate, 4)), "yes",
         "yes"},
        {"targets_third", joined(won1, joined(firstOf(runs.lostLate, 1),
                                              early1)),
         "yes", "no"},
        {"targets_sixth", joined(won1, firstOf(runs.lostLate, 5)), "no",
         "yes"},
        {"targets_two_fifths",
         joined(won2, joined(firstOf(runs.lostLate, 2), early1)), "no",
         "yes"},
        {"targets_none_won", joined(firstOf(runs.lostLate, 1), early1), "no",
         "no"},
    };
    for (const Case& one : cases)
    {
        CAPTURE(one.name);
        const std::string folder = batchOf(one.name, played, one.runs);
        REQUIRE(numbersOf(folder).code == 0);
        const std::string numbers = fileText(folder + "/numbers.txt");
        CHECK(numbersLine(numbers, "target wins") == one.wins);
        CHECK(numbersLine(numbers, "target losses") == one.losses);
        CHECK(numbers == countedNumbers(folder, realData()));

        // With one run won, any card it held but the starting deck's is in
        // every winning deck, and with none won, no card is
        std::vector<RunLine> wonHere;
        for (const RunLine& run : one.runs)
        {
            if (run.end == "won")
            {
                wonHere.push_back(run);
            }
        }
        if (wonHere.size() <= 1)
        {
            const bool newCard =
                wonHere.size() == 1 &&
                holdsNewCard(played + "/run-" +
                             std::to_string(wonHere[0].seed) + ".txt");
            CHECK(numbersLine(numbers, "target decks") ==
                  (newCard ? "no" : "yes"));
        }
    }
}

TEST_CASE("The bot plays John's seed, from his playtest, as any other")
{
    // His first whole run, in the Chapter 19 evidence, as docs/BALANCE.md
    // lists it: lost on level 13, after five fights won
    const std::string folder = freshFolder("numbers_john");
    REQUIRE(runBatch("1 683113654 " + quotedWord(folder), folder + ".txt")
                .code == 0);
    const std::vector<RunLine> lines =
        runLinesOf(fileText(folder + "/runs.txt"));
    REQUIRE(lines.size() == 1);
    CHECK(lines[0].seed == 683113654);
    CHECK((lines[0].end == "won" || lines[0].end == "lost"));
    REQUIRE(numbersOf(folder).code == 0);
    CHECK(fileText(folder + "/numbers.txt") ==
          countedNumbers(folder, realData()));
}
