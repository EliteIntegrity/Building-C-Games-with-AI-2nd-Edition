// Our own tests of the platform's saves, from Chapter 22's review, each in
// a folder of its own under the system's temporary folder: a save that
// fails leaves the one before it as it was, byte for byte, a retry
// replaces it whole, and a save set aside keeps its text beside the next;
// and from Chapter 23, the only saves a browser keeps. From Chapter 30, the
// saves asked for, held and let go, and a crash log's error line; and from
// Part 6's review, a file's two spellings, and a failed rename's words.
#include <chrono>      // std::chrono, for a folder name no other run has
#include <filesystem>  // std::filesystem, for the tests' own folders
#include <optional>    // std::optional, for a file that isn't there
#include <string>      // std::string, for names and texts
#include "doctest/doctest.h"
#include "platform/Crash.h"
#include "platform/Saves.h"

namespace fs = std::filesystem;

namespace
{

// A folder of the test's own, made fresh under the temporary folder, and
// taken away with all it holds once the test is done
class OwnFolder
{
public:
    // Makes it, with a name no other folder there has
    OwnFolder()
    {
        const auto now =
            std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path() /
                ("wickdown-saves-" + std::to_string(now));
        fs::create_directories(path_);
    }

    // Takes it away, ignoring anything that's in the way of that
    ~OwnFolder()
    {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }

    // It's taken away once, so it isn't copied
    OwnFolder(const OwnFolder&) = delete;
    OwnFolder& operator=(const OwnFolder&) = delete;

    // Its path, as the platform's saves take a folder
    std::string text() const
    {
        return path_.string();
    }

    // The path of the file or folder with this name in it
    fs::path operator/(const std::string& name) const
    {
        return path_ / name;
    }

private:
    fs::path path_;
};

// A record's text, with a line that a save cut short would lose
const std::string BEFORE = "run\nversion 3\ndata 0123456789abcdef\n"
                           "seed 7\npath 0\nplay 1 0\r\nend\n";

// and the one that replaces it, longer, so a short write would show
const std::string AFTER = BEFORE + "play 0 0\nplay 2\nend\nskip\n";

}

TEST_CASE("A save that fails leaves the one before it byte for byte, and a "
          "retry replaces it whole")
{
    const OwnFolder folder;
    REQUIRE(platform::saveTextIn(folder.text(), "run.txt", BEFORE) == "");
    CHECK(platform::loadTextIn(folder.text(), "run.txt") == BEFORE);
    CHECK_FALSE(fs::exists(folder / "run.txt.new"));

    // The file the save is written to first, beside it, can't be made,
    // since a folder is in its way, so the save fails, and says where
    fs::create_directory(folder / "run.txt.new");
    const std::string problem =
        platform::saveTextIn(folder.text(), "run.txt", AFTER);
    CHECK(problem.find("Couldn't save") == 0);
    CHECK(problem.find("run.txt") != std::string::npos);
    CHECK(platform::loadTextIn(folder.text(), "run.txt") == BEFORE);

    // Once it's out of the way, a retry replaces it, and leaves nothing
    // beside it. From Chapter 25, the folder is taken away whole, as Node
    // on Windows allows, where it won't remove a folder as it does a file,
    // as docs/SAME.md says
    fs::remove_all(folder / "run.txt.new");
    CHECK(platform::saveTextIn(folder.text(), "run.txt", AFTER) == "");
    CHECK(platform::loadTextIn(folder.text(), "run.txt") == AFTER);
    CHECK_FALSE(fs::exists(folder / "run.txt.new"));
}

TEST_CASE("A save set aside keeps its text under its new name, and the "
          "next save is its own")
{
    const OwnFolder folder;
    REQUIRE(platform::saveTextIn(folder.text(), "run.txt", BEFORE) == "");
    CHECK(platform::renameIn(folder.text(), "run.txt",
                             "run-7-version-2.txt") == "");
    CHECK_FALSE(platform::loadTextIn(folder.text(), "run.txt").has_value());
    CHECK(platform::loadTextIn(folder.text(), "run-7-version-2.txt") ==
          BEFORE);
    REQUIRE(platform::saveTextIn(folder.text(), "run.txt", AFTER) == "");
    CHECK(platform::loadTextIn(folder.text(), "run-7-version-2.txt") ==
          BEFORE);

    // A file that isn't there can't be renamed, and says so
    CHECK_FALSE(platform::renameIn(folder.text(), "gone.txt", "kept.txt")
                    .empty());
}

TEST_CASE("A browser keeps only the run's save and the volumes, and "
          "Windows keeps every save")
{
    for (const char* name : {"run.txt", "settings.txt"})
    {
        CAPTURE(name);
        CHECK(platform::keeps(name, true));
        CHECK(platform::keeps(name, false));
    }
    for (const char* name :
         {"expedition-7.txt", "run-7-version-2.txt", "run-7-dev-12.txt",
          "crawler-7.txt", "crawler-7-dev-12.txt", "run.txt.new", "run",
          "Run.txt", ""})
    {
        CAPTURE(name);
        CHECK_FALSE(platform::keeps(name, true));
        CHECK(platform::keeps(name, false));
    }
}

TEST_CASE("From Chapter 30, a save let go of writes what was held, in "
          "order, and one asked for again after it's kept is its own")
{
    const OwnFolder folder;
    platform::holdSaves(true);
    const platform::SaveNumber first =
        platform::saveSoonIn(folder.text(), "a.txt", BEFORE);
    const platform::SaveNumber second =
        platform::saveSoonIn(folder.text(), "b.txt", AFTER);
    CHECK(platform::saveState(first) == platform::SaveState::Waiting);
    CHECK_FALSE(fs::exists(folder / "a.txt"));

    // Let go without finishing, they're written all the same, by the time
    // every save has finished
    platform::holdSaves(false);
    platform::finishSaves();
    CHECK(platform::saveState(first) == platform::SaveState::Kept);
    CHECK(platform::saveState(second) == platform::SaveState::Kept);
    CHECK(platform::loadTextIn(folder.text(), "a.txt") == BEFORE);
    CHECK(platform::loadTextIn(folder.text(), "b.txt") == AFTER);

    // A kept save is never replaced by a newer one, which follows it
    const platform::SaveNumber third =
        platform::saveSoonIn(folder.text(), "a.txt", AFTER);
    platform::finishSaves();
    CHECK(platform::saveState(first) == platform::SaveState::Kept);
    CHECK(platform::saveState(third) == platform::SaveState::Kept);
    CHECK(platform::loadTextIn(folder.text(), "a.txt") == AFTER);

    // A number no save has had yet is Waiting, and says no problem
    CHECK(platform::saveState(third + 1000) == platform::SaveState::Waiting);
    CHECK(platform::saveProblem(third + 1000) == "");
}

TEST_CASE("From Part 6's review, a newer save of a file replaces one still "
          "waiting however the file's folder is spelled")
{
    const OwnFolder folder;
    platform::holdSaves(true);
    const platform::SaveNumber plain =
        platform::saveSoonIn(folder.text(), "a.txt", BEFORE);
    const platform::SaveNumber dotted =
        platform::saveSoonIn(folder.text() + "/.", "a.txt", AFTER);
    const platform::SaveNumber ended =
        platform::saveSoonIn(folder.text() + "/", "b.txt", BEFORE);
    const platform::SaveNumber bare =
        platform::saveSoonIn(folder.text(), "b.txt", AFTER);
    CHECK(platform::saveState(plain) == platform::SaveState::Replaced);
    CHECK(platform::saveState(ended) == platform::SaveState::Replaced);
    platform::finishSaves();
    CHECK(platform::saveState(plain) == platform::SaveState::Replaced);
    CHECK(platform::saveState(dotted) == platform::SaveState::Kept);
    CHECK(platform::saveState(ended) == platform::SaveState::Replaced);
    CHECK(platform::saveState(bare) == platform::SaveState::Kept);
    CHECK(platform::loadTextIn(folder.text(), "a.txt") == AFTER);
    CHECK(platform::loadTextIn(folder.text(), "b.txt") == AFTER);
}

#ifndef __EMSCRIPTEN__
TEST_CASE("From Part 6's review, a rename that fails names its file from "
          "the program's folder, never by its whole path")
{
    // The saves folder is the program's folder and "saves"
    const std::string saves = platform::savesFolder();
    const std::string program =
        saves.substr(0, saves.size() - std::string("saves").size());
    REQUIRE(program.size() > 3);
    const std::string problem =
        platform::renameIn(saves, "no-such-save.txt", "kept.txt");
    REQUIRE_FALSE(problem.empty());
    CHECK(problem.find(program) == std::string::npos);
    CHECK(problem.find("saves\\no-such-save.txt") != std::string::npos);
}
#endif

TEST_CASE("From Chapter 30, a crash log's error is one line with every "
          "path, the program's folder and the user's name taken out")
{
    platform::CrashNotes notes;
    notes.version = "1.2.3";
    notes.fingerprint = 0x00000000000000abull;
    notes.seed = 4294967295u;
    const std::string text = platform::crashLogText(
        notes,
        "Couldn't open \"C:\\Users\\Pat\\Wickdown\\data\\cards.json\"\r\n"
        "\tthen /home/pat/x.txt, (\\\\nas\\pat) and PAT's d:\\y, "
        "for PAT\n",
        "C:/Users/Pat/Wickdown/", "pat");
    CHECK(text == "crash\nversion 1.2.3\ndata 00000000000000ab\n"
                  "seed 4294967295\nerror Couldn't open \"data\\cards.json\" "
                  "then <a path>, (<a path>) and <user>'s <a path>, for "
                  "<user>\nrecord\n");

    // An error of nothing but spaces and line breaks says nothing
    CHECK(platform::crashLogText(notes, " \r\n\t ", "", "")
              .find("\nerror unknown\n") != std::string::npos);
}
