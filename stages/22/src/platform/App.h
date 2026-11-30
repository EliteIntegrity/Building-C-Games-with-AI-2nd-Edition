// A program that runs in the window, an App, which SDL's main callbacks hand
// each event and ask to draw each frame.
#pragma once
#include <memory>    // std::unique_ptr, which owns the program's app
#include <SDL3/SDL.h>

namespace platform
{

// A program that runs in the window. SDL's main callbacks, in
// MainCallbacks.cpp, hand it each event and ask it to draw each frame
class App
{
public:
    // Lets the platform destroy whatever kind of app the program made
    virtual ~App() = default;

    // The window's title
    virtual const char* title() const = 0;

    // Handles one event, with mouse and touch positions in game units.
    // Returns false to close the program
    virtual bool handle(const SDL_Event& event) = 0;

    // Draws the next frame in game units, onto a window that's been cleared
    virtual void draw(SDL_Renderer* renderer) = 0;
};

// Makes the app the platform runs, or returns nullptr if it can't. The
// platform calls it once, at the start, and each program that uses
// platform defines it
std::unique_ptr<App> makeApp();

}
