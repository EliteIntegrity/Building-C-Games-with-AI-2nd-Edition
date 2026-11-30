#pragma once

namespace rules
{

// The rule changes a find or a Gear card can make, for as long as the hero
// has it. Unlike a trigger, a perk doesn't act at a moment; the rules
// check for it where it matters. A new perk is always a decision
enum class PerkKind
{
    IgnoreDarkDamage,    // the Dark's extra damage doesn't hit the hero
    DarkHitsHarder,      // the hero's hits deal amount more in the Dark
    SeeIntentionsInDim,  // in the Dim, intentions still show in full
    MapSight,            // the map shows amount more levels, from Ch 16
    SurviveOnce,         // once, a killing blow leaves the hero on amount
                         // health instead, and the find breaks
};

// One rule change, with the amount the kind uses, if any
struct Perk
{
    PerkKind kind = PerkKind::IgnoreDarkDamage;
    int amount = 0;
};

}
