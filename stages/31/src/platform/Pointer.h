// The pointer, from Chapter 23: a mouse and a finger as one, and when it
// leaves the window; and from Part 4's review, a finger's release told from
// its touch being called off.
#pragma once
#include <optional>  // std::optional, for a release that's held back
#include <vector>    // std::vector, for what an event becomes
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

// From Part 4's review: one thing for the app to do with an event: hand it
// this event, or call off the press under way, which this event's release
// would have ended
struct PointerStep
{
    SDL_Event event{};      // the event to hand on, or the release called off
    bool cancels = false;   // whether it calls the press off instead
};

// From Part 4's review: a finger's release, told from its touch being
// called off. When the system calls a finger's touch off, as a browser
// does when it takes it for a gesture of its own, SDL sends the release of
// the press it made of the finger, just as when the finger lifts, and only
// then says which it was, with SDL_EVENT_FINGER_UP or
// SDL_EVENT_FINGER_CANCELED. So the platform holds a finger's release back
// until SDL says, and hands it on only if the finger lifted: a touch called
// off clicks nothing. A mouse's release, and every other event, is handed
// on at once
class TouchRelease
{
public:
    // What to do with the next event SDL gives, in order: nothing yet, for
    // a finger's release, which is held back; the release held, and then
    // this event, once the finger has lifted, or once anything else comes
    // first; the press called off, and then this event, once the finger's
    // touch has been; or else this event alone
    std::vector<PointerStep> take(const SDL_Event& event);

    // What to do before a frame is drawn: the release still held, if SDL
    // never said which it was, since by then it would have, or else nothing
    std::vector<PointerStep> beforeFrame();

private:
    std::optional<SDL_Event> held_;   // a finger's release, held back
};

}
