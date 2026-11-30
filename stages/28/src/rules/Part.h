// The parts a number is made of, from Chapter 14, so that every number
// the rules work out explains itself.
#pragma once
#include <string>    // std::string, for the id of a Perk part's find or card
#include "Status.h"

namespace rules
{

// From Chapter 14: the kinds of part that a number the rules work out is made
// of, so that every number explains itself. A hit's damage, the Guard an
// effect gives, and the health a Bleed takes are each worked out once, by the
// rules, as Fight.h says, and come with their parts, so no screen has to
// work them out again. A number's parts always add up to it, and they always
// come in one fixed order: the order of their kinds here, the Status parts
// among them in the order of STATUSES, and the Perk parts in the order the
// hero has the perks. A part is there only when it changes the number, so
// none is 0 but a Base part, which a hit or a Guard always has
enum class PartKind
{
    // The effect's own amount: one time of the Damage or Guard effect, as
    // the data gives it. A hit's parts and a Guard's start with it, even
    // when it's 0. A Bleed's damage has none
    Base,

    // What a status adds or takes away, with the status: for a hit, the
    // attacker's Might, its points; the attacker's Shaken, -SHAKEN_LESS;
    // and the target's Exposed, EXPOSED_MORE. For a Guard, the giver's
    // Footing, its points. For the health a Bleed takes, its holder's
    // Bleed, its points, which is that number's only part
    Status,

    // The Dark's extra damage, DARK_EXTRA_DAMAGE, on a hit an enemy makes on
    // the hero in the Dark. There's none when the hero has
    // IgnoreDarkDamage, which keeps it off altogether
    Dark,

    // What one of the hero's DarkHitsHarder perks adds to a hit the hero
    // makes in the Dark: the perk's amount, with the id of the find or the
    // Gear card that has it. There's one for each such perk the hero has,
    // in the order the hero has them: first the finds', in the order of the
    // hero's finds, and then the Gear's, in the order it was put in play,
    // each one's perks in its definition's order
    Perk,

    // What keeps a hit from dealing less than 0. It's there only when the
    // parts before it add up to less than 0, and it's what brings them back
    // up to 0, so it's last, and its amount is above 0
    Floor,

    // From Chapter 27's first balance round, the health the cold takes from
    // the hero as a turn from COLD_TURN on starts, in View.h, as Fight.h
    // says: that number's only part, as a Bleed's Status part is its own,
    // so no other kind comes with it, and it's after Floor, whose number
    // the contract holds as it was
    Cold,
};

// One part of a number: what kind of part it is, how much it adds, below 0
// for what it takes away, and for a Status or a Perk part, what it comes from
struct Part
{
    PartKind kind = PartKind::Base;
    int amount = 0;

    // For a Status part, the status. Might for every other kind, as it
    // starts
    Status status = Status::Might;

    // For a Perk part, the id of the find or the Gear card that has the
    // perk. Empty for every other kind
    std::string id;

    bool operator==(const Part&) const = default;
};

}
