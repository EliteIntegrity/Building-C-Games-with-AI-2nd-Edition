// The card table's icons, drawn with the canvas's lines and boxes: the
// Guard's, a chip for each status, pips, and from the look survey's Job 3,
// the icon beside an enemy's next move.
#pragma once
#include "rules/Enemy.h"
#include "rules/Status.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// The card table's icons, drawn with the canvas's lines and boxes in the
// palette's colors: the Guard's shield, a chip for each status, Stamina's
// pips, and from the look survey's Job 3, the icon
// beside an enemy's next move. From playtest 7 to Job 3, an intention had
// no icon, since its words say its kind, as "Attack 6" does, and the three
// claw marks once beside them said nothing a player could read. The
// owner's note on the look survey asked for one again, as the first
// build's bubble had, beside the words, never in place of them

// Draws the shield of Guard in this box, which should be square: the Guard
// someone has now, in lines
void drawGuardIcon(draw::Canvas& canvas, const draw::Box& box);

// Draws a status's chip in this box: from playtest 7, a swatch of the
// status's color, and beside it its name and points, in its color, as in
// "Bleed 3", as chipWords() says them
void drawStatusChip(draw::Canvas& canvas, const draw::Box& box,
                    rules::Status status, int points);

// Draws a row of pips in this box, this many of them, the first so many
// lit in this color and the rest dark, for Stamina. From the look survey's
// Job 4, the lamp draws the Light's pips its own way, in TableLamp.cpp
void drawPips(draw::Canvas& canvas, const draw::Box& box, int count,
              int lit, draw::Color color);

// From the look survey's Job 3: what the icon beside an enemy's next move
// shows, as the first build's bubble did, each filled, never in lines, so
// none is ever taken for a blow, nor the Guard's beside what it will gain
// for the shield of the Guard it has now
enum class MoveIcon
{
    Attack,    // a blade, pointing up to the right
    Guard,     // a filled shield with a plus on it: Guard to come
    Trick,     // a star of eight points
    Hidden,    // a ring with a question mark in it, beside "Hidden"
    WontAct,   // two bars, as a pause, beside "Won't act"
};

// From the look survey's Job 3: the icon of a kind of move
MoveIcon moveIcon(rules::MoveKind kind);

// From the look survey's Job 3: draws a next move's icon in this box,
// which should be square, in this color, faded as the color is
void drawMoveIcon(draw::Canvas& canvas, MoveIcon icon, const draw::Box& box,
                  draw::Color color);

// From the look survey's Job 3: draws a stroke from one point to another,
// this many units thick, with round ends, as a rounded box turned to lie
// along it, so it's drawn with no line
void drawStroke(draw::Canvas& canvas, draw::Point from, draw::Point to,
                int thickness, draw::Color color);

}
