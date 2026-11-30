// A screen whose press can be called off, from Part 4's review, as when a
// browser takes a finger's touch for a gesture of its own.
#pragma once
#include "screen/Device.h"

namespace screen
{

// From Part 4's review: a screen that's pointed at, as Pointed says, whose
// press under way can be called off, as the system calls off a finger's
// touch, when a browser takes it for a scroll or a gesture of its own, so
// it's never released. Every screen is one, so the game can call off the
// press on whichever shows. The platform tells a finger's release from its
// calling off, as platform/Pointer.h says
class Pressable : public Pointed
{
public:
    // Calls off the press under way, if there is one: nothing it began is
    // clicked, dropped or played, a card being dragged goes back to the
    // hand, as one let go where it can't be played does, and the release
    // that never came asks nothing. The game tells the screen that the
    // pointer has left too, as Pointed says
    virtual void cancelPress() = 0;
};

}
