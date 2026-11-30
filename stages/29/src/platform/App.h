// A program that runs in the window, an App, which SDL's main callbacks hand
// each event and ask to draw each frame.
#pragma once
#include <memory>    // std::unique_ptr, which owns the program's app
#include <SDL3/SDL.h>

namespace platform
{

// From Part 4's review: what a frame the app drew shows, as a page in a
// browser needs to know it: the title, lit, or in the Dark, waiting for the
// first click or key, as docs/PLATFORM.md says; or anything else, such as
// the note to turn a phone, or the list of the data's problems
enum class Shows
{
    Other,
    Title,
    TitleInTheDark,
};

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

    // From Chapter 23: the window is this many pixels wide and high, as the
    // platform says once it's open, and again each time its size changes,
    // as when a phone is turned, before the frame that's drawn at it
    virtual void resize(int width, int height) = 0;

    // From Part 4's review: the press under way was called off, as the
    // system calls off a finger's touch, so its release never comes, and
    // nothing it began may be clicked or dropped, as Pointer.h says
    virtual void cancelPress() = 0;

    // From Part 4's review: what the frame it drew last shows. In a
    // browser, the page fetches nothing from later before the title's first
    // frame, and starts its audio only at a click or key on the title in
    // the Dark, as docs/WEB.md says, so the platform tells it after each
    // frame
    virtual Shows shows() const = 0;
};

// Makes the app the platform runs, or returns nullptr if it can't. The
// platform calls it once, at the start, and each program that uses
// platform defines it
std::unique_ptr<App> makeApp();

}
