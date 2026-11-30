// SDL's main callbacks. SDL calls them in place of a loop of the program's
// own, which is what lets the same program run in a browser. They open the
// window and run the program's app in it

// This makes SDL_main.h set SDL up to call the four functions below
#define SDL_MAIN_USE_CALLBACKS 1

#include <memory>    // std::unique_ptr and std::make_unique, for the app
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "App.h"
#include "Window.h"

namespace
{

// What the callbacks keep between calls. The app is destroyed before the
// window, so it can still use the renderer as it goes
struct Program
{
    platform::Window window;
    std::unique_ptr<platform::App> app;
};

// The program that SDL hands back to each callback
Program& programIn(void* appstate)
{
    return *static_cast<Program*>(appstate);
}

}

// Starts SDL, makes the program's app and opens its window
SDL_AppResult SDL_AppInit(void** appstate, int, char*[])
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("Couldn't start SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    auto program = std::make_unique<Program>();
    program->app = platform::makeApp();
    if (program->app == nullptr ||
        !program->window.open(program->app->title()))
    {
        return SDL_APP_FAILURE;
    }

    *appstate = program.release();
    return SDL_APP_CONTINUE;
}

// Hands one event to the app, with its positions in game units
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
    // SDL_EVENT_QUIT is what the window's close button sends
    if (event->type == SDL_EVENT_QUIT)
    {
        return SDL_APP_SUCCESS;
    }

    Program& program = programIn(appstate);
    program.window.toGameUnits(*event);
    return program.app->handle(*event) ? SDL_APP_CONTINUE : SDL_APP_SUCCESS;
}

// Draws one frame: clears the window, lets the app draw, and shows it
SDL_AppResult SDL_AppIterate(void* appstate)
{
    Program& program = programIn(appstate);
    program.window.clear();
    program.app->draw(program.window.renderer());
    program.window.show();
    return SDL_APP_CONTINUE;
}

// Destroys the app and closes the window. SDL calls SDL_Quit() itself
// once this returns
void SDL_AppQuit(void* appstate, SDL_AppResult)
{
    delete static_cast<Program*>(appstate);
}
