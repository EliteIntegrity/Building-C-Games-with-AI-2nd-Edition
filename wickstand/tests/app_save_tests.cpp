// Tests of the app's save files: a missing save starts the game afresh, one
// of this version or an older one is read, one of a newer version or a
// damaged one is set aside beside it, and the game starts whatever the file
// holds. Each test keeps its save in a folder of its own under the temp
// folder, never in the player's, and clears it away. Setting a save aside
// is logged, so these tests print such messages on purpose.
#include <doctest/doctest.h>

#include <filesystem>
#include <string>

#include "app/files.h"
#include "app_save_folder.h"
#include "rules/record.h"

namespace {

// Returns a save with something in each of its lines.
Save someSave() {
    Save save;
    save.bestSeconds = 431;
    save.runsWon = 2;
    save.soundOff = true;
    return save;
}

} // namespace

TEST_CASE("With no save yet, the game starts afresh, and the save it "
          "writes reads back") {
    SaveFolder folder("fresh");
    StartingSave start = loadSave(folder.name());
    CHECK(start.save == Save{});
    CHECK(start.writable);
    CHECK_FALSE(folder.holds(kSaveFile));

    const KeptSave kept = storeSave(folder.name(), start.save, someSave());
    REQUIRE(kept.written);
    CHECK(kept.save == someSave());
    CHECK(folder.read(kSaveFile) == writeSave(someSave()));
    // The file it's written by way of is gone once it takes its place.
    CHECK_FALSE(folder.holds(std::string(kSaveFile) + ".new"));
    start = loadSave(folder.name());
    CHECK(start.save == someSave());
    CHECK(start.writable);

    // Writing it again replaces it, with the sound turned on.
    Save on = someSave();
    on.soundOff = false;
    REQUIRE(storeSave(folder.name(), someSave(), on).written);
    CHECK(loadSave(folder.name()).save == on);
}

TEST_CASE("A save from an older version is read for what it can keep, and "
          "left in place") {
    SaveFolder folder("older");
    const std::string text =
        "wickstand save\nversion 0.3.0\nbest 95\nwon 1\ndeaths 12\n";
    folder.write(kSaveFile, text);
    StartingSave start = loadSave(folder.name());
    CHECK(start.save.bestSeconds == 95);
    CHECK(start.save.runsWon == 1);
    CHECK_FALSE(start.save.soundOff);
    CHECK(start.writable);
    CHECK(folder.read(kSaveFile) == text);
}

TEST_CASE("A save from a newer version is set aside, and the game starts "
          "afresh") {
    SaveFolder folder("newer");
    const std::string text =
        "wickstand save\nversion 9.0.0\nbest 600\nwon 40\nsound off\n";
    folder.write(kSaveFile, text);
    StartingSave start = loadSave(folder.name());
    CHECK(start.save == Save{});
    CHECK(start.writable);
    CHECK_FALSE(folder.holds(kSaveFile));
    CHECK(folder.read("save-newer.txt") == text);

    // The save written next leaves the newer one as it was.
    REQUIRE(storeSave(folder.name(), start.save, someSave()).written);
    CHECK(folder.read("save-newer.txt") == text);
    CHECK(loadSave(folder.name()).save == someSave());
}

TEST_CASE("A damaged save is set aside, never over one set aside before") {
    SaveFolder folder("damaged");
    const std::string text = "wickstand save\nversion " +
                             std::string(kGameVersion) + "\nbest lots\n";
    folder.write(kSaveFile, text);
    StartingSave start = loadSave(folder.name());
    CHECK(start.save == Save{});
    CHECK(start.writable);
    CHECK_FALSE(folder.holds(kSaveFile));
    CHECK(folder.read("save-damaged.txt") == text);

    // A second is set aside under a name of its own.
    folder.write(kSaveFile, "half a sa");
    CHECK(loadSave(folder.name()).save == Save{});
    CHECK(folder.read("save-damaged.txt") == text);
    CHECK(folder.read("save-damaged-2.txt") == "half a sa");

    // So is an empty one.
    folder.write(kSaveFile, "");
    CHECK(loadSave(folder.name()).writable);
    CHECK(folder.holds("save-damaged-3.txt"));
}

TEST_CASE("A save that can't be read is left alone, and never written "
          "over") {
    // A folder where the save's file should be can't be read as one.
    SaveFolder folder("unreadable");
    std::filesystem::create_directory(folder.file(kSaveFile));
    StartingSave start = loadSave(folder.name());
    CHECK(start.save == Save{});
    CHECK_FALSE(start.writable);
    CHECK(std::filesystem::is_directory(folder.file(kSaveFile)));
    CHECK_FALSE(folder.holds("save-damaged.txt"));

    // With no folder for the save, there's nothing to read or write.
    start = loadSave("");
    CHECK(start.save == Save{});
    CHECK_FALSE(start.writable);
    CHECK_FALSE(storeSave("", Save{}, someSave()).written);
}
