// The app's input: keys turned into the flow's commands, and the walking
// direction read from the keys. Keys are found by where they sit, so WASD
// works on any keyboard layout.
#pragma once

#include <SDL3/SDL.h>

#include "flow/commands.h"
#include "rules/run.h"

// Says whether a key only changes other keys, like Shift, so pressing it
// alone doesn't count as a press.
bool isModifier(SDL_Scancode code);

// Returns the flow's command for a key, found by where it sits.
Command commandFor(SDL_Scancode code);

// Reads which way the caver should walk from WASD and the arrow keys,
// given the keyboard as SDL_GetKeyboardState gives it.
Steer steeringFromKeys(const bool* keys);
