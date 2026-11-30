// The names of the run's save and the settings' file in the saves folder,
// and whether a run is over. From Chapter 30, what the game tells the
// platform for a crash log, too.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for seeds and data
#include <string>    // std::string, for a record so far
#include "platform/Saves.h"
#include "rules/Fight.h"
#include "rules/Run.h"
#include "rules/StarterFight.h"

namespace game
{

// From Chapter 16: the name of the file in the saves folder that the run
// is saved in after every choice, which the title carries on from
constexpr const char* RUN_SAVE = "run.txt";

// From Chapter 20: the name of the file in the saves folder that the two
// volumes are kept in, between runs, from Chapter 28 with the Field Journal
// after them, and from Chapter 30 the settings whole, as
// screen::run::settingsText() writes them
constexpr const char* SETTINGS_SAVE = "settings.txt";

// From Chapter 30: the name of the file in the saves folder that the
// expedition log is kept in, the newest 50 finished expeditions, as
// screen::run::expeditionsText() writes them, as docs/PLATFORM.md says
constexpr const char* EXPEDITIONS_SAVE = "expeditions.txt";

// From Chapter 23: these two are the saves a browser keeps, as the
// platform keeps them, and as docs/PLATFORM.md says, and from Chapter 30
// the expedition log too
static_assert(platform::keeps(RUN_SAVE, true) &&
              platform::keeps(SETTINGS_SAVE, true) &&
              platform::keeps(EXPEDITIONS_SAVE, true));

// From Chapter 23: what the dev screen's Save says in a browser, which
// keeps no records, rather than saving one, as docs/PLATFORM.md says
constexpr const char* NO_RECORDS =
    "A browser keeps no records, so nothing is saved";

// Whether the run is won or lost, as its View says
bool isOver(const rules::Run& run);

// From Chapter 30: tells the platform what's in play, for a crash log, as
// docs/SHIP.md says: the game's version, game::VERSION, the data's
// fingerprint, and the seed and the record so far of the run or practice
// fight in play, a run's as run.txt holds it or a practice fight's as
// fightRecord() writes it; or with none in play, seed 0 and ""
void noteForCrash(std::uint64_t fingerprint, std::uint32_t seed = 0,
                  const std::string& record = "");

// From Chapter 30: asks for this text to be saved in the saves folder, as
// platform::saveSoon() does, and follows it, so that if it fails,
// followFailures() says so in SDL's log, with these words before what
// went wrong. Returns the save's number
platform::SaveNumber saveFollowed(const std::string& name,
                                  const std::string& text,
                                  const std::string& failing);

// From Chapter 30: says in SDL's log what went wrong with each save that
// saveFollowed() asked for that has failed since this was last called, and
// stops following those that have finished. The game calls it every frame
void followFailures();

// From Chapter 30: a practice fight's record so far, as its save holds it,
// saying how it began, as this says, and from Part 5's review which data
// it was played with, by this fingerprint, so the runner can replay it
std::string fightRecord(const rules::FightStart& start,
                        std::uint64_t fingerprint, const rules::Fight& fight);

}
