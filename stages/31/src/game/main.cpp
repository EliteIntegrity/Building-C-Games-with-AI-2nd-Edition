// The game's start. SDL's main callbacks, in platform, call makeApp() once
// to get the game and then run it. It opens the game's font, Roboto Mono,
// which every screen's text is drawn in, and loads the data files from the
// project's data folder. If they have problems, it lists them in place of
// the game. Otherwise, from Chapter 16, the game is a whole run, from the
// title down the map to the boss, as RunGame says. From Chapter 30, the
// first line it says in SDL's log is its version, as in "Wickdown 1.0.0",
// and it tells the platform what's in play, for a crash log, from the
// start, as docs/SHIP.md says
#include <cstddef>   // std::size_t, for counting the problems
#include <memory>    // std::unique_ptr and std::make_unique, for the app
#include <string>    // std::string, for the problems as text
#include <utility>   // std::move, to hand the catalog, tuning and fonts over
#include <vector>    // std::vector, for the problems
#include <SDL3/SDL.h>
#include "ProblemApp.h"
#include "RunGame.h"
#include "RunSave.h"
#include "Version.h"
#include "content/Load.h"
#include "content/ProblemText.h"
#include "platform/App.h"
#include "rules/Run.h"
#include "screen/draw/Fonts.h"

namespace
{

// The list of problems the game shows in place of a fight, under this
// heading, which also go in SDL's log, where a debugger shows them
std::unique_ptr<platform::App> listProblems(
    screen::draw::Fonts fonts, const std::string& heading,
    const std::vector<std::string>& problems)
{
    for (const std::string& problem : problems)
    {
        SDL_Log("%s", problem.c_str());
    }
    return std::make_unique<game::ProblemApp>(std::move(fonts), heading,
                                              DATA_DIR, problems);
}

}

// The game's app: a run, with the catalog, the tuning and the fingerprint
// from the data files, or the list of what stops it. Data with no problems
// has every encounter and discovery a map needs, so only a run's setup can
// still be wrong, as when an encounter names no enemy. Without its font,
// the game can show nothing, so it says why in SDL's log, and doesn't start
std::unique_ptr<platform::App> platform::makeApp()
{
    // From Chapter 30, the version first, and nothing in play yet, with no
    // data loaded
    SDL_Log("Wickdown %s", game::VERSION);
    game::noteForCrash(0);

    screen::draw::Fonts fonts;
    const std::string fontProblem = fonts.open(FONT_DIR);
    if (!fontProblem.empty())
    {
        SDL_Log("%s", fontProblem.c_str());
        return nullptr;
    }

    content::Content data = content::loadFolder(DATA_DIR);
    game::noteForCrash(data.fingerprint);
    if (!data.problems.empty())
    {
        std::vector<std::string> lines;
        for (const content::Problem& problem : data.problems)
        {
            lines.push_back(content::problemText(problem));
        }
        const std::size_t count = data.problems.size();
        return listProblems(std::move(fonts),
                            "The data files have " + std::to_string(count) +
                                (count == 1 ? " problem" : " problems"),
                            lines);
    }

    // A run from the data's first seed shows what every run would face
    const std::string problem = rules::checkRunSetup(
        data.catalog,
        rules::newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                      data.tuning.startingHealth, 1, data.fingerprint));
    if (!problem.empty())
    {
        return listProblems(std::move(fonts), "A run can't start",
                            {"A run from the data: " + problem});
    }

    return std::make_unique<game::RunGame>(std::move(data.catalog),
                                           std::move(data.tuning),
                                           data.fingerprint,
                                           std::move(fonts));
}
