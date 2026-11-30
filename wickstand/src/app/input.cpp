// The app's input: keys turned into commands and a walking direction.
#include "app/input.h"

// Says whether a key only changes other keys, like Shift.
bool isModifier(SDL_Scancode code) {
    return code >= SDL_SCANCODE_LCTRL && code <= SDL_SCANCODE_RGUI;
}

// Returns the flow's command for a key, found by where it sits.
Command commandFor(SDL_Scancode code) {
    switch (code) {
    case SDL_SCANCODE_ESCAPE:
        return Command::Back;
    case SDL_SCANCODE_P:
        return Command::Pause;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
        return Command::Confirm;
    case SDL_SCANCODE_SPACE:
        return Command::Choose;
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_A:
        return Command::Left;
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_D:
        return Command::Right;
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_W:
        return Command::Up;
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_S:
        return Command::Down;
    case SDL_SCANCODE_F1:
        return Command::Dev;
    case SDL_SCANCODE_1:
    case SDL_SCANCODE_KP_1:
        return Command::Card1;
    case SDL_SCANCODE_2:
    case SDL_SCANCODE_KP_2:
        return Command::Card2;
    case SDL_SCANCODE_3:
    case SDL_SCANCODE_KP_3:
        return Command::Card3;
    case SDL_SCANCODE_R:
        return Command::Restart;
    case SDL_SCANCODE_M:
        return Command::Mute;
    default:
        return Command::Other;
    }
}

// Reads which way the caver should walk from WASD and the arrow keys.
Steer steeringFromKeys(const bool* keys) {
    Steer steer;
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) {
        steer.y -= 100;
    }
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) {
        steer.y += 100;
    }
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) {
        steer.x -= 100;
    }
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) {
        steer.x += 100;
    }
    return steer;
}
