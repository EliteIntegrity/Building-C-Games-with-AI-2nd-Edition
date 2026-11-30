// RunGame's saves: reading the saved run, saying what it is on the title,
// and saving the run after every choice, with its hash in the log.
#include "RunGame.h"
#include <cstdint>   // std::uint32_t, for a saved run's seed
#include <functional>  // std::function, to set a save aside
#include <utility>   // std::move, to keep the run that was carried on
#include "RunSave.h"
#include "platform/Saves.h"
#include "rules/Record.h"
#include "screen/run/SavedRun.h"

// How RunGame reads its saved run, says what it is on the title, and saves
// the run after every choice, with its expedition log once it's over

namespace game
{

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

    // From Part 5's review, a note on the title goes in SDL's log too,
    // which a browser shows in its console, so the browser check can read
    // what the title says of a save it can't carry on
    info_.note = saved.note;
    if (!info_.note.empty())
    {
        SDL_Log("%s", info_.note.c_str());
    }
    if (saved.run.has_value())
    {
        run_.emplace(std::move(*saved.run));
        runCues_.catchUp(*run_);
    }
    describeSave();
}

void RunGame::describeSave()
{
    info_.canCarryOn = run_.has_value() && !isOver(*run_);
    info_.saved = info_.canCarryOn ? screen::run::savedLine(*run_) : "";
    info_.problem = note_;
}

void RunGame::saveRun()
{
    const std::string problem =
        platform::saveText(RUN_SAVE, run_->record().toText());
    note_ = problem.empty() ? "" : "Couldn't save the run: " + problem;
    if (!problem.empty())
    {
        SDL_Log("%s", note_.c_str());
    }
    else
    {
        // From Chapter 25, a save that's kept says the run's hash, as the
        // runner prints it, in SDL's log, which a browser shows in its
        // console, so a run saved in a browser can be replayed on Windows
        // to the hash the browser had, as docs/SAME.md says. A save that
        // fails says nothing of one
        SDL_Log("Saved the run, with the hash %016llx",
                static_cast<unsigned long long>(run_->hash()));
    }
    // From Chapter 23, a browser keeps no expedition log, which the run's
    // end shows all the same
    if (isOver(*run_) && !inBrowser())
    {
        std::string log;
        for (const std::string& line :
             screen::run::RunEndScreen::logLines(*run_, catalog_))
        {
            log += line + "\n";
        }
        const std::string name =
            "expedition-" + std::to_string(run_->seed()) + ".txt";
        const std::string logProblem = platform::saveText(name, log);
        if (!logProblem.empty())
        {
            SDL_Log("Couldn't save the expedition log: %s",
                    logProblem.c_str());
        }
    }
}

}
