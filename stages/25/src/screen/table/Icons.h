// The card table's icons, drawn with the canvas's lines and boxes: the
// intentions', the Guard's and a chip for each status.
#pragma once
#include "rules/Enemy.h"
#include "rules/Status.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// The card table's icons, drawn with the canvas's lines and boxes in the
// palette's colors until the art arrives: one for each kind of intention,
// one for what the Dark hides and one for an enemy that won't act, and a
// chip for each status

// What an intention's icon shows
enum class IntentionIcon
{
    Attack,    // claw marks, in damage's red
    Guard,     // a shield, in Guard's blue
    Trick,     // a spark, in a trick's lime
    Hidden,    // a question mark, dim: the Dark hides the move
    WontAct,   // a dash, dim: it won't act
};

// The icon for a kind of move
IntentionIcon iconOf(rules::MoveKind kind);

// Draws an intention's icon in this box, which should be square, at this
// many thousandths of its full strength, for one that fades
void drawIntentionIcon(draw::Canvas& canvas, const draw::Box& box,
                       IntentionIcon icon, int strength = 1000);

// Draws the shield of Guard in this box, which should be square
void drawGuardIcon(draw::Canvas& canvas, const draw::Box& box);

// Draws a status's chip in this box: a square in the status's color with
// the status's first letter, and its points beside it
void drawStatusChip(draw::Canvas& canvas, const draw::Box& box,
                    rules::Status status, int points);

// Draws a row of pips in this box, this many of them, the first so many
// lit in this color and the rest dark, for the Light and Stamina
void drawPips(draw::Canvas& canvas, const draw::Box& box, int count,
              int lit, draw::Color color);

}
