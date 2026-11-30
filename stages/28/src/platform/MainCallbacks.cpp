// SDL's main callbacks. SDL calls them in place of a loop of the program's
// own, which is what lets the same program run in a browser. They open the
// window and run the program's app in it, and from Chapter 23, tell it the
// window's size in pixels, and in a browser, never end the program

// This makes SDL_main.h set SDL up to call the four functions below
#define SDL_MAIN_USE_CALLBACKS 1

#include <memory>    // std::unique_ptr and std::make_unique, for the app
#include <vector>    // std::vector, for what the pointer makes of an event
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "App.h"
#include "Browser.h"
#include "Pointer.h"
#include "Window.h"
#ifdef __EMSCRIPTEN__
#include "BrowserPage.h"
#endif

namespace
{

// What the callbacks keep between calls. The app is destroyed before the
// window, so it can still use the renderer as it goes. From Part 4's
// review, a finger's release is held back until SDL says whether the
// finger lifted or its touch was called off, as Pointer.h says
struct Program
{
    platform::Window window;
    std::unique_ptr<platform::App> app;
    platform::TouchRelease touch;
};

// The program that SDL hands back to each callback
Program& programIn(void* appstate)
{
    return *static_cast<Program*>(appstate);
}

// From Chapter 23: tells the app the window's size in pixels now
void tellSize(Program& program)
{
    int width = 0;
    int height = 0;
    program.window.pixelSize(width, height);
    program.app->resize(width, height);
}

// From Part 4's review: does what the pointer says to with an event, in
// order: hands the app each event, or calls its press off. Returns whether
// the program goes on, as the app's handle() says
bool follow(Program& program, const std::vector<platform::PointerStep>& steps)
{
    bool goesOn = true;
    for (const platform::PointerStep& step : steps)
    {
        if (step.cancels)
        {
            program.app->cancelPress();
        }
        else if (!program.app->handle(step.event))
        {
            goesOn = false;
        }
    }
    return goesOn;
}

}

// Starts SDL, makes the program's app and opens its window
SDL_AppResult SDL_AppInit(void** appstate, int, char*[])
{
    // From Chapter 23, a mouse and a finger are one pointer, as Pointer.h
    // says: SDL makes the first finger down the mouse, and ignores others
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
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
    tellSize(*program);

    *appstate = program.release();
    return SDL_APP_CONTINUE;
}

// Hands one event to the app, with its positions in game units, and from
// Chapter 23, tells it each new size of the window first. A page in a
// browser can't quit, so there the app's asking to close changes nothing,
// and from Chapter 24, nor does SDL's saying the window is closing
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
    // SDL_EVENT_QUIT is what the window's close button sends
    if (event->type == SDL_EVENT_QUIT)
    {
        return platform::inBrowser() ? SDL_APP_CONTINUE : SDL_APP_SUCCESS;
    }

    Program& program = programIn(appstate);
    if (event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
    {
        tellSize(program);
    }
    program.window.toGameUnits(*event);
    const bool goesOn =
        follow(program, program.touch.take(*event)) || platform::inBrowser();
    return goesOn ? SDL_APP_CONTINUE : SDL_APP_SUCCESS;
}

// Draws one frame: clears the window, lets the app draw, and shows it, and
// from Chapter 24, in the browser's build, tells the page it was shown, and
// from Part 4's review, what it showed
SDL_AppResult SDL_AppIterate(void* appstate)
{
    Program& program = programIn(appstate);

    // From Part 4's review, a finger's release that SDL never said the
    // finger's lifting or calling off of, by now, is handed on as it came
    if (!follow(program, program.touch.beforeFrame()) &&
        !platform::inBrowser())
    {
        return SDL_APP_SUCCESS;
    }
    program.window.clear();
    program.app->draw(program.window.renderer());
    program.window.show();
#ifdef __EMSCRIPTEN__
    // From Part 4's review, with what the frame showed, so the page fetches
    // what comes later only once the title shows, and starts its audio
    // only at the title's first click or key
    platform::page::frameShown(program.app->shows());
#endif
    return SDL_APP_CONTINUE;
}

// Destroys the app and closes the window. SDL calls SDL_Quit() itself
// once this returns
void SDL_AppQuit(void* appstate, SDL_AppResult)
{
    delete static_cast<Program*>(appstate);
}
