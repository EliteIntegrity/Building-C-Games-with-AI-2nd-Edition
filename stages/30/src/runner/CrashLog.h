// The runner's crash command, from Chapter 30: a crash log the game left
// read back, as docs/SHIP.md says, for its record so far to be replayed.
#pragma once
#include <cstddef>   // std::size_t, for how many choices a record holds
#include <optional>  // std::optional, for a file that isn't a crash log
#include <string>    // std::string, for the log and what it says

namespace runner
{

// From Chapter 30: what a crash log says, as the platform's crashLogText()
// writes it: the game's version, the seed, what the error said, on its one
// line, and the record so far, every line of it, a run's as run.txt holds
// it or a practice fight's as its save does, or "" with none in play; and
// from Part 6's review, the data's fingerprint, as its data line has it
struct CrashLog
{
    std::string version;
    std::string seed;
    std::string error;
    std::string record;
    std::string data;   // from Part 6's review: 16 hexadecimal digits
};

// From Part 6's review: what's wrong with this crash log, whose record
// must be of the seed and the data its seed and data lines name, as the
// game writes one: "" if its record is, or has none, or what's wrong, on a
// line of its own, as when it joins one run's lines to another's record.
// A record that can't be read says nothing here, as replaying it says why
std::string crashLogMismatch(const CrashLog& log);

// From Part 6's review: how many choices this record so far holds, a run's
// or a practice fight's, or 0 for one that can't be read
std::size_t crashChoices(const std::string& record);

// From Chapter 30: what this text says, if it's a crash log, whose first
// line is "crash", with its version, data, seed and error lines, and then
// "record" and the record so far; or nothing if it isn't one. A line that
// ends with "\r\n", as a copy made on Windows may have, is read as one
// that ends with "\n"
std::optional<CrashLog> crashLogFrom(const std::string& text);

// From Chapter 30: whether this record so far is a run's, whose first line
// is "run", rather than a practice fight's
bool isRunRecord(const std::string& record);

}
