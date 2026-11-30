#pragma once

#include <SDL3/SDL.h>

// Plays a scripted fight with pretend clicks and saves pictures of it as
// PNG files in a folder, so the game's look can be checked without anyone
// playing; returns how many pictures failed to save.
int runShots(SDL_Renderer* renderer, const char* folder);
