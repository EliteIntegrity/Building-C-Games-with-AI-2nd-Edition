// Our own tests of the runner's batch command, from Chapter 26, beside the
// contract's in contracts/Chapter26BatchTests.cpp: what it refuses before it
// plays anything, and the summary of an earlier batch, which a crash
// doesn't leave behind; and from Part 5's review, a turn that never ends,
// stopped at its 1,000th choice, and seed 18190 always taking Limelight.
#include <cstddef>   // std::size_t, for places in lists
#include <string>    // std::string, for folders and words
#include <vector>    // std::vector, for a file's lines
#include "doctest/doctest.h"
#include "../contracts/Chapter26Helpers.h"
#include "../contracts/Chapter27Helpers.h"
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

namespace
{

// A copy of the real data in a folder of this name whose deck is two
// Drills, a made-up skill that costs 0, gains 1 Might and draws a card, so
// the bot's ready rule plays one after the other for ever, each drawing
// back the other: a turn that never ends, from Part 5's review. Its path
// "data" in the folder
std::string drillData(const std::string& name)
{
    const std::string data = freshFolder(name) + "/data";
    const std::string drill =
        "{\"id\": \"drill\", \"name\": \"Drill\", \"kind\": \"skill\", "
        "\"rarity\": \"starter\", \"cost\": 0, "
        "\"text\": \"Gain 1 Might, then draw a card\", "
        "\"effects\": [{\"do\": \"apply_status\", \"status\": \"might\", "
        "\"amount\": 1, \"target\": \"self\"}, "
        "{\"do\": \"draw\", \"amount\": 1}]}";
    writeFile(data, "cards.json", withFirst(dataText("cards.json"), drill));
    for (const char* file : {"enemies.json", "finds.json", "encounters.json",
                             "discoveries.json"})
    {
        writeFile(data, file, dataText(file));
    }
    writeFile(data, "tuning.json",
              "{\n  \"startingHealth\": 50,\n"
              "  \"startingDeck\": [\"drill\", \"drill\"]\n}\n");
    return data;
}

// How many of a record's lines are a Play
int playsIn(const std::string& record)
{
    int plays = 0;
    for (const std::string& line : linesOf(record))
    {
        plays += line.rfind("play ", 0) == 0 ? 1 : 0;
    }
    return plays;
}

}

TEST_CASE("A run whose turn never ends is stopped at its 1,000th choice, "
          "and the batch goes on to the next seed")
{
    const std::string data = drillData("batch_drill_data");
    const std::string folder = freshFolder("batch_drill");
    const Checked checked = runBatch(
        "2 1 " + quoted(folder) + " --data " + quoted(data), folder + ".txt");
    CAPTURE(checked.said);

    // Not 0, as the contract's cases check a runner that fails: std::system
    // gives the code it exits with on Windows, and in Node how it ended
    CHECK(checked.code != 0);
    CHECK(saidLine(checked, "Run 1 was stopped"));
    CHECK(saidLine(checked, "Run 2 was stopped"));
    const std::vector<std::string> lines =
        linesOf(fileText(folder + "/runs.txt"));
    REQUIRE(lines.size() == 2);
    for (int place = 0; place < 2; ++place)
    {
        const std::string seed = std::to_string(place + 1);
        CAPTURE(seed);
        CHECK(lines[static_cast<std::size_t>(place)].rfind(
                  seed + " endless 1 ", 0) == 0);

        // The first fight's first turn, all 1,000 of its choices Plays
        const std::string record =
            fileText(folder + "/run-" + seed + ".txt");
        CHECK(playsIn(record) == 1000);
        const Checked replayed = runRunner(
            "run " + quotedWord(folder + "/run-" + seed + ".txt") +
                " --data " + quotedWord(data),
            folder + "-replay-" + seed + ".txt");
        CHECK(replayed.code == 0);
        CHECK(linesOf(replayed.said).back() ==
              lines[static_cast<std::size_t>(place)].substr(
                  lines[static_cast<std::size_t>(place)].size() - 16));
    }
    CHECK(fileText(folder + "/summary.txt") ==
          "runs 2\nseeds 1 to 2\nwon 0\nlost 0\nstuck 0\nendless 2\n");
    CHECK_FALSE(fileThere(folder + "/playing.txt"));
}

TEST_CASE("Seed 18190, always taking Limelight, plays as it did once the "
          "bot stopped drawing back only the other Trim the Wick")
{
    // Round 3's shortest endless run, played whole by the production
    // runner, held to its line in batches/limelight-18190.txt, which is made
    // again as the golden batch is, when the bot or the rules change on
    // purpose
    const std::string golden =
        std::string(BATCHES_DIR) + "/limelight-18190.txt";
    REQUIRE(fileThere(golden));
    const std::string folder = freshFolder("batch_limelight");
    const Checked checked = runBatch(
        "1 18190 " + quoted(folder) + " --take limelight", folder + ".txt");
    CAPTURE(checked.said);
    CHECK(checked.code == 0);
    CHECK(fileText(folder + "/runs.txt") == fileText(golden));
}
