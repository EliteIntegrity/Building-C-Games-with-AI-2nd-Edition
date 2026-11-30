// The helpers for Chapter 30's tests, of making Wickdown ready to ship, as
// docs/SHIP.md says.
#pragma once
#include <cstdint>   // std::uint32_t, for a run's seed
#include <memory>    // std::unique_ptr, for a run played to its end
#include <string>    // std::string, for files, words and what's said
#include <vector>    // std::vector, for the log and the cues
#include "rules/Fight.h"
#include "rules/Run.h"
#include "screen/Pace.h"
#include "screen/run/Expeditions.h"
#include "sound/Cues.h"

// Chapter 30's tests use the real data, whose catalog names everything as
// the game does; the run's screens on the recording canvas, as Chapter
// 28's tests draw them; the card table at both paces; the platform's saves
// in folders of their own, in the build folder; and the runner this build
// made, as Chapter 26's tests run it

// The run from this seed the game starts, with the real data, played by
// the bot to its end, as a batch plays one, and replayed into a run of its
// own, so a test can read it as it ended
std::unique_ptr<rules::Run> finishedRun(std::uint32_t seed);

// A made-up expedition, with this seed, a deck of these cards and these
// finds' ids, none broken, lost on this level, played with game::VERSION
screen::run::Expedition madeUp(std::uint32_t seed, int level,
                               const std::vector<std::string>& deck,
                               const std::vector<std::string>& finds);

// How long the card table takes, in milliseconds, to play out the events
// of playing Pick Swing at the Pale Crawler on a fight's first turn, at
// this pace, moving on 10 ms at a time, and the cues it played as it did,
// in order, and whether what it showed at the end differed from the View
struct PlayedOut
{
    long long time = 0;
    std::vector<sound::Cue> cues;
    bool differed = false;
};
PlayedOut playedOutAt(screen::Pace pace);

// A folder of its own in the build folder, empty, for a test's saves
std::string emptyFolder(const std::string& name);

// The text of the file at this path, or "" if there's none
std::string fileTextAt(const std::string& path);

// Whether there's a file at this path
bool there(const std::string& path);

// The runner this build made, run with these words after it, what it said
// written to this file, as Chapter 26's tests run it: its exit code, as 0
// or not, and what it said, each line ending with "\n" alone
struct RunnerSaid
{
    bool passed = false;
    std::string said;
};
RunnerSaid runnerSaying(const std::string& words, const std::string& saidFile);

// The first lines of a golden record, as many as this, with a line break
// after each, so a test has a run's record so far
std::string recordSoFar(const std::string& record, int lines);
