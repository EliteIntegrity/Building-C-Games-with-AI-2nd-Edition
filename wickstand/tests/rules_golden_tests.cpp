// Tests of the golden runs: a few records kept in tests/records, each a
// seed, its steering and its choices, whose runs must reach the
// fingerprints saved beside them on every build and computer. A record's
// file is named after what its run shows, such as walk_in_circles.txt, and
// the fingerprint its run must reach is in walk_in_circles.fingerprint, as
// 16 hexadecimal digits alone on a line. The fingerprint is the run's, as
// Run::fingerprint gives it once the record's last call has been made.
//
// The golden runs, each with the design's numbers:
// - wait_on_the_title: a chamber on the title for five seconds, never lit.
// - walk_in_circles: a caver walking round and round for a minute, a
//   circle about 350 pixels across every 16 seconds.
// - walk_along_the_wall: a caver walking east for 25 seconds, far enough
//   for the wall to stop it, then steered into the wall at a slant, so
//   that it walks along it, for 15 seconds one way and 15 on round, and at
//   last back toward the middle for 5.
// - stand_still: a caver standing still for two and a half minutes. It
//   promises nothing about a fall: it's a record of what happens, and its
//   fingerprint says what that is.
// - wander: a caver wandering for a minute and a half, from a seed too big
//   for a double to hold exactly, as JavaScript's numbers are.
// - skip_to_the_first_ring: a caver walking east for three seconds, then
//   skipping the clock ahead to 2:30 with the dev screen's skip, so that
//   the first ring and the first pair of Drip Bats come out round it at
//   once, and walking round a square for eight seconds as they close in.
// In each but the first, the record chooses a card after every turn of the
// steering, and every second for stand_still, going round the places 0, 1
// and 2, so that no offer holds a run for long. A choice with no offer
// waiting changes nothing. Each of the four that are lit and play on from
// 0:00 plays on past 0:45, when the first pair of Drip Bats comes, unless
// its caver falls first, and none of them plays as far as the first ring,
// at 2:30. Only skip_to_the_first_ring reaches it, by skipping there.
//
// A job that changes play on purpose saves each golden run's new
// fingerprint, and says so in its report. A job that changes the game's
// version also changes the version line of each record, since a record
// replays only on its own version. A job that shouldn't change play leaves
// them all alone, and their passing proves it didn't.
#include <doctest/doctest.h>

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "rules/record.h"
#include "rules/run.h"

namespace {

// How many hexadecimal digits a saved fingerprint is written in.
constexpr size_t kFingerprintDigits = 16;

// Returns the folder the golden runs are kept in: tests/records, found
// beside this file, wherever the tests are run from.
std::filesystem::path recordsFolder() {
    return std::filesystem::path(__FILE__).parent_path() / "records";
}

// Returns the whole text of a file, or nothing if it can't be read.
std::optional<std::string> textOf(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::nullopt;
    }
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

// Writes a fingerprint as a .fingerprint file holds it: 16 lowercase
// hexadecimal digits.
std::string hexOf(uint64_t fingerprint) {
    char text[24];
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(fingerprint));
    return text;
}

// Reads a fingerprint from a .fingerprint file's text: 16 hexadecimal
// digits, with nothing around them but spaces and line endings. Gives
// nothing for any other text.
std::optional<uint64_t> readFingerprint(std::string_view text) {
    const std::string_view blank = " \t\r\n";
    size_t first = text.find_first_not_of(blank);
    if (first == std::string_view::npos) {
        return std::nullopt;
    }
    text = text.substr(first, text.find_last_not_of(blank) - first + 1);
    if (text.size() != kFingerprintDigits) {
        return std::nullopt;
    }
    uint64_t fingerprint = 0;
    const char* end = text.data() + text.size();
    auto [stop, error] = std::from_chars(text.data(), end, fingerprint, 16);
    if (error != std::errc{} || stop != end) {
        return std::nullopt;
    }
    return fingerprint;
}

// Returns the files in the records' folder that end in an extension, in
// the order of their names.
std::vector<std::filesystem::path> filesEnding(std::string_view extension) {
    std::vector<std::filesystem::path> found;
    std::error_code error;
    for (const auto& entry :
         std::filesystem::directory_iterator(recordsFolder(), error)) {
        if (entry.path().extension() == extension) {
            found.push_back(entry.path());
        }
    }
    std::sort(found.begin(), found.end());
    return found;
}

} // namespace

TEST_CASE("A saved fingerprint is 16 hexadecimal digits on a line of "
          "their own") {
    CHECK(readFingerprint("00ff00ff00ff00ff\n") == 0x00ff00ff00ff00ffull);
    CHECK(readFingerprint("  FEDCBA9876543210\r\n") == 0xfedcba9876543210ull);
    CHECK(hexOf(0x00ff00ff00ff00ffull) == "00ff00ff00ff00ff");
    const char* bad[] = {"", "\n", "00ff00ff00ff00f", "00ff00ff00ff00ff0",
                         "0x00ff00ff00ff00", "00ff00ff 00ff00ff",
                         "00ff00ff00ff00fg", "-0ff00ff00ff00ff"};
    for (const char* text : bad) {
        CAPTURE(std::string(text));
        CHECK_FALSE(readFingerprint(text).has_value());
    }
}

TEST_CASE("Every golden run replays to its fingerprint") {
    const std::vector<std::filesystem::path> records = filesEnding(".txt");
    const std::string none =
        "No golden runs were found in " + recordsFolder().string();
    REQUIRE_MESSAGE(!records.empty(), none);
    for (const std::filesystem::path& path : records) {
        const std::string name = path.stem().string();
        CAPTURE(name);
        std::optional<std::string> text = textOf(path);
        REQUIRE(text.has_value());
        std::optional<Record> record = readRecord(*text);
        if (!record) {
            const std::string unread =
                path.string() + " isn't a record a run can read.";
            FAIL_CHECK(unread);
            continue;
        }
        if (record->version != kGameVersion) {
            const std::string old =
                path.string() + " is a record of version " +
                record->version + ", but the game is version " +
                kGameVersion +
                ". A job that changes the version changes each golden "
                "record's version line, and saves their new fingerprints.";
            FAIL_CHECK(old);
            continue;
        }
        std::optional<Run> run = replay(*record);
        REQUIRE(run.has_value());
        // A run made again from its record keeps the same record.
        CHECK(run->record() == *record);

        const std::string reached = hexOf(run->fingerprint());
        std::filesystem::path savedPath = path;
        savedPath.replace_extension(".fingerprint");
        std::optional<std::string> saved = textOf(savedPath);
        if (!saved) {
            const std::string unsaved =
                "No fingerprint is saved for the golden run " + name +
                ". Once every other test passes, save its fingerprint, " +
                reached + ", as the only line of " + savedPath.string();
            FAIL_CHECK(unsaved);
            continue;
        }
        std::optional<uint64_t> fingerprint = readFingerprint(*saved);
        if (!fingerprint) {
            const std::string garbled =
                savedPath.string() +
                " should hold a fingerprint as 16 hexadecimal digits, and "
                "nothing else.";
            FAIL_CHECK(garbled);
            continue;
        }
        if (hexOf(*fingerprint) != reached) {
            const std::string parted =
                "The golden run " + name + " replays to " + reached +
                ", but " + savedPath.string() + " holds " +
                hexOf(*fingerprint) +
                ". If this job changed play on purpose, save the new "
                "fingerprint there, and say so in the report. If it "
                "shouldn't have changed play, it has.";
            FAIL_CHECK(parted);
        }
    }
}

TEST_CASE("Every saved fingerprint belongs to a golden run's record") {
    for (const std::filesystem::path& path : filesEnding(".fingerprint")) {
        std::filesystem::path record = path;
        record.replace_extension(".txt");
        CAPTURE(path.string());
        CHECK(std::filesystem::exists(record));
    }
}
