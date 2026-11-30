// Chapter 30's tests of the shipping side of a shipped game, as
// docs/SHIP.md says: saves that never make the game wait, the newest of a
// file winning, a failed save losing nothing, the expedition log kept in a
// browser, the crash log, the runner replaying one, and the version.
#include <cctype>    // std::isdigit, for the version's numbers
#include <filesystem>  // std::filesystem, to block a save
#include <fstream>   // std::ofstream, to write a crash log
#include <optional>  // std::optional, for a record read back
#include <string>    // std::string, for files and what's said
#include "Chapter30Helpers.h"
#include "doctest/doctest.h"
#include "game/Version.h"
#include "platform/Crash.h"
#include "platform/Saves.h"
#include "rules/Record.h"

using platform::SaveNumber;
using platform::SaveState;

TEST_CASE("A save asked for returns at once, and the newest save of a file "
          "wins")
{
    const std::string folder = emptyFolder("newest");

    // Held, nothing is written, so asking can't have waited for a write
    platform::holdSaves(true);
    const SaveNumber one = platform::saveSoonIn(folder, "a.txt", "one\n");
    const SaveNumber two = platform::saveSoonIn(folder, "a.txt", "two\n");
    const SaveNumber other = platform::saveSoonIn(folder, "b.txt", "bee\n");
    const SaveNumber three = platform::saveSoonIn(folder, "a.txt", "three\n");
    CHECK(one > 0);
    CHECK(two > one);
    CHECK(other > two);
    CHECK(three > other);
    CHECK_FALSE(there(folder + "/a.txt"));
    CHECK_FALSE(there(folder + "/b.txt"));
    CHECK(platform::saveState(one) == SaveState::Replaced);
    CHECK(platform::saveState(two) == SaveState::Replaced);
    CHECK(platform::saveState(three) == SaveState::Waiting);
    CHECK(platform::saveState(other) == SaveState::Waiting);

    // Let go, the newest of each file is written, and the others never are
    platform::finishSaves();
    CHECK(fileTextAt(folder + "/a.txt") == "three\n");
    CHECK(fileTextAt(folder + "/b.txt") == "bee\n");
    CHECK(platform::saveState(three) == SaveState::Kept);
    CHECK(platform::saveState(other) == SaveState::Kept);
    CHECK(platform::saveState(one) == SaveState::Replaced);
    CHECK(platform::saveProblem(three) == "");

    // Not held, a save is written by the time every one has finished
    const SaveNumber four = platform::saveSoonIn(folder, "a.txt", "four\n");
    platform::finishSaves();
    CHECK(platform::saveState(four) == SaveState::Kept);
    CHECK(fileTextAt(folder + "/a.txt") == "four\n");
    CHECK(platform::saveState(0) == SaveState::Waiting);
}

TEST_CASE("A save that fails loses nothing, and says so")
{
    const std::string folder = emptyFolder("failing");
    const SaveNumber before = platform::saveSoonIn(folder, "run.txt", "old\n");
    platform::finishSaves();
    REQUIRE(platform::saveState(before) == SaveState::Kept);

    // A folder where the save is written first stops it, as Chapter 22's
    // review's test of saveTextIn() stops one
    std::filesystem::create_directory(folder + "/run.txt.new");
    const SaveNumber failed = platform::saveSoonIn(folder, "run.txt", "new\n");
    platform::finishSaves();
    CHECK(platform::saveState(failed) == SaveState::Failed);
    CHECK(platform::saveProblem(failed) != "");
    CHECK(fileTextAt(folder + "/run.txt") == "old\n");

    // and once the way is clear, the next is kept whole
    std::filesystem::remove_all(folder + "/run.txt.new");
    const SaveNumber after = platform::saveSoonIn(folder, "run.txt", "new\n");
    platform::finishSaves();
    CHECK(platform::saveState(after) == SaveState::Kept);
    CHECK(fileTextAt(folder + "/run.txt") == "new\n");
    CHECK(platform::saveState(failed) == SaveState::Failed);
}

TEST_CASE("A browser keeps the expedition log too, and nothing more")
{
    CHECK(platform::keeps("run.txt", true));
    CHECK(platform::keeps("settings.txt", true));
    CHECK(platform::keeps("expeditions.txt", true));
    CHECK_FALSE(platform::keeps("expedition-7.txt", true));
    CHECK_FALSE(platform::keeps(platform::CRASH_LOG, true));
    CHECK(platform::keeps(platform::CRASH_LOG, false));
}

TEST_CASE("A crash log names the version, the data, the seed and the record "
          "so far, and nothing of the player or the computer")
{
    platform::CrashNotes notes;
    notes.version = game::VERSION;
    notes.fingerprint = 0xd8bfc859b594fc32ull;
    notes.seed = 22;
    notes.record = recordSoFar(fileTextAt(RECORDS_DIR "/run-22.txt"), 12);
    const std::string error =
        "Couldn't read C:\\Games\\Wickdown\\saves\\run.txt or "
        "C:/Games/Wickdown/saves/settings.txt, as \\\\server\\share\\x.dll "
        "and D:\\Users\\Wren\\AppData\\y.dll said, for wren";
    const std::string text =
        platform::crashLogText(notes, error, "C:\\Games\\Wickdown\\", "wren");
    const std::string head = std::string("crash\nversion ") + game::VERSION +
                             "\ndata d8bfc859b594fc32\nseed 22\nerror ";
    REQUIRE(text.rfind(head, 0) == 0);
    const std::string errorLine =
        text.substr(head.size(), text.find('\n', head.size()) - head.size());
    CHECK(errorLine.find("saves\\run.txt") != std::string::npos);
    CHECK(errorLine.find("saves/settings.txt") != std::string::npos);
    CHECK(errorLine.find("<a path>") != std::string::npos);
    CHECK(errorLine.find("<user>") != std::string::npos);
    for (const char* told : {"Games", "C:", "D:", "server", "Wren", "wren"})
    {
        CAPTURE(told);
        CHECK(text.find(told) == std::string::npos);
    }
    CHECK(text.substr(head.size() + errorLine.size()) ==
          "\nrecord\n" + notes.record);

    // An error that says nothing, and one of two lines
    CHECK(platform::crashLogText(notes, "", "C:\\Games\\Wickdown\\", "wren")
              .find("\nerror unknown\n") != std::string::npos);
    CHECK(platform::crashLogText(notes, "first\nsecond", "", "")
              .find("\nerror first second\n") != std::string::npos);
}

TEST_CASE("The runner replays a crash log's record to the moment before the "
          "error")
{
    const std::string folder = emptyFolder("crash");
    platform::CrashNotes notes;
    notes.version = game::VERSION;
    notes.fingerprint = 0xd8bfc859b594fc32ull;
    notes.seed = 22;
    notes.record = recordSoFar(fileTextAt(RECORDS_DIR "/run-22.txt"), 12);
    const std::string log = platform::crashLogText(
        notes, "Something went wrong", "", "");
    REQUIRE(log != "");
    {
        std::ofstream(folder + "/crash.txt", std::ios::binary) << log;
        std::ofstream(folder + "/record.txt", std::ios::binary)
            << notes.record;
    }

    // It says what the log says of the crash, and from Part 6's review that
    // the record ends at the last choice before it, and then shows the run
    // as runner show shows its record so far
    const RunnerSaid shown = runnerSaying(
        "show \"" + folder + "/record.txt\"", folder + "/shown.txt");
    REQUIRE(shown.passed);
    const std::optional<rules::Record> record =
        rules::Record::fromText(notes.record);
    REQUIRE(record.has_value());
    REQUIRE_FALSE(record->choices.empty());
    const RunnerSaid crashed = runnerSaying(
        "crash \"" + folder + "/crash.txt\"", folder + "/said.txt");
    CHECK(crashed.passed);
    CHECK(crashed.said ==
          std::string("A crash in Wickdown ") + game::VERSION +
              ", at seed 22: Something went wrong\nThe record ends at the "
              "last choice made before the error, choice " +
              std::to_string(record->choices.size()) + "\n" + shown.said);

    // A file that isn't a crash log is refused
    const RunnerSaid refused = runnerSaying(
        "crash \"" + folder + "/record.txt\"", folder + "/refused.txt");
    CHECK_FALSE(refused.passed);
}

TEST_CASE("The version is three whole numbers, with dots between them")
{
    const std::string version = game::VERSION;
    int numbers = 1;
    bool digit = false;
    bool whole = !version.empty();
    for (const char c : version)
    {
        if (c == '.')
        {
            whole = whole && digit;
            digit = false;
            ++numbers;
        }
        else
        {
            whole = whole && std::isdigit(static_cast<unsigned char>(c)) != 0;
            digit = true;
        }
    }
    CHECK((whole && digit));
    CHECK(numbers == 3);
}
