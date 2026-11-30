// The game's window and its renderer, which draws at 1280 by 720 game units
// and scales that to fit the window, with bars at the edges.
#pragma once
#include <SDL3/SDL.h>

namespace platform
{

// The size of everything the game draws, in game units. The window scales
// it to fit, with bars at the edges
constexpr int GAME_WIDTH = 1280;
constexpr int GAME_HEIGHT = 720;

// The game's window and its renderer, which draws at 1280 by 720 game units
// and scales that to fit the window, with bars at the edges
class Window
{
public:
    // Makes a window that isn't open yet
    Window() = default;

    // Closes the window, if it's open
    ~Window();

    // A window owns SDL's window and renderer, so it can't be copied
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Opens the window with this title. Returns false, and logs why, if it
    // can't
    bool open(const char* title);

    // Moves an event's mouse and touch positions into game units
    void toGameUnits(SDL_Event& event) const;

    // Clears the window for the next frame: black bars at the edges, and
    // the game's dark background between them
    void clear();

    // Shows the frame that's been drawn
    void show();

    // The renderer, which draws in game units
    SDL_Renderer* renderer() const;

    // From Chapter 23: how many pixels wide and high the window is, which
    // are 0 if it can't say
    void pixelSize(int& width, int& height) const;

private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
};

// From Chapter 30: whether the window opens full screen, as the game's
// settings say as it starts, before the window opens, and only on
// Windows, since a page in a browser may go full screen only at a click,
// as docs/SHIP.md says. It opens in a window until told otherwise
void openFullScreen(bool full);

// From Chapter 23: switches the window that this event came to between full
// screen and a window, as F11 does on Windows. In a browser, a page may go
// full screen only at a click, so the game calls this as it handles the
// click on the title's Full Screen button
void switchFullScreen(const SDL_Event& event);

}
