// How the window opens, letterboxes the game's 1280 by 720 units and turns
// the pointer's place into them, as Window.h says.
#include "Window.h"
#include "Browser.h"

namespace platform
{

namespace
{

// The color of the bars at the edges, and of the game's own background
constexpr SDL_Color BARS = {0, 0, 0, SDL_ALPHA_OPAQUE};
constexpr SDL_Color BACKGROUND = {18, 20, 28, SDL_ALPHA_OPAQUE};

// From Chapter 30: whether the window opens full screen, as the game said
bool opensFull = false;

// Sets the color for what the renderer draws next
void setColor(SDL_Renderer* renderer, const SDL_Color& color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

}

Window::~Window()
{
    if (renderer_ != nullptr)
    {
        SDL_DestroyRenderer(renderer_);
    }
    if (window_ != nullptr)
    {
        SDL_DestroyWindow(window_);
    }
}

bool Window::open(const char* title)
{
    // The window can be resized, and the game keeps its shape inside it.
    // From Chapter 24, in a browser, where the page sizes it, it's drawn at
    // the screen's own pixels, so a phone's sharp screen is drawn sharply,
    // as docs/WEB.md says
    // From Chapter 30, on Windows, it opens full screen if the game said
    // to, as its settings keep it
    const SDL_WindowFlags flags =
        SDL_WINDOW_RESIZABLE |
        (inBrowser() ? SDL_WINDOW_HIGH_PIXEL_DENSITY : SDL_WindowFlags{0}) |
        (opensFull && !inBrowser() ? SDL_WINDOW_FULLSCREEN
                                   : SDL_WindowFlags{0});
    if (!SDL_CreateWindowAndRenderer(title, GAME_WIDTH, GAME_HEIGHT, flags,
                                     &window_, &renderer_))
    {
        SDL_Log("Couldn't open the window: %s", SDL_GetError());
        return false;
    }

    // Draw at 1280 by 720 whatever the window's size, scaled to fit, with
    // bars at the edges
    if (!SDL_SetRenderLogicalPresentation(renderer_, GAME_WIDTH, GAME_HEIGHT,
                                          SDL_LOGICAL_PRESENTATION_LETTERBOX))
    {
        SDL_Log("Couldn't letterbox the window: %s", SDL_GetError());
        return false;
    }

    // Wait for the screen to refresh before showing each frame, so the game
    // doesn't use a whole CPU core drawing frames nobody sees
    SDL_SetRenderVSync(renderer_, 1);
    return true;
}

void Window::toGameUnits(SDL_Event& event) const
{
    SDL_ConvertEventToRenderCoordinates(renderer_, &event);
}

void Window::clear()
{
    // Clearing fills the whole window, bars and all, so the game's own
    // area is filled again on top
    setColor(renderer_, BARS);
    SDL_RenderClear(renderer_);

    const SDL_FRect game = {0.0f, 0.0f, static_cast<float>(GAME_WIDTH),
                            static_cast<float>(GAME_HEIGHT)};
    setColor(renderer_, BACKGROUND);
    SDL_RenderFillRect(renderer_, &game);
}

void Window::show()
{
    SDL_RenderPresent(renderer_);
}

SDL_Renderer* Window::renderer() const
{
    return renderer_;
}

void Window::pixelSize(int& width, int& height) const
{
    if (!SDL_GetWindowSizeInPixels(window_, &width, &height))
    {
        width = 0;
        height = 0;
    }
}

void openFullScreen(bool full)
{
    opensFull = full;
}

void switchFullScreen(const SDL_Event& event)
{
    SDL_Window* window = SDL_GetWindowFromEvent(&event);
    if (window == nullptr)
    {
        return;
    }
    const SDL_WindowFlags flags = SDL_GetWindowFlags(window);
    const bool full = (flags & SDL_WINDOW_FULLSCREEN) != 0;
    if (!SDL_SetWindowFullscreen(window, !full))
    {
        SDL_Log("Couldn't switch full screen: %s", SDL_GetError());
    }
}

}
