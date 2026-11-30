// The crash log, from Chapter 30: what an error the game didn't expect
// leaves in the saves folder, and what the next start says of it, as
// docs/SHIP.md says. A shared header.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for a seed and data
#include <string>    // std::string, for the log and what it names

namespace platform
{

// From Chapter 30: the name of the crash log an error the game didn't
// expect writes in the saves folder, and the name the next start gives it,
// once it has said where it is, as docs/SHIP.md says
constexpr const char* CRASH_LOG = "crash.txt";
constexpr const char* LAST_CRASH = "last-crash.txt";

// From Chapter 30: what the game has told the platform of what it's
// playing, for a crash log: the game's version, game::VERSION; the data's
// fingerprint; the seed of the run or practice fight in play; and its
// record so far, as the game saves it, a run's as run.txt holds it or a
// practice fight's as its save does, or "" with none in play
struct CrashNotes
{
    std::string version;
    std::uint64_t fingerprint = 0;
    std::uint32_t seed = 0;
    std::string record;
};

// From Chapter 30: the crash log's text, for an error the game didn't
// expect, which says this, made from these notes, a line each:
//
//     crash
//     version 1.0.0
//     data d8bfc859b594fc32
//     seed 22
//     error <what the error says>
//     record
//     <the record so far, every line of it, as the notes have it>
//
// with the data's fingerprint as 16 hexadecimal digits in lower case, as a
// record's data line has it. It says nothing about the player or the
// computer: in what the error says, the program's folder, as
// SDL_GetBasePath() gives it, is taken out wherever it's named, with
// either separator, so a file in it is named from there, as saves\run.txt;
// any other path, a word that starts with a drive's letter and a colon, or
// with a slash or a backslash, is written as <a path>; and the user's
// name, ignoring case, is written as <user>. An error that says nothing is
// written as "error unknown", and one of more than a line on one
std::string crashLogText(const CrashNotes& notes, const std::string& error,
                         const std::string& programFolder,
                         const std::string& userName);

// From Chapter 30: keeps these notes for a crash log, in place of any the
// game told it before. The game tells it as it starts, and again whenever
// what's in play changes: after every choice, and as a run or a practice
// fight starts or ends. Telling it never waits
void noteForCrash(const CrashNotes& notes);

// From Chapter 30: from now on, an error the game didn't expect, an
// exception nothing caught or a fault such as reading memory that isn't
// there, writes the crash log, as crashLogText() makes it from the last
// notes, into CRASH_LOG in the saves folder, and the game then closes, as
// docs/SHIP.md says. A crash deep inside a driver, or one that leaves too
// little working to write a file, may leave nothing. In a browser, a crash
// stops the page, as the browser's own tools show, and leaves no log
void watchForCrashes();

// From Chapter 30: what the next start says of the last crash's log, if it
// left one: CRASH_LOG in the saves folder is renamed LAST_CRASH, replacing
// any before it, and this says where it is, from the saves folder, as in
// "The game stopped at an error last time. Its crash log is
// saves\last-crash.txt, which runner crash replays.", with the separator
// the saves folder's path has; and with no crash log, or in a browser, it
// renames nothing and says nothing, ""
std::string crashLeft();

}
