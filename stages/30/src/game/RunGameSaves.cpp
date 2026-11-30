// RunGame's saves: reading the saved run, saying what it is on the title,
// and saving the run after every choice, with its hash in the log, and
// from Chapter 30's split every other save the game makes; and from Part
// 6's review, the run's last save as the game closes.
#include "RunGame.h"
#include <cstdint>   // std::uint32_t, for a saved run's seed
#include <cstdio>    // std::snprintf, for the run's hash
#include <functional>  // std::function, to set a save aside
#include <optional>  // std::optional, for settings that weren't kept
#include <utility>   // std::move, to keep the run that was carried on
#include <vector>    // std::vector, for the expedition log
#include "RunSave.h"
#include "Version.h"
#include "platform/Crash.h"
#include "platform/Saves.h"
#include "rules/Record.h"
#include "screen/run/LastSave.h"
#include "screen/run/SavedRun.h"

// How RunGame reads its saved run, says what it is on the title, and saves
// the run after every choice, with its expedition log once it's over. From
// Chapter 30's split, the settings, the dev screen's record so far and the
// expedition log are read and saved here too, so every save the game makes
// is the shipping side's, as AGENTS.md's table says. From Chapter 30, each
// is asked for with platform::saveSoon(), which never waits, as
// docs/SHIP.md says, and followSaves() says what became of them; and the
// game tells the platform what's in play, for a crash log, as each run
// starts and after every choice, as game::noteForCrash() says

namespace game
{

namespace
{

// From Chapter 30: the dev screen's last save of a run's record so far,
// which followSaves() follows, so its note says so if it fails, and that
// save's file, as the note names it
platform::SaveNumber devSave = 0;
std::string devFile;

// The line a kept save of the run says in SDL's log, with the run's hash
// as the runner prints it, as docs/SAME.md says
std::string hashLine(std::uint64_t hash)
{
    char digits[17] = {};
    std::snprintf(digits, sizeof digits, "%016llx",
                  static_cast<unsigned long long>(hash));
    return std::string("Saved the run, with the hash ") + digits;
}

// From Part 6's review: asks the player, in SDL's own box, what to do with
// the run's last save, which failed as the game closed, as these words
// say: Try Again, the box's own default, or Leave, as Escape asks too, or
// as a box that can't be shown leaves it
screen::run::LastSaveAnswer askAboutSave(const std::string& words)
{
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, screen::run::TRY_AGAIN},
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, screen::run::LEAVE},
    };
    const SDL_MessageBoxData box = {
        SDL_MESSAGEBOX_WARNING, nullptr, screen::run::LAST_SAVE_TITLE,
        words.c_str(), 2, buttons, nullptr};
    int pressed = 0;
    if (!SDL_ShowMessageBox(&box, &pressed))
    {
        SDL_Log("Couldn't show the box that says the run wasn't saved: %s",
                SDL_GetError());
        return screen::run::LastSaveAnswer::Leave;
    }
    return pressed == 1 ? screen::run::LastSaveAnswer::TryAgain
                        : screen::run::LastSaveAnswer::Leave;
}

}

void RunGame::loadRun()
{
    // From Part 5's review, what the title makes of the save is
    // screen::run::savedRun()'s, which the tests ask too: the game hands it
    // the save, the run for a seed, and setting a save aside, by renaming
    // it in the saves folder, which a browser doesn't keep, as Chapter 23
    // has it
    const auto setupFor = [this](std::uint32_t seed)
    {
        return rules::newRun(catalog_, tuning_.run, tuning_.startingDeck,
                             tuning_.startingHealth, seed, fingerprint_);
    };
    std::function<std::string(const std::string&)> setAside;
    if (!inBrowser())
    {
        setAside = [](const std::string& name)
        {
            const std::string problem = platform::renameSaved(RUN_SAVE, name);
            if (!problem.empty())
            {
                SDL_Log("%s", problem.c_str());
            }
            return problem;
        };
    }
    screen::run::SavedRun saved = screen::run::savedRun(
        platform::loadText(RUN_SAVE), catalog_, setupFor, setAside);

    // From Part 6's review, a finished run the expedition log lacks, as when
    // the game closed before the log was kept, or its save failed, goes in
    // the log now, which is kept again
    const std::vector<screen::run::Expedition> log =
        screen::run::withFinishedRun(expeditions_, saved, VERSION);
    if (log != expeditions_)
    {
        expeditions_ = log;
        saveExpeditions();
    }

    // From Part 5's review, a note on the title goes in SDL's log too,
    // which a browser shows in its console, so the browser check can read
    // what the title says of a save it can't carry on. From Chapter 30, so
    // does where the last crash's log is, if it left one, said once
    info_.note = saved.note;
    if (!info_.note.empty())
    {
        SDL_Log("%s", info_.note.c_str());
    }
    info_.crash = platform::crashLeft();
    if (!info_.crash.empty())
    {
        SDL_Log("%s", info_.crash.c_str());
    }
    if (saved.run.has_value())
    {
        run_.emplace(std::move(*saved.run));
        runCues_.catchUp(*run_);
    }
    describeSave();
    noteTitleInPlay();
}

void RunGame::noteTitleInPlay() const
{
    // From Chapter 30, the run Carry On would play is what's in play, for a
    // crash log, as the game starts, and with none, nothing is; and from
    // Chapter 30's seams, again whenever the title shows, as after the
    // practice fights, whose fights were in play
    if (info_.canCarryOn)
    {
        noteForCrash(fingerprint_, run_->seed(), run_->record().toText());
    }
    else
    {
        noteForCrash(fingerprint_);
    }
}

void RunGame::describeSave()
{
    info_.canCarryOn = run_.has_value() && !isOver(*run_);
    info_.saved = info_.canCarryOn ? screen::run::savedLine(*run_) : "";
    info_.problem = note_;
}

void RunGame::saveRun()
{
    // From Chapter 30, the save is asked for, and written off the game's
    // thread on Windows; what became of it, followSaves() follows. From
    // Chapter 25, a save that's kept says the run's hash, as the runner
    // prints it, in SDL's log, which a browser shows in its console, so a
    // run saved in a browser can be replayed on Windows to the hash the
    // browser had, as docs/SAME.md says. A save that fails, or is replaced
    // by a newer one before its turn, says nothing of one. From Part 6's
    // review, the choice is noted for a crash log first, as soon as the
    // rules have it, before anything else is asked of the save
    const std::string record = run_->record().toText();
    noteForCrash(fingerprint_, run_->seed(), record);
    lastRunSave_ = platform::saveSoon(RUN_SAVE, record, hashLine(run_->hash()));
    retryExpeditions();

    // From Chapter 30, the run that's over is the newest expedition in the
    // log, kept in expeditions.txt, in a browser too, and on Windows on
    // its own as well, as expedition-<seed>.txt, as docs/SHIP.md says
    if (!isOver(*run_))
    {
        return;
    }
    const screen::run::Expedition expedition =
        screen::run::expeditionOf(*run_, VERSION);
    if (expedition == screen::run::Expedition{} ||
        (!expeditions_.empty() && expeditions_.front() == expedition))
    {
        return;   // no expedition yet, or this one's in the log already
    }
    expeditions_ = screen::run::withExpedition(expeditions_, expedition);
    saveExpeditions();
    if (!inBrowser())
    {
        saveFollowed("expedition-" + std::to_string(run_->seed()) + ".txt",
                     screen::run::expeditionText(expedition),
                     "Couldn't save the expedition: ");
    }
}

void RunGame::loadSettings()
{
    // The settings last kept, or as the game starts the first time, and
    // from Chapter 28 the Field Journal, which a save from before it, or
    // none at all, holds empty
    const std::optional<std::string> kept =
        platform::loadText(SETTINGS_SAVE);
    settings_ = kept.has_value() ? screen::run::settingsFrom(*kept)
                                 : screen::run::Settings{};
    journal_ = kept.has_value() ? words::journalFrom(*kept)
                                : words::Journal{};
}

void RunGame::saveSettings()
{
    // From Part 4's review, the title says so until a keeping works, since
    // the next start would play at the volumes kept before, and from
    // Chapter 28, open the journal as it was kept before. From Chapter 30,
    // what became of it, followSaves() follows
    platform::saveSoon(SETTINGS_SAVE,
                       screen::run::settingsText(settings_, journal_));
    retryExpeditions();   // from Part 6's review
}

void RunGame::saveExpeditions()
{
    // From Part 6's review, followSaves() says so if it fails, as it does a
    // run's save, and it's tried again with the next save
    platform::saveSoon(EXPEDITIONS_SAVE,
                       screen::run::expeditionsText(expeditions_));
}

void RunGame::retryExpeditions()
{
    if (expeditionsUnsaved_)
    {
        expeditionsUnsaved_ = false;
        saveExpeditions();
    }
}

platform::SaveNumber RunGame::saveRunAgain()
{
    lastRunSave_ = platform::saveSoon(RUN_SAVE, run_->record().toText(),
                                      hashLine(run_->hash()));
    return lastRunSave_;
}

void RunGame::closing()
{
    // From Part 6's review, the run's last save, as the game closes, is
    // waited for, and if it failed, the player is told, and may try again
    if (lastRunSave_ != 0 && run_.has_value())
    {
        screen::run::settleLastSave(
            lastRunSave_, [this] { return saveRunAgain(); }, askAboutSave);
    }
    else
    {
        platform::finishSaves();
    }
}

void RunGame::saveDevRecord()
{
    // The run's record so far, which carries on as any save does. From
    // Chapter 23, a browser keeps no records, so there it says so. From
    // Chapter 30, it's asked for, and the note says where it's saved, until
    // followSaves() finds it failed
    if (inBrowser())
    {
        devNote_ = NO_RECORDS;
        return;
    }
    const std::string name =
        "run-" + std::to_string(run_->seed()) + "-dev-" +
        std::to_string(run_->choices().size()) + ".txt";
    devFile = std::string(platform::SAVES_FOLDER) + "/" + name;
    devSave = platform::saveSoon(name, run_->record().toText());
    devNote_ = "The run so far is saved as " + devFile;
}

void RunGame::loadExpeditions()
{
    // From Chapter 30, the expedition log kept, newest first, or none, as
    // the game finds before the first expedition ends
    const std::optional<std::string> kept =
        platform::loadText(EXPEDITIONS_SAVE);
    expeditions_ = kept.has_value() ? screen::run::expeditionsFrom(*kept)
                                    : std::vector<screen::run::Expedition>{};
}

void RunGame::followSaves()
{
    // The run's save: the title and every run screen say what went wrong
    // from when its write fails until a newer save of it is kept, as
    // docs/SHIP.md says, and SDL's log says so once. From Part 6's review,
    // so does the expedition log's, which is tried again with the next save
    const std::string runProblem = platform::failedSave(RUN_SAVE);
    const std::string logProblem = platform::failedSave(EXPEDITIONS_SAVE);
    expeditionsUnsaved_ = !logProblem.empty();
    std::string note =
        runProblem.empty() ? "" : "Couldn't save the run: " + runProblem;
    if (!logProblem.empty())
    {
        note += (note.empty() ? "" : " ") +
                std::string("Couldn't save the expedition log: ") +
                logProblem;
    }
    if (note != note_)
    {
        note_ = note;
        info_.problem = note_;
        if (!note_.empty())
        {
            SDL_Log("%s", note_.c_str());
        }
    }

    // The settings', which the title and the settings screen say, as the
    // volumes' did from Part 4's review
    const std::string settingsProblem = platform::failedSave(SETTINGS_SAVE);
    const std::string unkept =
        settingsProblem.empty()
            ? ""
            : "Couldn't keep the settings and the Field Journal: " +
                  settingsProblem;
    if (unkept != info_.volumesProblem)
    {
        info_.volumesProblem = unkept;
        if (!unkept.empty())
        {
            SDL_Log("%s", unkept.c_str());
        }
    }

    // The dev screen's record so far, whose note says so if it failed
    const platform::SaveState dev = platform::saveState(devSave);
    if (devSave != 0 && dev != platform::SaveState::Waiting)
    {
        if (dev == platform::SaveState::Failed)
        {
            devNote_ = "Couldn't save the run as " + devFile + ". " +
                       platform::saveProblem(devSave);
        }
        devSave = 0;
    }

    // And every other save the game follows, whose failures go in SDL's log
    followFailures();
}

}
