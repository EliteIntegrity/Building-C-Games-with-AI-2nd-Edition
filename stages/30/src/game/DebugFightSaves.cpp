// The practice fights' saves, from Chapter 30's contract: each fight
// saved once it's over, and the dev screen's record so far, as
// DebugFight.h says.
#include "DebugFight.h"
#include "RunSave.h"
#include "platform/Saves.h"
#include "rules/Record.h"
#include "rules/SavedFight.h"

// How the practice fights save, apart from how they're played, as
// Chapter 30's contract moved every save the game makes into files of
// their own. From Chapter 30, each save is asked for with
// game::saveFollowed(), which never waits, as docs/SHIP.md says, so a note
// says where a fight is saved as it's asked for, and from Chapter 30's
// seams, once it has failed, what went wrong, as a run's dev record's
// note does, and SDL's log says so too; and the fight in play, as it
// starts, after each choice and as it's over, is what's in play, for a
// crash log, as game::noteForCrash() says

namespace game
{

platform::SaveNumber DebugFight::save(const std::string& name) const
{
    // The save says how the fight began, so the runner can begin it the
    // same way, and from Part 5's review, which data it was played with.
    // From Chapter 30, it's asked for, and followed, so SDL's log says so
    // if it fails, as game::followFailures() says
    return saveFollowed(name, fightRecord(start_, fingerprint_, *fight_),
                        "Couldn't save the fight: ");
}

void DebugFight::noteInPlay() const
{
    noteForCrash(fingerprint_, fight_->seed(),
                 fightRecord(start_, fingerprint_, *fight_));
}

void DebugFight::followSaves()
{
    // From Chapter 30's seams, each note says where its save is from when
    // it's asked for, and once it has failed, what went wrong, until the
    // next fight, or the next save of the record so far
    using platform::SaveState;
    if (fightSave_ != 0 &&
        platform::saveState(fightSave_) != SaveState::Waiting)
    {
        if (platform::saveState(fightSave_) == SaveState::Failed)
        {
            note_ = "Couldn't save the fight as " + fightFile_ + ". " +
                    platform::saveProblem(fightSave_);
        }
        fightSave_ = 0;
    }
    if (devSave_ != 0 && platform::saveState(devSave_) != SaveState::Waiting)
    {
        if (platform::saveState(devSave_) == SaveState::Failed)
        {
            devNote_ = "Couldn't save the record so far as " + devFile_ +
                       ". " + platform::saveProblem(devSave_);
        }
        devSave_ = 0;
    }
}

void DebugFight::saveFight()
{
    // From Chapter 30, the fight that's over is what's in play, for a crash
    // log, until another begins
    noteInPlay();

    // From Chapter 23, a browser keeps no records, so there it saves
    // nothing, and the note says nothing
    if (!keepsRecords_)
    {
        return;
    }

    // Its file's name says whom it was against and its seed. Either way, the
    // note names the file, and so the seed, which nothing else shows but the
    // dev screen
    const std::string name =
        rules::recordFileName(start_.foe, fight_->seed());
    fightFile_ = std::string(platform::SAVES_FOLDER) + "/" + name;
    fightSave_ = save(name);
    note_ = "The fight is saved as " + fightFile_;
    followSaves();
}

void DebugFight::saveSoFar()
{
    if (!keepsRecords_)
    {
        devNote_ = NO_RECORDS;
        return;
    }
    const std::string name =
        rules::foeName(start_.foe) + "-" + std::to_string(fight_->seed()) +
        "-dev-" + std::to_string(fight_->choices().size()) + ".txt";
    devFile_ = std::string(platform::SAVES_FOLDER) + "/" + name;
    devSave_ = save(name);
    devNote_ = "The record so far is saved as " + devFile_ +
               ", which \"runner events\" replays";
    followSaves();
}

}
