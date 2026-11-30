// Our own tests, from Part 6's review, of the run's last save as the game
// closes, as screen/run/LastSave.h says: held as the game closes, with an
// older save in place, a failed save says so in SDL's log and asks, and
// Try Again writes it, or Leave leaves the older save as it was; and what
// the box says names no folder.
#include <filesystem>  // std::filesystem, to block a save and clear the way
#include <string>      // std::string, for saves and what's said
#include "doctest/doctest.h"
#include "platform/Saves.h"
#include "screen/run/LastSave.h"
#include "../../contracts/Chapter25Helpers.h"
#include "../../contracts/DataHelpers.h"

using namespace screen::run;

namespace
{

// The run's save, as game::RUN_SAVE names it
const std::string RUN = "run.txt";

// The older save in place, and the last choice's, which fails at first
const std::string OLDER = "run\nolder\n";
const std::string NEWER = "run\nnewer\n";

// A folder with the older save in it, and the way to the next save blocked
// by a folder where its file is written first, as Chapter 30's contract
// blocks one; and the last choice's save, asked for while saves are held,
// as the game closes
platform::SaveNumber heldAndBlocked(const std::string& folder)
{
    REQUIRE(platform::saveTextIn(folder, RUN, OLDER) == "");
    std::filesystem::create_directory(folder + "/run.txt.new");
    platform::holdSaves(true);
    const platform::SaveNumber last =
        platform::saveSoonIn(folder, RUN, NEWER);
    CHECK(platform::saveState(last) == platform::SaveState::Waiting);
    return last;
}

}

TEST_CASE("A run's last save that fails as the game closes says so, and Try "
          "Again writes it once more")
{
    const std::string folder = freshFolder("last_save_try_again");
    const platform::SaveNumber last = heldAndBlocked(folder);
    int asked = 0;
    int saved = 0;
    std::string shown;
    const LastSaveSettled settled = settleLastSave(
        last,
        [&]()
        {
            ++saved;
            return platform::saveSoonIn(folder, RUN, NEWER);
        },
        [&](const std::string& words)
        {
            ++asked;
            shown = words;

            // The player clears the way before trying again
            std::filesystem::remove_all(folder + "/run.txt.new");
            return LastSaveAnswer::TryAgain;
        });
    CHECK(settled.kept);
    CHECK(asked == 1);
    CHECK(saved == 1);
    REQUIRE(settled.said.size() == 1);
    CHECK(settled.said[0].rfind(
              "Couldn't save the run as the game closed: Couldn't save ", 0) ==
          0);
    CHECK(readText(folder + "/" + RUN) == NEWER);

    // What the box says names no folder and no file
    CHECK(shown.rfind("Your last choice wasn't saved, because ", 0) == 0);
    CHECK(shown.find_first_of("\\/") == std::string::npos);
    CHECK(shown.find("run.txt") == std::string::npos);
    CHECK(shown.find(folder) == std::string::npos);
}

TEST_CASE("A run's last save that fails as the game closes says so, and "
          "Leave leaves the older save as it was")
{
    const std::string folder = freshFolder("last_save_leave");
    const platform::SaveNumber last = heldAndBlocked(folder);
    int asked = 0;
    int saved = 0;
    const LastSaveSettled settled = settleLastSave(
        last,
        [&]()
        {
            ++saved;
            return platform::saveSoonIn(folder, RUN, NEWER);
        },
        [&](const std::string&)
        {
            ++asked;
            return LastSaveAnswer::Leave;
        });
    CHECK_FALSE(settled.kept);
    CHECK(asked == 1);
    CHECK(saved == 0);
    CHECK(settled.said.size() == 1);
    CHECK(readText(folder + "/" + RUN) == OLDER);
    std::filesystem::remove_all(folder + "/run.txt.new");
}

TEST_CASE("A run's last save that's kept as the game closes asks nothing")
{
    const std::string folder = freshFolder("last_save_kept");
    platform::holdSaves(true);
    const platform::SaveNumber last =
        platform::saveSoonIn(folder, RUN, NEWER);
    bool asked = false;
    const LastSaveSettled settled = settleLastSave(
        last, [] { return platform::SaveNumber{0}; },
        [&](const std::string&)
        {
            asked = true;
            return LastSaveAnswer::TryAgain;
        });
    CHECK(settled.kept);
    CHECK_FALSE(asked);
    CHECK(settled.said.empty());
    CHECK(readText(folder + "/" + RUN) == NEWER);
    CHECK(settleLastSave(0, {}, {}).kept);
}

TEST_CASE("The last save's box says why in the system's words, and names no "
          "folder even where they do")
{
    CHECK(lastSaveWords("Couldn't save saves\\run.txt: Couldn't open "
                        "saves\\run.txt.new: Access is denied.\r\n") ==
          "Your last choice wasn't saved, because access is denied. Try "
          "Again writes it once more. Leave closes the game without it, and "
          "the next start carries on from the choice before it.");
    for (const char* problem :
         {"", "Couldn't save saves\\run.txt: saves\\run.txt.new",
          "Couldn't save run.txt: C:", "nothing to say"})
    {
        CAPTURE(problem);
        const std::string words = lastSaveWords(problem);
        CHECK(words.find("because the file couldn't be written.") !=
              std::string::npos);
        CHECK(words.find_first_of("\\/") == std::string::npos);
    }
}
