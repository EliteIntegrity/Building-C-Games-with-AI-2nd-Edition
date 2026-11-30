// The game's start. SDL's main callbacks, in platform, call makeApp() once
// to get the game and then run it. For now the game is one fight against a
// Pale Crawler, shown in SDL's debug text until the screen part arrives
#include <memory>    // std::unique_ptr and std::make_unique, for the app
#include <string>    // std::string, for what checkSetup() finds wrong
#include <utility>   // std::move, to hand the catalog over
#include <SDL3/SDL.h>
#include "DebugFight.h"
#include "platform/App.h"
#include "rules/Catalog.h"
#include "rules/Fight.h"

// The game's app: the fight against a Pale Crawler, with a deck of five Pick
// Swings and then five Braces, once its setup checks out
std::unique_ptr<platform::App> platform::makeApp()
{
    rules::Catalog catalog = rules::starterCatalog();
    rules::FightSetup setup;
    setup.enemies = {"pale_crawler"};
    setup.deck.assign(5, "pick_swing");
    setup.deck.insert(setup.deck.end(), 5, "brace");

    const std::string problem = rules::checkSetup(catalog, setup);
    if (!problem.empty())
    {
        SDL_Log("Couldn't start the fight: %s", problem.c_str());
        return nullptr;
    }
    return std::make_unique<game::DebugFight>(std::move(catalog), setup);
}
