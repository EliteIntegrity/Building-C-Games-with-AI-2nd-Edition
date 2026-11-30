// Chapter 26's tests of the runner's batches, as docs/BOT.md says, run with
// this build's runner, on Windows, under AddressSanitizer and in Node: the
// files a batch writes, its records, which replay, a batch split and
// joined, a fight that never ends, a crash, the leanings and what it
// refuses, and the golden batch.
#include <cstdlib>   // std::system, to replay a record
#include <regex>     // std::regex, to read a batch's lines
#include <string>    // std::string, for paths and lines
#include <vector>    // std::vector, for lines
#include "doctest/doctest.h"
#include "Chapter26Helpers.h"

namespace
{

// This text in quotes, for a command line
std::string quoted(const std::string& text)
{
    return "\"" + text + "\"";
}

// What `runner run` prints for this record, with these words after it,
// such as "--data <folder>", as a person runs it: its hash, on a line of its
// own, or nothing if it failed
std::vector<std::string> replayed(const std::string& record,
                                  const std::string& words)
{
    const std::string said = record + ".replayed.txt";
    const std::string command = "cd . && " + quoted(RUNNER_PROGRAM) +
                                " run " + quoted(record) + " " + words +
                                " > " + quoted(said) + " 2>&1";
    if (std::system(command.c_str()) != 0)
    {
        return {};
    }
    return linesOf(fileText(said));
}

// The parts of one of runs.txt's lines: seed, end, level and hash
struct Line
{
    std::string seed;
    std::string end;
    std::string level;
    std::string hash;
};

// The parts of this line, which must be as docs/BOT.md says
Line partsOf(const std::string& line)
{
    static const std::regex form(
        "^([0-9]+) (won|lost|stuck|endless) ([0-9]+) ([0-9a-f]{16})$");
    std::smatch parts;
    REQUIRE_MESSAGE(std::regex_match(line, parts, form), line);
    return Line{parts[1], parts[2], parts[3], parts[4]};
}

// The summary docs/BOT.md gives for these runs from this seed, of which
// these many were won, lost, stuck and endless, with these leanings' lines
std::string summaryOf(int runs, int first, int won, int lost, int stuck,
                      int endless, const std::string& leanings = "")
{
    return "runs " + std::to_string(runs) + "\nseeds " +
           std::to_string(first) + " to " + std::to_string(first + runs - 1) +
           "\nwon " + std::to_string(won) + "\nlost " + std::to_string(lost) +
           "\nstuck " + std::to_string(stuck) + "\nendless " +
           std::to_string(endless) + "\n" + leanings;
}

}

TEST_CASE("A batch writes a line for each run, each run's record, which "
          "replays, and its summary")
{
    const std::string folder = freshFolder("batch_three");
    const Checked checked = runBatch("3 1 " + quoted(folder), folder + ".txt");
    CHECK(checked.code == 0);
    CHECK(saidLine(checked, "Played 3 runs in"));

    const std::vector<std::string> lines =
        linesOf(fileText(folder + "/runs.txt"));
    REQUIRE(lines.size() == 3);
    int won = 0;
    for (int place = 0; place < 3; ++place)
    {
        CAPTURE(place);
        const Line line = partsOf(lines[static_cast<std::size_t>(place)]);
        CHECK(line.seed == std::to_string(1 + place));
        CHECK((line.end == "won" || line.end == "lost"));
        won += line.end == "won" ? 1 : 0;
        const std::string record = folder + "/run-" + line.seed + ".txt";
        REQUIRE(fileThere(record));
        CHECK(fileText(record).rfind("run\n", 0) == 0);
        CHECK(replayed(record, "") == std::vector<std::string>{line.hash});
    }
    CHECK(fileText(folder + "/summary.txt") == summaryOf(3, 1, won, 3 - won,
                                                         0, 0));
    CHECK_FALSE(fileThere(folder + "/playing.txt"));
}

TEST_CASE("A batch split in two is the same as the batch whole")
{
    const std::string whole = freshFolder("batch_whole");
    const std::string front = freshFolder("batch_front");
    const std::string back = freshFolder("batch_back");
    REQUIRE(runBatch("4 5 " + quoted(whole), whole + ".txt").code == 0);
    REQUIRE(runBatch("1 5 " + quoted(front), front + ".txt").code == 0);
    REQUIRE(runBatch("3 6 " + quoted(back), back + ".txt").code == 0);
    CHECK(fileText(whole + "/runs.txt") ==
          fileText(front + "/runs.txt") + fileText(back + "/runs.txt"));
    for (const char* seed : {"5", "6", "7", "8"})
    {
        CAPTURE(seed);
        const std::string name = std::string("/run-") + seed + ".txt";
        const std::string part = seed[0] == '5' ? front : back;
        CHECK(fileText(whole + name) == fileText(part + name));
    }
}

TEST_CASE("A fight that would never end is ended by the cold, and the "
          "batch goes on")
{
    // From Chapter 27's first balance round, the cold ends every fight, as
    // rules/Fight.h says, so no run of the endless data is stopped: each is
    // lost to the cold on level 1, long before a fight's turn 101
    const std::string data = endlessData("batch_endless_data");
    const std::string folder = freshFolder("batch_endless");
    const Checked checked =
        runBatch("2 1 " + quoted(folder) + " --data " + quoted(data),
                 folder + ".txt");
    CHECK(checked.code == 0);
    CHECK_FALSE(saidLine(checked, "Run 1 was stopped"));
    CHECK_FALSE(saidLine(checked, "Run 2 was stopped"));

    const std::vector<std::string> lines =
        linesOf(fileText(folder + "/runs.txt"));
    REQUIRE(lines.size() == 2);
    for (const std::string& text : lines)
    {
        const Line line = partsOf(text);
        CHECK(line.end == "lost");
        CHECK(line.level == "1");
        CHECK(replayed(folder + "/run-" + line.seed + ".txt",
                       "--data " + quoted(data)) ==
              std::vector<std::string>{line.hash});
    }
    CHECK(fileText(folder + "/summary.txt") == summaryOf(2, 1, 0, 2, 0, 0));
}

TEST_CASE("A crash leaves its seed, and the lines of the runs before it")
{
    const std::string folder = freshFolder("batch_crash");
    const Checked checked =
        runBatch("5 1 " + quoted(folder) + " --crash-at 3", folder + ".txt");
    CHECK(checked.code != 0);
    CHECK(fileText(folder + "/playing.txt") == "3\n");
    const std::vector<std::string> lines =
        linesOf(fileText(folder + "/runs.txt"));
    REQUIRE(lines.size() == 2);
    CHECK(partsOf(lines[0]).seed == "1");
    CHECK(partsOf(lines[1]).seed == "2");
    CHECK_FALSE(fileThere(folder + "/run-3.txt"));
    CHECK_FALSE(fileThere(folder + "/summary.txt"));

    const std::string again = freshFolder("batch_crash_again");
    CHECK(runBatch("1 3 " + quoted(again), again + ".txt").code == 0);
    CHECK(linesOf(fileText(again + "/runs.txt")).size() == 1);
}

TEST_CASE("A batch's leanings are in its summary, and it refuses what it "
          "can't play")
{
    const std::string folder = freshFolder("batch_leaning");
    const Checked leaning = runBatch(
        "2 1 " + quoted(folder) +
            " --take heavy_hammer --never thrown_rock --take rope_line",
        folder + ".txt");
    REQUIRE(leaning.code == 0);
    const std::vector<std::string> summary =
        linesOf(fileText(folder + "/summary.txt"));
    REQUIRE(summary.size() == 9);
    CHECK(summary[6] == "take heavy_hammer");
    CHECK(summary[7] == "take rope_line");
    CHECK(summary[8] == "never thrown_rock");

    const std::string unknown = freshFolder("batch_unknown");
    const Checked refused =
        runBatch("2 1 " + quoted(unknown) + " --take no_such_card",
                 unknown + ".txt");
    CHECK(refused.code != 0);
    CHECK(saidLine(refused, "The catalog has no card no_such_card"));
    CHECK_FALSE(fileThere(unknown + "/runs.txt"));

    for (const char* words :
         {"0 1", "x 1", "2 -1", "2 4294967295", "2", "2 1 a b"})
    {
        CAPTURE(words);
        const std::string bad = freshFolder("batch_bad");
        const Checked badly =
            runBatch(std::string(words) + " " + quoted(bad), bad + ".txt");
        CHECK(badly.code != 0);
        CHECK_FALSE(fileThere(bad + "/runs.txt"));
    }
}

TEST_CASE("The golden batch: the first ten seeds play as they always have, "
          "in every build")
{
    const std::string golden = std::string(BATCHES_DIR) + "/seeds-1-10.txt";
    REQUIRE_MESSAGE(fileThere(golden),
                    "tests/batches/seeds-1-10.txt, the golden batch, isn't "
                    "there yet, as docs/BOT.md says");
    const std::string folder = freshFolder("batch_golden");
    CHECK(runBatch("10 1 " + quoted(folder), folder + ".txt").code == 0);
    CHECK(linesOf(fileText(folder + "/runs.txt")) ==
          linesOf(fileText(golden)));
}
