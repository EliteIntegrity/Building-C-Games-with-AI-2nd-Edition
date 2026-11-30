// Chapter 27's tests of judging a change, as docs/BALANCE.md says: runner
// compare, which judges two batches over the same seeds, a find judged by
// runs that start with it, from the tuning's starting finds, and a batch
// that stalls while the hero is hurt, for the question of whether stalling
// pays.
#include <optional>  // std::optional, for a record that may not read
#include <string>    // std::string, for paths and lines
#include <vector>    // std::vector, for runs' lines and finds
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

// A folder of this name holding a batch's runs.txt alone, as compare
// needs, for these seeds, from 1, each run won if won() says so, and
// otherwise ended as other says, each with a made-up hash
template <typename Won>
std::string batchWhere(const std::string& name, int seeds, Won won,
                       const std::string& other = "lost")
{
    std::vector<RunLine> lines;
    for (int seed = 1; seed <= seeds; ++seed)
    {
        lines.push_back(RunLine{static_cast<std::uint64_t>(seed),
                                won(seed) ? "won" : other, 13,
                                "0123456789abcdef"});
    }
    const std::string folder = freshFolder(name);
    writeFile(folder, "runs.txt", runsText(lines));
    return folder;
}

// What runner compare says of these two folders, and what it did
Checked compared(const std::string& first, const std::string& second)
{
    return runRunner("compare " + quotedWord(first) + " " +
                         quotedWord(second),
                     second + ".compared.txt");
}

// What compare must say of these numbers, as docs/BALANCE.md gives it,
// line by line
std::vector<std::string> verdictOf(int seeds, int firstWon, int secondWon,
                                   int onlyFirst, int onlySecond,
                                   const std::string& verdict)
{
    return {"seeds " + std::to_string(seeds),
            "won " + std::to_string(firstWon) + " " +
                std::to_string(secondWon),
            "only first " + std::to_string(onlyFirst),
            "only second " + std::to_string(onlySecond),
            "verdict " + verdict};
}

// The real data, with this as the starting finds' value in tuning.json,
// as JSON, such as ["seep_flask"]
content::Content loadStartingFinds(const std::string& finds)
{
    return loadWithTuning("{\"startingHealth\": 50, \"startingDeck\": "
                          "[\"brace\"], \"startingFinds\": " +
                          finds + "}");
}

}

TEST_CASE("runner compare judges two batches over the same seeds, as "
          "docs/BALANCE.md says")
{
    // The first wins seeds 1 to 100, the second 11 to 140: 10 won by the
    // first alone, 40 by the second alone. 30 squared is at least 4 times
    // 50, so the difference means something
    const std::string base = batchWhere("compare_base", 1000, [](int seed)
                                        { return seed <= 100; });
    const std::string more = batchWhere("compare_more", 1000, [](int seed)
                                        { return seed > 10 && seed <= 140; });
    Checked checked = compared(base, more);
    CHECK(checked.code == 0);
    CHECK(linesOf(checked.said) ==
          verdictOf(1000, 100, 130, 10, 40, "better"));
    checked = compared(more, base);
    CHECK(checked.code == 0);
    CHECK(linesOf(checked.said) ==
          verdictOf(1000, 130, 100, 40, 10, "worse"));

    // 10 and 20 alone: 10 squared is less than 4 times 30, so it doesn't,
    // and the runs the second didn't win are no wins, however they ended
    const std::string less = batchWhere(
        "compare_less", 1000, [](int seed) { return seed > 10 && seed <= 120; },
        "endless");
    CHECK(linesOf(compared(base, less).said) ==
          verdictOf(1000, 100, 110, 10, 20, "same"));

    // At the edge: 4 won by the second alone, and none by the first, as 16
    // is 4 times 4; and with 3, 9 is less than 12
    const std::string four = batchWhere("compare_four", 1000, [](int seed)
                                        { return seed <= 104; });
    const std::string three = batchWhere("compare_three", 1000, [](int seed)
                                         { return seed <= 103; });
    CHECK(linesOf(compared(base, four).said) ==
          verdictOf(1000, 100, 104, 0, 4, "better"));
    CHECK(linesOf(compared(base, three).said) ==
          verdictOf(1000, 100, 103, 0, 3, "same"));

    // Fewer than 1,000 seeds are too few to judge, however far apart
    const std::string small = batchWhere("compare_small", 999, [](int seed)
                                         { return seed <= 10; });
    const std::string smallMore = batchWhere(
        "compare_small_more", 999, [](int seed) { return seed <= 500; });
    CHECK(linesOf(compared(small, smallMore).said) ==
          verdictOf(999, 10, 500, 0, 490, "too few"));

    // Batches of other seeds, or of the same seeds in another order, aren't
    // compared at all
    const std::string other = batchWhere("compare_other", 1001, [](int seed)
                                         { return seed <= 100; });
    const Checked refused = compared(base, other);
    CHECK(refused.code != 0);
    CHECK(saidLine(refused,
                   "The two batches aren't of the same seeds, in the same "
                   "order"));
    std::vector<RunLine> lines = runLinesOf(fileText(base + "/runs.txt"));
    std::swap(lines[0], lines[1]);
    const std::string swapped = freshFolder("compare_swapped");
    writeFile(swapped, "runs.txt", runsText(lines));
    CHECK(compared(base, swapped).code != 0);
}

TEST_CASE("From Part 5's review, runner compare refuses a runs.txt of a "
          "seed repeated, of a seed too big, or of none, even beside one "
          "just the same")
{
    // One seed 1,000 times, lost in the first and won in the second, would
    // be judged better, though it's one run
    std::string lost;
    std::string won;
    for (int run = 0; run < 1000; ++run)
    {
        lost += "1 lost 13 0123456789abcdef\n";
        won += "1 won 13 0123456789abcdef\n";
    }
    struct Case
    {
        const char* name;
        std::string first;
        std::string second;
        std::string why;   // what it says of the first folder
    };
    const std::string tooBig = "4294967296 won 13 0123456789abcdef\n";
    const std::vector<Case> cases = {
        {"compare_repeated", lost, won,
         "/runs.txt holds seed 1 more than once"},
        {"compare_repeated_same", lost, lost,
         "/runs.txt holds seed 1 more than once"},
        {"compare_too_big", tooBig, tooBig,
         "/runs.txt has a line that isn't a run's: 4294967296 won"},
        {"compare_none", "", "", "/runs.txt holds no runs"},
    };
    for (const Case& one : cases)
    {
        CAPTURE(one.name);
        const std::string first = freshFolder(std::string(one.name) + "_1");
        const std::string second = freshFolder(std::string(one.name) + "_2");
        writeFile(first, "runs.txt", one.first);
        writeFile(second, "runs.txt", one.second);
        const Checked checked = compared(first, second);
        CAPTURE(checked.said);
        CHECK(checked.code != 0);
        CHECK(saidLine(checked, first + one.why));
        CHECK_FALSE(saidLine(checked, "verdict"));
    }

    // The biggest seed a batch can play is one
    const std::string biggest = freshFolder("compare_biggest");
    writeFile(biggest, "runs.txt", "4294967295 won 13 0123456789abcdef\n");
    const Checked checked = compared(biggest, biggest);
    CHECK(checked.code == 0);
    CHECK(saidLine(checked, "verdict too few"));
}

TEST_CASE("The tuning's starting finds start every run, and none leave the "
          "data's fingerprint as it was")
{
    const content::Content two =
        loadStartingFinds(R"(["seep_flask", "old_helmet"])");
    REQUIRE(two.problems.empty());
    CHECK(two.tuning.run.startingFinds ==
          std::vector<std::string>{"seep_flask", "old_helmet"});
    const content::Content none = loadStartingFinds("[]");
    REQUIRE(none.problems.empty());
    CHECK(none.tuning.run.startingFinds.empty());
    const content::Content leftOut = loadWithTuning(
        R"({"startingHealth": 50, "startingDeck": ["brace"]})");
    REQUIRE(leftOut.problems.empty());
    CHECK(none.fingerprint == leftOut.fingerprint);
    CHECK(two.fingerprint != leftOut.fingerprint);
    CHECK(loadStartingFinds(R"(["seep_flask"])").fingerprint !=
          two.fingerprint);

    // What isn't a list of finds' ids is refused, in docs/DATA.md's words
    using Problem = content::Problem;
    CHECK(loadStartingFinds(R"("seep_flask")").problems ==
          std::vector<Problem>{
              {"tuning.json", "",
               R"("startingFinds" must be a list of find ids, )"
               R"(not "seep_flask")"}});
    CHECK(loadStartingFinds(R"(["seep_flask", "pick_swing"])").problems ==
          std::vector<Problem>{
              {"tuning.json", "",
               R"("startingFinds" names "pick_swing", which isn't a find )"
               R"(in finds.json)"}});

    // A run the game starts with that tuning holds them from its start
    const content::Content& real = realData();
    rules::RunTuning tuning = real.tuning.run;
    tuning.startingFinds = {"seep_flask", "old_helmet"};
    const rules::RunSetup setup =
        rules::newRun(real.catalog, tuning, real.tuning.startingDeck,
                      real.tuning.startingHealth, 7, real.fingerprint);
    CHECK(setup.finds == tuning.startingFinds);
    const rules::Run run(real.catalog, setup);
    REQUIRE(run.view().finds.size() == 2);
    CHECK(run.view().finds[0] == rules::Find{"seep_flask", false});
    CHECK(run.view().finds[1] == rules::Find{"old_helmet", false});
    CHECK(rules::newRun(real.catalog, real.tuning.run,
                        real.tuning.startingDeck, real.tuning.startingHealth,
                        7, real.fingerprint)
              .finds.empty());

    // A copy of the data that starts with a find plays batches whose
    // records replay with that copy, and only with it
    const std::string data = dataStartingWith("finds_copy", {"seep_flask"});
    const std::string folder = freshFolder("finds_batch");
    REQUIRE(runBatch("2 1 " + quotedWord(folder) + " --data " +
                         quotedWord(data),
                     folder + ".txt")
                .code == 0);
    for (const RunLine& line : runLinesOf(fileText(folder + "/runs.txt")))
    {
        CAPTURE(line.seed);
        const std::string record =
            quotedWord(folder + "/run-" + std::to_string(line.seed) + ".txt");
        const Checked copy = runRunner("run " + record + " --data " +
                                           quotedWord(data),
                                       folder + ".replayed.txt");
        CHECK(copy.code == 0);
        CHECK(linesOf(copy.said) == std::vector<std::string>{line.hash});
        CHECK(runRunner("run " + record, folder + ".refused.txt").code != 0);
    }
}

TEST_CASE("A batch that stalls holds back its attacks while the hero is "
          "hurt, and says so in its summary")
{
    const std::string data = dataStartingWith("stall_data", {"seep_flask"});
    const content::Content copy = content::loadFolder(data);
    REQUIRE(copy.problems.empty());
    const std::string folder = freshFolder("stall_batch");
    const Checked played =
        runBatch("4 1 " + quotedWord(folder) + " --data " + quotedWord(data) +
                     " --stall --take heavy_hammer",
                 folder + ".txt");
    REQUIRE(played.code == 0);
    const std::vector<std::string> summary =
        linesOf(fileText(folder + "/summary.txt"));
    REQUIRE(summary.size() == 8);
    CHECK(summary[6] == "take heavy_hammer");
    CHECK(summary[7] == "stall");

    // Replayed in the test: no attack is played while the hero is hurt,
    // as far as turn STALL_TURNS, and some are, so the stalling ends
    int attacks = 0;
    int heldBack = 0;
    for (const RunLine& line : runLinesOf(fileText(folder + "/runs.txt")))
    {
        CAPTURE(line.seed);
        CHECK((line.end == "won" || line.end == "lost"));
        const std::optional<rules::Record> record = rules::Record::fromText(
            fileText(folder + "/run-" + std::to_string(line.seed) + ".txt"));
        REQUIRE(record.has_value());
        rules::Run run(copy.catalog,
                       rules::newRun(copy.catalog, copy.tuning.run,
                                     copy.tuning.startingDeck,
                                     copy.tuning.startingHealth, record->seed,
                                     copy.fingerprint));
        for (const rules::Choice& choice : record->choices)
        {
            if (run.state().phase == rules::RunPhase::Fight &&
                choice.kind == rules::ChoiceKind::Play)
            {
                const rules::FightView view = run.fight()->view();
                const std::string& id =
                    view.hand[static_cast<std::size_t>(choice.card)].id;
                const bool attack = copy.catalog.findCard(id)->kind ==
                                    rules::CardKind::Attack;
                const bool hurt = view.health < view.maxHealth &&
                                  view.turn <= STALL_TURNS;
                CHECK_FALSE((attack && hurt));
                attacks += attack ? 1 : 0;
                heldBack += hurt ? 1 : 0;
            }
            REQUIRE(run.apply(choice));
        }
    }
    CHECK(attacks > 0);
    CHECK(heldBack > 0);

    // Without --stall, the same batch attacks while the hero is hurt
    const std::string plain = freshFolder("stall_plain");
    REQUIRE(runBatch("4 1 " + quotedWord(plain) + " --data " +
                         quotedWord(data) + " --take heavy_hammer",
                     plain + ".txt")
                .code == 0);
    CHECK(fileText(plain + "/runs.txt") != fileText(folder + "/runs.txt"));
}
