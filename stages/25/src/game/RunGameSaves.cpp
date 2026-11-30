// RunGame's saves: reading the saved run, saying what it is on the title,
// and saving the run after every choice, with its hash in the log.
#include "RunGame.h"
#include <utility>   // std::move, to keep the run that was carried on
#include "RunSave.h"
#include "platform/Saves.h"
#include "rules/Record.h"

// How RunGame reads its saved run, says what it is on the title, and saves
// the run after every choice, with its expedition log once it's over

namespace game
{

void RunGame::loadRun()
{
    const std::optional<std::string> text = platform::loadText(RUN_SAVE);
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

    // From Chapter 22's review: a run saved by another version of the
    // rules is set aside before any of its choices is made, never replayed
    // under rules it wasn't made with, and kept beside the next run's save,
    // but in a browser, which keeps no other save, as setAside() says
    if (record->version != rules::RULES_VERSION)
    {
        setAside(*record);
        return;
    }

    // A save from other data says so, and the title offers only a new run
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

void RunGame::setAside(const rules::Record& record)
{
    const std::string version = std::to_string(record.version);
    const std::string why =
        "The saved expedition was made with version " + version +
        " of the rules, and these are version " +
        std::to_string(rules::RULES_VERSION) + ", so it can't be carried on";

    // From Chapter 23, a browser keeps no save beside the run's, so there
    // it stays where it is until a new expedition saves over it
    if (inBrowser())
    {
        info_.note = why + ". A new expedition will save over it.";
        return;
    }
    const std::string name = "run-" + std::to_string(record.seed) +
                             "-version-" + version + ".txt";
    const std::string problem = platform::renameSaved(RUN_SAVE, name);
    info_.note =
        problem.empty()
            ? why + ". It's kept in the saves folder as " + name +
                  ", and a new expedition starts afresh."
            : why + ", and it couldn't be set aside, so a new expedition "
                    "will save over it. " + problem;
    if (!problem.empty())
    {
        SDL_Log("%s", problem.c_str());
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
