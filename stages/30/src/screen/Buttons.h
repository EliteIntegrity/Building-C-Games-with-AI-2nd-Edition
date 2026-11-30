// How every screen draws a button, from playtest 4: one look, in the
// palette, with a look of its own for each state a button can be in.
#pragma once
#include <string>    // std::string, for a button's label
#include "screen/draw/Canvas.h"

namespace screen
{

// The states a button can be in, each drawn with a look of its own
enum class ButtonState
{
    Ready,         // it can be clicked: leather with a brass edge, raised
    Pointed,       // the pointer is on it: lit by the lamp, brighter edged
    Pressed,       // a press is on it: pushed in, darker, its words lower
    Unavailable,   // it can't be clicked now: flat and dark, its words dim
    Chosen,        // from Part 6's look check, the one chosen of a few, so
                   // it can't be chosen again: raised, lit by the lamp, its
                   // edge bright brass, but with no glow, since nothing
                   // points at it
};

// The state of a button that can be clicked or not, is pressed or not, and
// is pointed at or not. A button that can't be clicked is Unavailable,
// however it's pressed or pointed at, and a press is shown over pointing.
// A screen draws a button Chosen itself, as the settings draw their pace
ButtonState buttonState(bool allowed, bool pressed, bool pointed);

// Draws a button in this box with this label in the middle, at this size,
// in the state it's in. It's drawn inside the box, but for its shadow,
// which falls a few units below it, and the lamp's glow round a button
// pointed at, a few units outside it
void drawButton(draw::Canvas& canvas, const draw::Box& box,
                const std::string& label, draw::TextSize size,
                ButtonState state);

}
