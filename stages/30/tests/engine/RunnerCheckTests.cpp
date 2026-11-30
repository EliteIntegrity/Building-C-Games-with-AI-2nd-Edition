// Our own tests of the runner check, tests/CheckRunner.cmake, from Chapter
// 25, beside the contract's in contracts/Chapter25Tests.cpp: run with this
// build's runner on a copy of the records with no run's record, it says so
// on a line of its own, as it says every problem it finds. From Chapter 30,
// beside the contract's in contracts/Chapter30ShipTests.cpp, the runner's
// crash command on a practice fight's crash log, and one with nothing in
// play.
#include <filesystem>  // std::filesystem, to take the run's record away
#include <fstream>     // std::ofstream, to write a crash log
#include <string>      // std::string, for folders and what's said
#include "doctest/doctest.h"
#include "game/Version.h"
#include "platform/Crash.h"
#include "../contracts/Chapter25Helpers.h"
#include "../contracts/Chapter30Helpers.h"

TEST_CASE("The runner check says a records folder has no run's record on "
          "one line of its own")
{
    // The golden records, but the run's, run-22, and with no run saved in
    // a browser, as copyRecords() leaves out
    const std::string records = freshFolder("records_no_run");
    copyRecords(records);
    std::filesystem::remove(records + "/run-22.txt");
    std::filesystem::remove(records + "/run-22.hash");

    const Checked checked = checkRecords(records);
    CAPTURE(checked.said);
    CHECK(failed(checked));
    CHECK(saidLine(checked, records + " has no run's record, whose first "
                            "line is \"run\", to replay to its hash"));
    CHECK(saidLine(checked, records + " has no run saved in a browser"));
}

TEST_CASE("From Chapter 30, runner crash replays a practice fight's record "
          "so far as runner events does, and says when none was in play")
{
    const std::string folder = emptyFolder("crash_practice");
    platform::CrashNotes notes;
    notes.version = game::VERSION;
    notes.fingerprint = 0xd8bfc859b594fc32ull;
    notes.seed = 1;
    notes.record = recordSoFar(fileTextAt(RECORDS_DIR "/bats-1.txt"), 9);
    const std::string log =
        platform::crashLogText(notes, "Something went wrong", "", "");
    REQUIRE(log != "");

    // A copy made on Windows may end its lines with "\r\n", which reads the
    // same
    std::string windows;
    for (const char c : log)
    {
        windows += c == '\n' ? std::string("\r\n") : std::string(1, c);
    }
    {
        std::ofstream(folder + "/crash.txt", std::ios::binary) << windows;
        std::ofstream(folder + "/record.txt", std::ios::binary)
            << notes.record;
    }
    const RunnerSaid events = runnerSaying(
        "events \"" + folder + "/record.txt\"", folder + "/events.txt");
    REQUIRE(events.passed);
    const RunnerSaid crashed = runnerSaying(
        "crash \"" + folder + "/crash.txt\"", folder + "/said.txt");
    CHECK(crashed.passed);
    CHECK(crashed.said ==
          std::string("A crash in Wickdown ") + game::VERSION +
              ", at seed 1: Something went wrong\nThe record ends at the "
              "last choice made before the error, choice 3\n" +
              events.said);

    // With nothing in play, it says so, and replays nothing
    notes.seed = 0;
    notes.record = "";
    {
        std::ofstream(folder + "/nothing.txt", std::ios::binary)
            << platform::crashLogText(notes, "", "", "");
    }
    const RunnerSaid nothing = runnerSaying(
        "crash \"" + folder + "/nothing.txt\"", folder + "/none-said.txt");
    CHECK(nothing.passed);
    CHECK(nothing.said ==
          std::string("A crash in Wickdown ") + game::VERSION +
              ", at seed 0: unknown\nNo run or practice fight was in play, "
              "so there's no record to replay\n");

    // and a log that isn't there is refused
    CHECK_FALSE(runnerSaying("crash \"" + folder + "/gone.txt\"",
                             folder + "/gone-said.txt")
                    .passed);
}

