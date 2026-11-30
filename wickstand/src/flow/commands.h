// The commands the flow takes. It never sees keys, so it never sees SDL,
// and a press means the same from the keyboard, a gamepad or the mouse.
#pragma once

#include <cstdint>

// What a key or a button asks for, whichever device it came from.
enum class Command : uint8_t {
    Confirm,  // take the card that's picked, or go on
    Back,     // go back, or quit
    Pause,    // pause, or go on
    Left,     // pick the card to the left
    Right,    // pick the card to the right
    Up,       // pick the line above, on the dev screen
    Down,     // pick the line below, on the dev screen
    Card1,    // take the first card
    Card2,    // take the second card
    Card3,    // take the third card
    Restart,  // start again
    Mute,     // turn the sound off or on
    Dev,      // bring up the dev screen, or take it down
    Choose,   // as Confirm, but never at a run's end, which Confirm alone
              // leaves, as Space does
    Other,    // any other key, which still counts as a press
};
