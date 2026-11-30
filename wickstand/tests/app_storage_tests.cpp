// Tests of how the save's folder is kept where files don't last, as in a
// browser: packed as text that a browser's storage can hold, unpacked
// again into an empty folder as the game starts, and brought back from a
// store to hold just what it keeps. The browser's storage itself can be
// reached only in a browser, so here the tests try the packing, a store
// in memory, and that with no store, as on Windows, keeping and bringing
// back the folder change nothing. Each test keeps its files in a folder of
// its own under the temp folder.
#include <doctest/doctest.h>

#include <filesystem>
#include <string>

#include "app/files.h"
#include "app/storage.h"
#include "app_memory_store.h"
#include "app_save_folder.h"

namespace {

// A damaged save's bytes, which can be anything at all.
const std::string kOddBytes = std::string("half\0a sa", 9) + "\xff\xfe\n";

// Says whether text holds only what any storage of text keeps unchanged:
// letters, digits, spaces and line ends.
bool plainText(const std::string& text) {
    for (char c : text) {
        const bool plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                           (c >= '0' && c <= '9') || c == ' ' || c == '\n';
        if (!plain) {
            return false;
        }
    }
    return true;
}

// Returns how many files a folder holds.
int filesIn(const SaveFolder& folder) {
    int count = 0;
    for (const auto& entry :
         std::filesystem::directory_iterator(folder.file(""))) {
        count += entry.is_regular_file() ? 1 : 0;
    }
    return count;
}

} // namespace

TEST_CASE("A folder packed as plain text comes back whole in an empty "
          "folder, odd bytes and all") {
    SaveFolder kept("packed");
    kept.write(kSaveFile, "wickstand save\nversion 0.4.0\n");
    kept.write("save-damaged.txt", kOddBytes);
    kept.write("save-newer.txt", "");
    const std::string packed = packFolder(kept.name());
    CHECK(plainText(packed));

    SaveFolder fresh("unpacked");
    REQUIRE(unpackFolder(fresh.name(), packed));
    CHECK(filesIn(fresh) == 3);
    CHECK(fresh.read(kSaveFile) == "wickstand save\nversion 0.4.0\n");
    CHECK(fresh.read("save-damaged.txt") == kOddBytes);
    CHECK(fresh.holds("save-newer.txt"));
    CHECK(fresh.read("save-newer.txt").empty());
    // Packed again, it's the same text.
    CHECK(packFolder(fresh.name()) == packed);
}

TEST_CASE("An empty folder packs to a pack of nothing, which brings back "
          "nothing") {
    SaveFolder empty("empty");
    const std::string packed = packFolder(empty.name());
    CHECK_FALSE(packed.empty());
    SaveFolder fresh("nothing");
    CHECK(unpackFolder(fresh.name(), packed));
    CHECK(filesIn(fresh) == 0);
}

TEST_CASE("Text that isn't a whole pack brings back nothing, nor does one "
          "naming a file outside its folder") {
    SaveFolder kept("whole");
    kept.write(kSaveFile, "wickstand save\n");
    const std::string packed = packFolder(kept.name());
    // Cut short, with a letter that isn't a digit, or with any odd count
    // of digits.
    const std::string broken[] = {
        "", "junk", packed.substr(0, packed.size() - 3),
        packed.substr(0, packed.size() - 1) + "g\n", packed + "7\n"};
    for (const std::string& text : broken) {
        CAPTURE(text);
        SaveFolder fresh("broken");
        CHECK_FALSE(unpackFolder(fresh.name(), text));
        CHECK(filesIn(fresh) == 0);
    }
    // "../save.txt", "a/b" and "." as names, in hexadecimal, after the
    // pack's first line.
    const std::string heading = packed.substr(0, packed.find('\n') + 1);
    for (const char* name : {"2e2e2f736176652e747874", "612f62", "2e"}) {
        CAPTURE(std::string(name));
        SaveFolder fresh("outside");
        CHECK_FALSE(unpackFolder(fresh.name(),
                                 heading + name + " 7361766521\n"));
        CHECK(filesIn(fresh) == 0);
    }
    // A name given twice, which no pack holds, with another file before.
    const std::string line = packed.substr(heading.size());
    SaveFolder twice("twice");
    CHECK_FALSE(unpackFolder(twice.name(),
                             heading + "61 62\n" + line + line));
    CHECK(filesIn(twice) == 0);
}

TEST_CASE("Brought back from a store, the folder holds just what it keeps, "
          "and what can't be read is left as it is") {
    SaveFolder kept("kept");
    kept.write(kSaveFile, "wickstand save\n");
    kept.write("save-newer.txt", "newer");
    MemoryStore store;
    keepFolder(kept.name(), &store);
    REQUIRE(store.item.has_value());
    // A folder that also holds a file the store doesn't, as when another
    // tab has set the save aside since, loses it, and gains the rest.
    SaveFolder tab("tab");
    tab.write("save-damaged.txt", "gone since");
    CHECK(bringBackFolder(tab.name(), &store));
    CHECK(filesIn(tab) == 2);
    CHECK_FALSE(tab.holds("save-damaged.txt"));
    CHECK(tab.read("save-newer.txt") == "newer");
    // Nothing kept yet, or a store that can't be reached, changes nothing.
    MemoryStore empty;
    CHECK(bringBackFolder(tab.name(), &empty));
    empty.reachable = false;
    CHECK(bringBackFolder(tab.name(), &empty));
    CHECK(filesIn(tab) == 2);
    // What can't be read is left as it is, and so is the folder.
    store.item = *store.item + std::string("\0junk", 5);
    const std::string unread = *store.item;
    CHECK_FALSE(bringBackFolder(tab.name(), &store));
    CHECK(store.item == unread);
    CHECK(filesIn(tab) == 2);
}

TEST_CASE("With no store, as on Windows, where files last by themselves, "
          "keeping the folder and bringing it back change nothing") {
    SaveFolder folder("lasting");
    folder.write(kSaveFile, "wickstand save\n");
    CHECK(bringBackFolder(folder.name(), nullptr));
    keepFolder(folder.name(), nullptr);
    CHECK(filesIn(folder) == 1);
    CHECK(folder.read(kSaveFile) == "wickstand save\n");
}
