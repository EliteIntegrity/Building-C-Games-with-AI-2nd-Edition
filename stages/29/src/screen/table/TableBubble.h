// How the card table draws an enemy's next move, in the box the layout puts
// it in.
#pragma once
#include <cstddef>   // std::size_t, for an enemy's place
#include <vector>    // std::vector, for the lines of its parts
#include "TableDraw.h"
#include "TableLayout.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// From the look survey's seams: the box an enemy's next move goes in, as
// the layout puts it, and where its rows go inside it, which the layout
// found room for, so the bubble is drawn where it's told, and the layout
// never draws it. From the look survey's Job 3, the box is the whole
// bubble, over the creature's name: its body, as deep as its rows, and
// under that, as far down as the box reaches, its tail
struct BubbleBox
{
    draw::Box plate;     // the whole bubble, its tail too, which pointing
                         // at explains
    draw::Box caption;   // its caption's row, "Next move" or "Now"
    draw::Box words;     // its words' row: its kind and number, as "Attack
                         // 6", or "Done", with room for an icon beside them
    int partsTop = 0;    // where the lines of its move's name and parts
                         // start
    int left = 0;        // the left edge of its text
    int width = 0;       // how wide its text can be
    std::vector<PartLine> lines;   // the lines of its parts there's room
                                   // for, from Part 5's review
    bool hits = false;   // whether it says how many times it hits, under
                         // them
};

// From Part 5's review: what the next move of the enemy at this place says
// under its kind, as its box must find room for: nothing once it has
// moved, or where there's no plate or the lamp hides its move. From the
// look survey's Job 3, while it makes its move, what it said before
NextMove nextMoveOf(const Scene& scene, std::size_t place);

// Draws what the lamp shows of what the enemy at this place will do, in
// the box it goes in, this strong, in thousandths, as its name is: from the
// look survey's Job 3, in a rounded bubble, darker than the cave, edged in
// chalk dashes, with its tail down to the creature, as the first build's
// was. It's captioned "Next move", and says its kind and number in words,
// with an icon beside them, in its kind's color, or "Hidden" in the Dark
// and "Won't act", each with its own icon; under them, its move's name and
// parts, in Tiny spans, and how many times an attack lands, on the lines
// the layout found room for. While the enemy makes its move, it's
// captioned "Now", and its edge is whole, in its kind's color. Once it's
// made, it says "Done", with no bubble
void drawNextMove(draw::Canvas& canvas, const Scene& scene,
                  std::size_t place, const BubbleBox& box, int strength);

}
