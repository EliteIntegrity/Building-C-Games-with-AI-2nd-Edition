// From the look survey's Job 2: how big each creature is drawn on the card
// table, as the first build's table of sizes has it, and which ones fly.
#pragma once
#include <string>   // std::string, for a creature's id
#include <vector>   // std::vector, for the creatures in a row
#include "screen/draw/Canvas.h"

namespace screen::table
{

// From the look survey's Job 2: each creature is drawn at a size of its own,
// as the first build drew it, rather than by its health: a Drip Bat small,
// the Swarm Mother large and The Unlit the largest, with the caver, 162
// tall, for comparison. A creature's size is the side of the square its
// picture is drawn in, on the front of the row; and how much of that
// square's height, from its feet, its painting fills, in thousandths, so
// its name can sit close over its head, as the painting's own shape is

// How far above the floor a creature that flies is drawn, on the front of
// the row
constexpr int FLIGHT = 66;

// The side of the square the creature with this id is drawn in, on the
// front of the row, or the size any other enemy is drawn at
int creatureSide(const std::string& id);

// How much of its square's height, from its feet, the creature with this id
// fills, in thousandths, or any other enemy's share
int creatureHeight(const std::string& id);

// Whether the creature with this id flies, so it's drawn FLIGHT above the
// floor: the Drip Bat and the Wick Moth
bool creatureFlies(const std::string& id);

// Whether the creature with this id has a size of its own, as every one in
// the data does, rather than the size any other enemy is drawn at
bool hasOwnSize(const std::string& id);

// How a creature stands in the row: the square its picture is drawn in,
// how far down the screen the top of what's painted of it is, its head,
// and whether it stands further back
struct Stance
{
    draw::Box square;
    int head = 0;
    bool back = false;
};

// How each of these creatures, by their ids, stands in the row, each with
// its middle this far across: at its own size, standing on the floor, or
// FLIGHT above it if it flies. When the row is crowded, so that two side by
// side would come nearer than FIGURE_GAP, every second one, from the
// second, stands further back, BACK_RISE higher and BACK_SCALE as big, as
// TableLayout.h says; and if even then two would, every one is drawn
// smaller alike, a hundredth at a time, until none would
std::vector<Stance> stances(const std::vector<std::string>& row,
                            const std::vector<int>& middles);

}
