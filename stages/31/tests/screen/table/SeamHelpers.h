// The helpers for our tests of the look survey's seams, where its four
// jobs' work on the card table meets: a fight in practice or a run, the
// table drawn on a recording canvas, and where a line of text it drew is.
#pragma once
#include <cstdlib>   // std::abs, for how near a point is
#include <string>    // std::string, for texts and ids
#include <vector>    // std::vector, for decks and calls
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableLayout.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

namespace seams
{

namespace table = screen::table;
using namespace screen::draw;
using screen::table::CardTable;

// A time for the tests to start at
constexpr table::Ms START = 1000;

// A hand of two Pick Swings and three Braces, in that order
inline const std::vector<std::string> SWINGS_AND_BRACES = {
    "pick_swing", "pick_swing", "brace", "brace", "brace"};

// Where the bar along the top ends
constexpr int BAR_FOOT = 52;

// What the first turn's help says
inline const std::string PLAY_HELP =
    "Click a card to pick it up, or drag it to play it.";
inline const std::string NEXT_HELP =
    "Over each enemy is the move it makes when you end your turn.";

// The middle of a box
inline Point middle(const Box& box)
{
    return {box.x + box.width / 2, box.y + box.height / 2};
}

// Whether two boxes share any unit
inline bool overlap(const Box& a, const Box& b)
{
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}

// The box a line of text drawn by this call covers, as the recording
// canvas measures it, placed in its box as its Align says
inline Box inkOf(const RecordingCanvas& canvas, const Call& call)
{
    const int wide = canvas.lineWidth(call.text, call.size, call.weight);
    int x = call.box.x;
    if (call.align == Align::Center)
    {
        x += (call.box.width - wide) / 2;
    }
    else if (call.align == Align::Right)
    {
        x += call.box.width - wide;
    }
    const int tall = canvas.lineHeight(call.size);
    return {x, call.box.y + (call.box.height - tall) / 2, wide, tall};
}

// The table drawn at this time, on a recording canvas
inline RecordingCanvas drawn(CardTable& on, const rules::Fight& fight,
                             table::Ms now = START)
{
    RecordingCanvas canvas;
    on.draw(canvas, fight, "", now);
    return canvas;
}

// A fight against these enemies, at this Light, in practice, where Undo
// is, or in a run
inline rules::Fight fightOf(const std::vector<std::string>& foes,
                            int light = 6, bool practice = true)
{
    rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, foes);
    setup.light = light;
    setup.takeBacks = practice;
    return rules::Fight(realData().catalog, setup);
}

}
