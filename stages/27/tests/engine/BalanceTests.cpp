// Our own tests of Chapter 27's balance runs, beside the contract's in
// contracts/Chapter27Tests.cpp and Chapter27JudgeTests.cpp: what runner
// numbers and runner compare refuse that the contract doesn't try, a
// --stall given twice, and starting finds named twice or by what isn't an
// id.
#include <cstdio>    // std::remove, to take a record away
#include <string>    // std::string, for folders and words
#include <vector>    // std::vector, for runs' lines and problems
#include "doctest/doctest.h"
#include "content/Load.h"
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
