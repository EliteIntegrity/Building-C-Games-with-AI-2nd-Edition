// From playtest 4: the kinds of blow that cross the card table, each drawn
// as what it is, from the card or the move that struck it.
#pragma once
#include <string>    // std::string, for the ids of cards, moves and enemies
#include "Timings.h"
#include "rules/Event.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// From playtest 4: the kinds of blow, each drawn as what it is, rather than
// one streak for them all. Which kind a card or a move strikes is said in
// BlowKinds.cpp, by its id, and how each is drawn in BlowShapes.cpp
enum class BlowKind
{
    Swing,    // a pick, a crowbar or a blade swung overhead, in an arc
    Hammer,   // a hammer, or a heavy body, brought down on what it strikes
    Thrown,   // a rock, or gravel, thrown in an arc and tumbling
    Stab,     // a knife, a chisel, a hook or a sting thrust straight in
    Blast,    // a charge or a burst of gas, a spark that bursts as it lands
    Bite,     // jaws that close on what they strike
    Claw,     // claws, pincers or a saw, raking it in three marks
    Swoop,    // a wing's dive, down and up into what it strikes
    Lash,     // a tail, a tongue or a whip, cracking as it lands
    Cry,      // a shriek or a glare, rings that cross the table
};

// The kind of blow of a card, the caver's, by its id: a mended card's is
// its card's, as "pick_swing_mended" swings as "pick_swing" does. A card
// not named in BlowKinds.cpp swings
BlowKind cardBlow(const std::string& card);

// The kind of blow of an enemy's move, by the enemy's id and the move's: a
// move named for that enemy first, as the Silt Crab's Snap is a pincer's,
// and then any enemy's move of that id, as every Bite bites. A move not
// named in BlowKinds.cpp claws
BlowKind moveBlow(const std::string& enemy, const std::string& move);

// How a blow crosses the table: from the one who strikes it to what it
// strikes, the caver at its chest, and from the look survey's seams, a
// creature at the middle of what's painted of it, in the color of whose
// blow it is; and from the look survey's seams, whether the caver struck
// it, with one of its tools, which alone strike sparks
struct BlowPath
{
    draw::Point from;
    draw::Point to;
    draw::Color color;
    bool byCaver = false;
};

// Draws a blow of this kind this many thousandths of the way through its
// crossing, which ends as it lands, as blowProgress() in TableDraw.h says
void drawBlowShape(draw::Canvas& canvas, BlowKind kind,
                   const BlowPath& path, int crossing);

// Draws the mark a blow of this kind leaves where it landed, this many
// thousandths of the way through IMPACT, after which it's gone
void drawBlowMark(draw::Canvas& canvas, BlowKind kind, const BlowPath& path,
                  int after);

}
