// Our own tests of the runner's batch command, from Chapter 26, beside the
// contract's in contracts/Chapter26BatchTests.cpp: what it refuses before it
// plays anything, and the summary of an earlier batch, which a crash
// doesn't leave behind.
#include <string>    // std::string, for folders and words
#include "doctest/doctest.h"
#include "../contracts/Chapter26Helpers.h"
#include "../contracts/DataHelpers.h"

namespace
{

// This text in quotes, for a command line
std::string quoted(const std::string& text)
{
    return "\"" + text + "\"";
}

}

TEST_CASE("A batch with data that has problems reports them, and plays "
          "nothing")
{
    const std::string data = freshFolder("batch_broken_data") + "/data";
    for (const char* file : {"cards.json", "enemies.json", "finds.json",
                             "encounters.json", "discoveries.json"})
    {
        writeFile(data, file, dataText(file));
    }
    writeFile(data, "tuning.json", "{ not json");
    const std::string folder = freshFolder("batch_broken");
    const Checked checked = runBatch(
        "2 1 " + quoted(folder) + " --data " + quoted(data), folder + ".txt");
    CAPTURE(checked.said);
    CHECK(checked.code != 0);
    CHECK(saidLine(checked, "The data files in " + data + " have"));
    CHECK_FALSE(fileThere(folder + "/runs.txt"));
    CHECK_FALSE(fileThere(folder + "/playing.txt"));
}

TEST_CASE("A batch refuses an option named twice, or with nothing after it")
{
    for (const char* words :
         {"--data a --data b", "--crash-at 1 --crash-at 2", "--crash-at x",
          "--take", "--never heavy_hammer --data"})
    {
        CAPTURE(words);
        const std::string folder = freshFolder("batch_badly");
        const Checked checked = runBatch(
            "2 1 " + quoted(folder) + " " + words, folder + ".txt");
        CHECK(checked.code != 0);
        CHECK(saidLine(checked, "Usage: runner batch"));
        CHECK_FALSE(fileThere(folder + "/runs.txt"));
    }
}

TEST_CASE("A batch that crashes leaves no summary, not even an earlier "
          "batch's")
{
    const std::string folder = freshFolder("batch_stale");
    REQUIRE(runBatch("1 1 " + quoted(folder), folder + ".txt").code == 0);
    REQUIRE(fileThere(folder + "/summary.txt"));
    const Checked crashed =
        runBatch("2 1 " + quoted(folder) + " --crash-at 2", folder + ".txt");
    CHECK(crashed.code != 0);
    CHECK_FALSE(fileThere(folder + "/summary.txt"));
    CHECK(fileText(folder + "/playing.txt") == "2\n");
    CHECK(linesOf(fileText(folder + "/runs.txt")).size() == 1);
}
