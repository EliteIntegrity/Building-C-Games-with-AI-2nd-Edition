#include "canvas.h"
#include "game.h"
#include "shots.h"
#include "sound.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cstring>

namespace {

// The size the game is drawn at; the window scales it to fit.
constexpr int gameWidth = 1280;
constexpr int gameHeight = 720;

// Runs the card game until the player quits or closes the window.
void runGame(SDL_Renderer* renderer)
{
    // Wait for the screen to refresh before showing each frame, so the
    // loop doesn't use a whole CPU core drawing frames nobody sees.
    SDL_SetRenderVSync(renderer, 1);

    Sound sound;
    Game game(&sound, 0);
    Canvas canvas(renderer);
    Uint64 last = SDL_GetTicksNS();
    while (!game.quitRequested()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // SDL_EVENT_QUIT is what the window's close button sends.
            if (event.type == SDL_EVENT_QUIT) {
                return;
            }
            // Mouse positions arrive in window pixels; the game wants its
            // own 1280 by 720 units.
            SDL_ConvertEventToRenderCoordinates(renderer, &event);
            game.handleEvent(event);
        }

        const Uint64 now = SDL_GetTicksNS();
        const float dt = std::min(static_cast<float>(now - last) / 1e9f, 0.05f);
        last = now;
        game.update(dt);

        SDL_FRect area{};
        SDL_GetRenderLogicalPresentationRect(renderer, &area);
        if (area.w > 0.0f) {
            canvas.setPixelScale(area.w / gameWidth);
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);
        game.draw(canvas);
        canvas.flush();
        SDL_RenderPresent(renderer);
    }
}

} // namespace

// Opens the window and runs the card game; started with "--shots folder",
// it plays a scripted fight in a hidden window instead and saves pictures
// of it in that folder.
int main(int argc, char* argv[])
{
    const char* shotFolder = nullptr;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--shots") == 0) {
            shotFolder = argv[i + 1];
        }
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't start SDL: %s", SDL_GetError());
        return 1;
    }

    // The window can be resized; the game keeps its shape, with black bars
    // where the window is the wrong shape.
    const SDL_WindowFlags flags =
        shotFolder != nullptr ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Cave Deckbuilder", gameWidth, gameHeight,
                                     flags, &window, &renderer)) {
        SDL_Log("Couldn't open the window: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderLogicalPresentation(renderer, gameWidth, gameHeight,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    int result = 0;
    if (shotFolder != nullptr) {
        result = runShots(renderer, shotFolder) == 0 ? 0 : 1;
    } else {
        runGame(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
