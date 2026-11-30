#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

// Opens a dark 1280 by 720 window called "Cave Deckbuilder" and keeps it
// open until the player presses Escape or clicks its close button.
int main(int, char*[])
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't start SDL: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Cave Deckbuilder", 1280, 720, 0,
                                     &window, &renderer)) {
        SDL_Log("Couldn't open the window: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Wait for the screen to refresh before showing each frame, so the
    // loop doesn't use a whole CPU core drawing frames nobody sees.
    SDL_SetRenderVSync(renderer, 1);

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // SDL_EVENT_QUIT is what the window's close button sends.
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_KEY_DOWN &&
                       event.key.key == SDLK_ESCAPE) {
                running = false;
            }
        }

        // Fill the window with a dark blue-grey and show it.
        SDL_SetRenderDrawColor(renderer, 18, 20, 28, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
