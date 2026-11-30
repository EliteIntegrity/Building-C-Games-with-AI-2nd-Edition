// The helpers for Chapter 27's tests of the balance runs, as
// docs/BALANCE.md says: the runner's commands, run as a person runs them,
// the numbers of a batch counted again in the test, and batches put
// together from chosen runs.
#pragma once
#include <cstdint>   // std::uint64_t, for a fingerprint
#include <string>    // std::string, for paths, words and texts
#include <vector>    // std::vector, for runs' lines
#include "content/Load.h"
#include "Chapter25Helpers.h"

// The helpers for Chapter 27's tests. The runner is the one this build
// made, which RUNNER_PROGRAM names, run through the system's command line,
// in folders made with freshFolder(), from Chapter25Helpers.h, in the build
// folder. A batch's numbers are counted again here, from its files, by
// replaying each run's record in the run's front, as "The Numbers" in
// docs/BALANCE.md says, so the test can hold numbers.txt to them

// As docs/BALANCE.md says: a batch played with --stall holds back its
// attacks while the hero is hurt, as far as this turn of each fight
constexpr int STALL_TURNS = 30;

// The runner with these words, such as "numbers <folder>", run as a person
// runs it, with what it said written to saidFile, and what it did
Checked runRunner(const std::string& words, const std::string& saidFile);

// This text in quotes, for a command line
std::string quotedWord(const std::string& text);

// One line of a batch's runs.txt, read: its seed, end, level and hash
struct RunLine
{
    std::uint64_t seed = 0;
    std::string end;     // won, lost, stuck or endless
    int level = 0;
    std::string hash;    // 16 hexadecimal digits, in lower case
};

// The lines of this runs.txt's text, which must each be as docs/BOT.md
// gives them, or the test fails
std::vector<RunLine> runLinesOf(const std::string& text);

// A runs.txt's text, from these lines
std::string runsText(const std::vector<RunLine>& lines);

// numbers.txt as docs/BALANCE.md says runner numbers writes it for the batch
// in this folder, played with this data, counted here from the batch's
// files: its summary.txt, its runs.txt and each run's record, replayed in
// the run's front, choice by choice. The data must have no problems, and
// every record must replay to its line's hash, or the test fails
std::string countedNumbers(const std::string& folder,
                           const content::Content& data);

// A batch in a folder of this name, made with freshFolder(), put together
// from these runs' lines and records, copied from the batch in the folder
// from, with a summary.txt that counts them as docs/BOT.md says, for seeds
// that needn't follow each other, its seeds line naming the first and the
// last. Its path
std::string batchOf(const std::string& name, const std::string& from,
                    const std::vector<RunLine>& runs);

// A copy of the real data in a folder of this name, made with
// freshFolder(), whose tuning.json gives these starting finds, as a
// list of their ids. Its path, "data" in the folder
std::string dataStartingWith(const std::string& name,
                             const std::vector<std::string>& finds);

// The value of a line of numbers.txt that starts with these words, and a
// space, such as "target wins", or "" if it has none
std::string numbersLine(const std::string& numbers,
                        const std::string& words);
