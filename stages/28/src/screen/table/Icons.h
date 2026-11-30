// The card table's icons, drawn with the canvas's lines and boxes: the
// Guard's, a chip for each status, and pips.
#pragma once
#include "rules/Status.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// The card table's icons, drawn with the canvas's lines and boxes in the
// palette's colors: the Guard's shield, a chip for each status, and the
// pips of the Light and Stamina. From playtest 7, an intention has no icon
// of its own, since its words say its kind, as "Attack 6" does, and the
// three claw marks beside them said nothing a player could read

// Draws the shield of Guard in this box, which should be square
void drawGuardIcon(draw::Canvas& canvas, const draw::Box& box);

// Draws a status's chip in this box: from playtest 7, a swatch of the
// status's color, and beside it its name and points, in its color, as in
// "Bleed 3", as chipWords() says them
void drawStatusChip(draw::Canvas& canvas, const draw::Box& box,
                    rules::Status status, int points);

// Draws a row of pips in this box, this many of them, the first so many
// lit in this color and the rest dark, for the Light and Stamina
void drawPips(draw::Canvas& canvas, const draw::Box& box, int count,
              int lit, draw::Color color);

}
