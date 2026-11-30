#pragma once
#include <string>    // std::string, for the find or card behind a perk
#include "Status.h"

namespace rules
{

// Where one part of a number came from
enum class PartKind
{
    Base,     // the effect's own amount
    Status,   // what a status added, or took away
    Dark,     // the Dark's extra damage, on an enemy's hit on the hero
    Perk,     // what a perk added, such as Night Eyes' in the Dark
    Floor,    // what keeps the number from going below 0
};

// One part of a number the rules worked out, so the player can see where
// it came from. A number's parts always add up to it. They come in this
// order: the base, the statuses of whoever acts, then of whoever is hit,
// the Dark, the perks, and the floor last
struct Part
{
    PartKind kind = PartKind::Base;
    int amount = 0;
    Status status = Status::Might;   // for a Status part
    std::string id;                  // for a Perk part: its find or card

    bool operator==(const Part&) const = default;
};

}
