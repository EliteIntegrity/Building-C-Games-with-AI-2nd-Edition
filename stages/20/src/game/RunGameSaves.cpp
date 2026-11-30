#include "RunGame.h"
#include <utility>   // std::move, to keep the run that was carried on
#include "RunSave.h"
#include "platform/Saves.h"
#include "rules/Record.h"
#include "rules/View.h"

// How RunGame reads its saved run, says what it is on the title, and saves
// the run after every choice, with its expedition log once it's over

namespace game
{

void RunGame::loadRun()
{
    const std::optional<std::string> text = loadSaved(RUN_SAVE);
    if (!text.has_value())
    {
        return;
    }
    const std::optional<rules::Record> record = rules::Record::fromText(*text);
    if (!record.has_value() || !record->run)
    {
        info_.note = "The saved expedition can't be read, so a new one "
                     "starts afresh.";
        return;
    }

    // A save from another version of the rules or the data says so, and
    // the title offers only a new run
    rules::Run run(catalog_,
                   rules::newRun(catalog_, tuning_.run, tuning_.startingDeck,
                                 tuning_.startingHealth, record->seed,
                                 fingerprint_));
    if (!rules::replay(run, *record))
    {
        info_.note = "The saved expedition is from another version of the "
                     "game or its data, so it can't be carried on.";
        return;
    }
    if (!isOver(run))
    {
        run_.emplace(std::move(run));
        runCues_.catchUp(*run_);
    }
    describeSave();
}

void RunGame::describeSave()
{
    info_.canCarryOn = run_.has_value() && !isOver(*run_);
    info_.saved.clear();
    if (!info_.canCarryOn)
    {
        return;
    }
    const rules::RunView view = run_->view();
    const std::string where =
        view.level == 0
            ? "Above the cave"
            : view.level > rules::LEVELS
                  ? "At the bottom of the cave"
                  : "Level " + std::to_string(view.level) + ", " +
                        screen::run::zoneName(view.level);
    info_.saved = where + ": " + std::to_string(view.health) + " of " +
                  std::to_string(view.maxHealth) + " health, " +
                  std::to_string(view.silver) + " silver";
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
    if (isOver(*run_))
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
