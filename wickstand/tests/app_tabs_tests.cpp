// Tests of two sessions of the game sharing one store, as two tabs of it in
// a browser share its local storage, each with a folder of its own, under
// the temp folder, standing for its folder in memory. Neither loses the
// other's progress: each write applies its own session's changes to the
// latest save either has written, keeps every save set aside, and stops at
// a save, or a pack of the folder, this version can't read, leaving it as
// it is. These tests print messages that begin "The save at", or say what
// the browser keeps couldn't be read, on purpose.
#include <doctest/doctest.h>

#include <string>

#include "app/files.h"
#include "app/storage.h"
#include "app_memory_store.h"
#include "app_save_folder.h"

namespace {

// A save from a newer version of the game than this one, which this one
// can't read.
const std::string kNewer =
    "wickstand save\nversion 9.0.0\nbest 600\nwon 40\nsound off\n";

// Returns a save of a best time and runs won, with the sound as given.
Save saveOf(int32_t best, int32_t won, bool soundOff = false) {
    Save save;
    save.bestSeconds = best;
    save.runsWon = won;
    save.soundOff = soundOff;
    return save;
}

// One session of the game, as a tab is: its folder, whether it may write,
// the save it last read or wrote, and the save as it stands now, which
// its runs and presses change, kept as the app keeps them.
struct Session {
    // Starts a session by loading the save from a store, into a folder of
    // its own, as a tab does as it opens.
    Session(const std::string& name, MemoryStore& shared)
        : folder(name), store(shared) {
        const StartingSave start = loadSave(folder.name(), &store);
        writable = start.writable;
        seen = start.save;
        now = start.save;
    }

    // Writes the save as the app does once it has changed, and returns
    // whether it was written. The session then has the best and the runs
    // won that were written, and its own sound.
    bool write() {
        if (!writable) {
            return false;
        }
        const KeptSave kept = storeSave(folder.name(), seen, now, &store);
        writable = !kept.stopped;
        if (kept.written) {
            seen = kept.save;
            seen.soundOff = now.soundOff;
            now = seen;
        }
        return kept.written;
    }

    SaveFolder folder;   // the session's folder, standing for its memory
    MemoryStore& store;  // the store it shares with the others
    bool writable = false;  // whether it may write the save
    Save seen;              // the save as it last read or wrote it
    Save now;               // the save as it stands in the session
};

// Returns the save that a session started now, as a tab opened now, would
// read from a store.
Save latest(MemoryStore& store) {
    SaveFolder fresh("latest");
    return loadSave(fresh.name(), &store).save;
}

// Returns the text of a file in the folder a store keeps, or "" if it
// keeps no such file.
std::string keptFile(const MemoryStore& store, const std::string& name) {
    SaveFolder unpacked("kept");
    unpackFolder(unpacked.name(), store.item.value_or(""));
    return unpacked.read(name);
}

// Writes a newer version's save into a store, as a tab of a newer version
// of the game would.
void newerWrites(MemoryStore& store) {
    SaveFolder newer("newer");
    newer.write(kSaveFile, kNewer);
    keepFolder(newer.name(), &store);
}

} // namespace

TEST_CASE("A stale tab's M, after another tab saved a new best and a win, "
          "keeps them both, and the sound as each last set it") {
    MemoryStore store;
    Session first("first", store);
    first.now = saveOf(100, 1);
    REQUIRE(first.write());
    Session second("second", store);
    REQUIRE(second.now == saveOf(100, 1));
    // The second tab sets a new best with a win.
    second.now = saveOf(240, 2);
    REQUIRE(second.write());
    // The first, which still has the old save, turns the sound off.
    first.now.soundOff = true;
    REQUIRE(first.write());
    CHECK(latest(store) == saveOf(240, 2, true));
    CHECK(first.now == saveOf(240, 2, true));
    // The second, whose sound is still on, wins again. Its win counts,
    // and the sound stays as the first tab set it, since this one didn't.
    second.now.runsWon = 3;
    REQUIRE(second.write());
    CHECK(latest(store) == saveOf(240, 3, true));
    CHECK(second.now == saveOf(240, 3, false));
    // Then it turns the sound off and on again, and its last change is
    // the one kept.
    second.now.soundOff = true;
    REQUIRE(second.write());
    second.now.soundOff = false;
    REQUIRE(second.write());
    CHECK(latest(store) == saveOf(240, 3, false));
}

TEST_CASE("Runs won in two tabs all count, and the best is the higher") {
    MemoryStore store;
    Session first("first", store);
    Session second("second", store);
    first.now = saveOf(600, 1);
    REQUIRE(first.write());
    second.now = saveOf(200, 1);
    REQUIRE(second.write());
    CHECK(latest(store) == saveOf(600, 2));
    first.now.runsWon += 1;
    REQUIRE(first.write());
    CHECK(latest(store) == saveOf(600, 3));
}

TEST_CASE("A tab's write after another tab set a save aside keeps what "
          "was set aside") {
    MemoryStore store;
    Session older("older", store);
    older.now = saveOf(100, 2);
    REQUIRE(older.write());
    // A newer version's tab writes its save, which a tab of this version,
    // opened next, sets aside, starting afresh.
    newerWrites(store);
    Session fresh("fresh", store);
    CHECK(fresh.writable);
    CHECK(fresh.now == Save{});
    REQUIRE(keptFile(store, "save-newer.txt") == kNewer);
    // The tab opened first turns the sound off, onto the fresh save, and
    // the save set aside is still kept.
    older.now.soundOff = true;
    REQUIRE(older.write());
    CHECK(keptFile(store, "save-newer.txt") == kNewer);
    CHECK(latest(store) == saveOf(100, 0, true));
}

TEST_CASE("A tab stops writing at a save this version can't read, and "
          "leaves it as it is") {
    MemoryStore store;
    Session tab("tab", store);
    tab.now = saveOf(50, 1);
    REQUIRE(tab.write());
    newerWrites(store);
    const std::string kept = store.item.value_or("");
    tab.now.soundOff = true;
    CHECK_FALSE(tab.write());
    CHECK_FALSE(tab.writable);
    CHECK(store.item == kept);
    CHECK(keptFile(store, kSaveFile) == kNewer);
}

TEST_CASE("A stored pack this version can't read is left as it is, whether "
          "a tab opens on it or finds it as it writes") {
    MemoryStore store;
    Session tab("tab", store);
    tab.now = saveOf(50, 1);
    REQUIRE(tab.write());
    const std::string pack = store.item.value_or("");
    const std::string heading = pack.substr(0, pack.find('\n') + 1);
    const std::string line = pack.substr(heading.size());
    // A whole pack followed by a 0 and more, one naming a file twice, and
    // one of a later form of pack than this version reads.
    const std::string unread[] = {pack + std::string("\0junk", 5),
                                  heading + line + line,
                                  "wickstand folder 2\n" + line};
    for (const std::string& text : unread) {
        CAPTURE(text);
        store.item = text;
        Session opened("opened", store);
        CHECK_FALSE(opened.writable);
        tab.now.runsWon += 1;
        CHECK_FALSE(tab.write());
        CHECK(store.item == text);
        tab.writable = true;
    }
}
