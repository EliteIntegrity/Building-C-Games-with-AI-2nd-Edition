// A crash log's text: what the game writes in the saves folder when an
// error it didn't expect ends it, with the game's version, the run's seed,
// what the game was doing, what went wrong, in a phrase of the game's own,
// and the run's record to its last finished call, and how the replay tool
// reads that record back. It names nothing about the player or the
// computer: never an error's own words, no place and no user's name.
//
// A crash log looks like this, its record last, as a record's own text,
// and then a line that says it's whole:
//
//     wickstand crash
//     version 0.6.0
//     seed 1234567
//     steps 18001
//     calls 240
//     during a frame
//     error an unexpected error
//
//     The run's record, to its last finished call, which the replay tool
//     replays as it does any record, as in: replay crash-1.txt
//
//     wickstand record
//     version 0.6.0
//     ...
//     the crash log is whole
//
// Its text is made ready while the game is well, by a ReadyLog, after
// every call on the run that finishes, so that an error, or a fault that
// ends the game, only has to write it out, in pieces, with nothing
// allocated, locked or logged.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "rules/record.h"

// The first line of every crash log, so that it's told from a record.
inline constexpr char kCrashHeading[] = "wickstand crash";

// The last line of every crash log that was written whole, which the
// replay tool needs before it replays one, so that a log cut short is
// never replayed in part.
inline constexpr char kCrashWhole[] = "the crash log is whole";

// What went wrong, as a crash log says it: always one of the game's own
// phrases, never an error's own words, which may name a place of the
// player's. The game raises no error of its own, so any error it catches
// is an unexpected one; a fault adds its code and where it came, as a
// number; and std::terminate is named as such.
inline constexpr char kUnexpectedError[] = "an unexpected error";
inline constexpr char kFaultError[] = "a fault";
inline constexpr char kTerminateError[] =
    "std::terminate, as for a throw that no code could catch";

// A piece of a crash log's text, to be written out as it is.
struct LogPiece {
    const char* text = nullptr;
    size_t size = 0;
};

// The most pieces a crash log is written out in.
inline constexpr size_t kLogPieces = 12;

// A crash log made ready while the game is well, for the run's record as it
// stood after its last finished call, so that an error only has to write it
// out. A fault on another thread may write it out while the game's own
// thread follows the run, so it keeps two copies of what changes with each
// call, and hands out the one last made whole; once handed out, it's never
// changed again. The record's text up to its last call is kept once, and
// only added to, while each copy holds the lines that change with a step.
class ReadyLog {
public:
    // Starts with no run to follow, and nothing to write out.
    ReadyLog();

    // Can't be copied, since a fault may be writing out what it holds.
    ReadyLog(const ReadyLog&) = delete;
    // Can't be copied, since a fault may be writing out what it holds.
    ReadyLog& operator=(const ReadyLog&) = delete;
    ~ReadyLog();

    // Makes the log ready for a run's record as it stands after a call on
    // it has finished, or for a new run's: on the game's own thread, while
    // the game is well. Once the log has been handed out, it does nothing.
    void follow(const Record& record);

    // Hands out the log, in the pieces to write out in order, for an error
    // during what the game was doing, such as "a frame", which went wrong
    // as error says, with detail after it, such as a fault's code, each
    // one of the game's own phrases. Returns how many pieces it filled, or
    // 0 if it has followed no run. It allocates, locks and logs nothing, so
    // a fault may call it, from any thread, and after it the log never
    // changes. It's for one error alone: the first to call it.
    size_t handOut(const char* during, const char* error, const char* detail,
                   LogPiece (&pieces)[kLogPieces]) noexcept;

private:
    // The lines that change with each call, in one of the two copies.
    struct Copy {
        char head[96] = {};     // the heading, the version and the seed
        size_t headSize = 0;
        char counts[64] = {};   // the steps and calls the record holds
        size_t countsSize = 0;
        const char* body = nullptr;  // the record's text to its last call
        size_t bodySize = 0;
        char last[64] = {};     // the line of the record's last call
        size_t lastSize = 0;
    };

    // Begins a new run's text, in a new buffer of its own.
    void begin(const Record& record);

    // Adds text to the end of the record's text, in a bigger buffer if
    // need be, leaving the one a handed-out copy may read as it was.
    void add(std::string_view text);

    Copy copies_[2];
    std::atomic<int> shown_{-1};       // the copy last made whole, or -1
    std::atomic<bool> handedOut_{false};
    std::unique_ptr<char[]> body_;     // the record's text to its last call
    size_t bodySize_ = 0;
    size_t bodyRoom_ = 0;
    std::unique_ptr<char[]> retired_;  // a buffer a copy may still read
    bool begun_ = false;
    uint64_t seed_ = 0;
    size_t known_ = 0;          // the calls whose lines the body holds
    Call lastKnown_;            // the last of those calls
    int64_t knownSteps_ = 0;    // the steps those calls hold
};

// Writes a crash log for an error during what the game was doing, from a
// run's record, as a ReadyLog hands it out: the game's version, the seed,
// the steps and calls its record holds, what the game was doing, what
// went wrong, the record, and the line that says the log is whole.
std::string writeCrashLog(const Record& record, const char* during,
                          const char* error, const char* detail = "");

// Says whether a crash log's text is whole: whether it ends with the line
// kCrashWhole, after its record, as only a log written out in full does.
bool crashLogWhole(std::string_view text);

// Returns the record a crash log holds, read from its line "wickstand
// record" on, or nothing if the text isn't a crash log, isn't whole, its
// record isn't whole, or its seed, steps and calls aren't the record's.
std::optional<Record> recordInCrashLog(std::string_view text);
