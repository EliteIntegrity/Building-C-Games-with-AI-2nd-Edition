// What pointing at something on the table explains, or a long press on
// it.
#pragma once
#include <string>    // std::string, for a tip's words
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/Status.h"
#include "rules/View.h"
#include "screen/draw/Canvas.h"
#include "words/Journal.h"

namespace screen::table
{

// What pointing at something on the table explains, or a long press on
// it: an enemy's intention, someone's status, a find, a piece of Gear, the
// lamp's Light, the caver's Guard, Stamina or health. Nothing on the table
// needs hovering, since a finger can't hover: a long press shows the same

// Something on the table that can be explained, and where it is
struct Tip
{
    // The kinds of thing that can be explained
    enum class Kind
    {
        None,
        Intention,   // the intention of the enemy at place
        Status,      // a status of the enemy at place, or with HERO, yours
        MoreStatuses,   // from Part 5's review: the statuses of the enemy
                        // at place, or with HERO yours, from status on,
                        // that the row under its feet has no room for,
                        // which its "+2" chip stands for
        Find,        // your find at place
        Gear,        // the Gear in play at place
        Light,
        Guard,       // your Guard
        Stamina,
        Health,      // your health
    };

    Kind kind = Kind::None;
    int place = rules::HERO;
    rules::Status status = rules::Status::Might;
    draw::Box box;    // where it is on the table
    draw::Box near;   // what the tip goes beside: the enemy's whole panel
                      // for what's on it, and the box itself for the rest

    bool operator==(const Tip&) const = default;
};

// The words that explain it, from the View, which says what the lamp lets
// you see, and the catalog, which names everything, such as "The Pale
// Crawler's Bite will hit you for 6. Your Guard takes it first." From
// Chapter 28 they're the words part's, as Words.h gives them, and an
// intention's are said with this Field Journal, so a move it has seen says
// what it does
std::string tipText(const Tip& tip, const rules::FightView& view,
                    const rules::Catalog& catalog,
                    const words::Journal& journal = words::Journal{});

// Draws a tip's words in a box of their own, over everything, just above
// the box it explains, or below it when there's no room above, and always
// on the screen
void drawTip(draw::Canvas& canvas, const std::string& text,
             const draw::Box& near);

}
