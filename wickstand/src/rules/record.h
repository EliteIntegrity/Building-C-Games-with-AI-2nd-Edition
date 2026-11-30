// A run's record: the game's version, the seed and every call made on the
// run, in order, which is all it takes to make the same run again.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The game's version, which every record names, since a record replays
// exactly only on builds of the same version.
inline constexpr char kGameVersion[] = "0.6.0";

// The kinds of call made on a run. The last three are the dev screen's,
// for finding a bug rather than for play.
enum class CallKind : uint8_t {
    Light,   // lighting the lamp
    Step,    // a fixed step, with the caver steered
    Choose,  // choosing a card from an offer
    Health,  // setting the caver's health
    Give,    // giving the caver a level of an upgrade
    Skip,    // skipping the clock ahead to a time
};

// One call made on a run, or a row of identical steps. In a record's text,
// a choice is a line such as "choose 2", with the place it was given, and
// each of the dev screen's calls is its word and the number it was given,
// as in "health 10", "give 8" and "skip 150".
struct Call {
    CallKind kind = CallKind::Step;
    int8_t x = 0;       // a step's steering across, from -100 to 100
    int8_t y = 0;       // a step's steering down, from -100 to 100
    int32_t count = 1;  // how many identical steps are in the row
    int32_t place = 0;  // a choice's place, as choose was given it
    int32_t value = 0;  // a dev screen's call's whole number, as it was
                        // given: the health to set, the upgrade to give by
                        // its place in Upgrade, or the time to skip to, in
                        // seconds

    // Says whether two calls are the same.
    bool operator==(const Call&) const = default;
};

// Everything it takes to make a run again.
struct Record {
    std::string version = kGameVersion;
    uint64_t seed = 0;
    std::vector<Call> calls;

    // Says whether two records hold the same version, seed and calls.
    bool operator==(const Record&) const = default;
};

// Writes a record as lines of text, to keep or to send.
std::string writeRecord(const Record& record);

// Reads a record back from text, or gives nothing if the text isn't one.
std::optional<Record> readRecord(std::string_view text);
