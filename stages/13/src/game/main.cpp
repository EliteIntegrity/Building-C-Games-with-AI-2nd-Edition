// The game's start. SDL's main callbacks, in platform, call makeApp() once
// to get the game and then run it. It loads the data files from the
// project's data folder, and if they have problems, it lists them in place
// of a fight. Otherwise the game is a choice of fight, against the Pale
// Crawler, two Drip Bats, the Tunnel Worm or the Swarm Mother, with the
// starting deck or one of every card, and a find or none, shuffled from a
// new seed each time, shown in SDL's debug text until the screen part
// arrives
#include <cstddef>   // std::size_t, for counting the problems
#include <memory>    // std::unique_ptr and std::make_unique, for the app
#include <string>    // std::string, for the problems as text
#include <utility>   // std::move, to hand the catalog and the tuning over
#include <vector>    // std::vector, for the problems
#include <SDL3/SDL.h>
#include "DebugFight.h"
#include "ProblemList.h"
#include "content/Load.h"
#include "content/ProblemText.h"
#include "platform/App.h"
#include "rules/Fight.h"
#include "rules/StarterFight.h"

namespace
{

// The list of problems the game shows in place of a fight, under this
// heading, which also go in SDL's log, where a debugger shows them
std::unique_ptr<platform::App> listProblems(
    const std::string& heading, const std::vector<std::string>& problems)
{
    for (const std::string& problem : problems)
    {
        SDL_Log("%s", problem.c_str());
    }
    const std::string note = "The data files are in " +
                             std::string(DATA_DIR) +
                             ". Fix the problems, and start the game again. "
                             "Escape closes it.";
    return std::make_unique<game::ProblemList>(heading, note, problems);
}

}

// The game's app: the choice of fight, with the catalog and the tuning
// from the data files, or the list of what stops it. Every deck and find
// the choice offers comes from the catalog, so only a foe's enemies can be
// missing
std::unique_ptr<platform::App> platform::makeApp()
{
    content::Content data = content::loadFolder(DATA_DIR);
    if (!data.problems.empty())
    {
        std::vector<std::string> lines;
        for (const content::Problem& problem : data.problems)
        {
            lines.push_back(content::problemText(problem));
        }
        const std::size_t count = data.problems.size();
        return listProblems("The data files have " + std::to_string(count) +
                                (count == 1 ? " problem" : " problems"),
                            lines);
    }

    // Data with no problems can still lack an enemy a fight is against
    std::vector<std::string> unfit;
    for (const rules::Foe foe : rules::FOES)
    {
        const std::string problem = rules::checkSetup(
            data.catalog,
            rules::starterFight(foe, data.tuning.startingDeck,
                                data.tuning.startingHealth, 0));
        if (!problem.empty())
        {
            unfit.push_back("The fight against " + rules::foeName(foe) +
                            ": " + problem);
        }
    }
    if (!unfit.empty())
    {
        return listProblems("The fights can't start", unfit);
    }

    return std::make_unique<game::DebugFight>(std::move(data.catalog),
                                              std::move(data.tuning));
}
