// The pointer, from Chapter 23: a mouse and a finger as one, and when it
// leaves the window.
#pragma once
#include <SDL3/SDL.h>

namespace platform
{

// From Chapter 23: a mouse and a finger are one pointer. SDL makes the
// first finger down the mouse, a press, moves and a release, at its place,
// and ignores every other finger while it's down, as the platform asks it
// to as the program starts, so the game reads only the mouse's events, in
// game units, and no screen tells a finger from a mouse

// From Chapter 23: whether this event is the pointer leaving: the mouse
// leaving the window or the page, or a finger lifting. A finger lifts as
// the release of the press SDL made of it, so the game hands the release
// to the screen first, and then tells it that the pointer has left
bool pointerLeaves(const SDL_Event& event);

}
