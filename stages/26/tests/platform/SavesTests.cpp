// Our own tests of the platform's saves, from Chapter 22's review, each in
// a folder of its own under the system's temporary folder: a save that
// fails leaves the one before it as it was, byte for byte, a retry
// replaces it whole, and a save set aside keeps its text beside the next;
// and from Chapter 23, the only saves a browser keeps.
#include <chrono>      // std::chrono, for a folder name no other run has
#include <filesystem>  // std::filesystem, for the tests' own folders
#include <optional>    // std::optional, for a file that isn't there
#include <string>      // std::string, for names and texts
#include "doctest/doctest.h"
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
