// The helpers for our tests of the fanned hand on the card table, from
// Chapter 28: where a point of a turned card lands, whether a turned card
// covers a point, worked out apart from the table's own sums, and the lines
// of a card's name among what drawCard() drew.
#pragma once
#include <cmath>       // std::cos, std::sin and std::abs, for turned cards
#include <cstddef>     // std::size_t, for counts and places
#include <string>      // std::string, for a card's cost
#include <vector>      // std::vector, for the calls
#include "rules/Catalog.h"
#include "screen/table/TableLayout.h"
#include "../../contracts/RecordingCanvas.h"

using screen::draw::Box;
using screen::draw::Call;
using screen::draw::CallKind;
using screen::draw::RecordingCanvas;
using screen::draw::Weight;

// Where a point of a card in this box lands, dx across and dy down from the
// box's middle before it's turned, once it's turned by this many
// thousandths of a radian about that middle, clockwise, worked out here
// apart from the table's own sums
inline void land(const Box& box, int turn, double dx, double dy, double& x,
                 double& y)
{
    const double radians = static_cast<double>(turn) / 1000.0;
    x = box.x + box.width / 2 + dx * std::cos(radians) -
        dy * std::sin(radians);
    y = box.y + box.height / 2 + dx * std::sin(radians) +
        dy * std::cos(radians);
}

// Whether a card in this box, turned so, covers the point
inline bool covers(const Box& box, int turn, double x, double y)
{
    const double radians = static_cast<double>(turn) / 1000.0;
    const double dx = x - (box.x + box.width / 2);
    const double dy = y - (box.y + box.height / 2);
    const double across = dx * std::cos(radians) + dy * std::sin(radians);
    const double down = -dx * std::sin(radians) + dy * std::cos(radians);
    return std::abs(across) < box.width / 2.0 &&
           std::abs(down) < box.height / 2.0;
}

// Whether any card in a hand of this many but the one at this place covers
// the point, as each rests in the fan
inline bool othersCover(std::size_t place, std::size_t count, double x,
                        double y)
{
    for (std::size_t other = 0; other < count; ++other)
    {
        if (other != place &&
            covers(screen::table::cardBox(other, count, false),
                   screen::table::cardTurn(other, count), x, y))
        {
            return true;
        }
    }
    return false;
}

// The lines of a card's name among the calls drawCard() made to draw it,
// in order: one, or two when one won't hold it, in SemiBold, as its cost
// and its kind are too
inline std::vector<Call> nameLines(const RecordingCanvas& canvas,
                                   const rules::CardDef& def)
{
    std::vector<Call> lines;
    for (const Call& call : canvas.callsOf(CallKind::Text))
    {
        const bool kind = call.text == "Attack" || call.text == "Skill" ||
                          call.text == "Gear";
        const bool cost = call.text == std::to_string(def.cost);
        if (call.weight == Weight::SemiBold && !kind && !cost &&
            def.name.find(call.text) != std::string::npos)
        {
            lines.push_back(call);
        }
    }
    return lines;
}
