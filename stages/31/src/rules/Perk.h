// The vocabulary's perks: the rules a find or a piece of Gear changes
// while the hero has it.
#pragma once

namespace rules
{

// The rules a find or a piece of Gear changes for as long as the hero has
// it, instead of acting at a moment: the design's fixed list. The hero has
// a find's perks while the find isn't broken, and a piece of Gear's while
// it's in play. Perks of one kind add up their amounts, so two Night Eyes
// in play make the hero's hits deal 4 more in the Dark
enum class PerkKind
{
    // The Dark's extra damage, DARK_EXTRA_DAMAGE, doesn't hit the hero
    IgnoreDarkDamage,

    // In the Dark, each hit the hero makes deals the perk's amount more
    DarkHitsHarder,

    // In the Dim, intentions show in full, as in the Bright
    SeeIntentionsInDim,

    // The map shows the perk's amount more levels ahead, from Chapter 16.
    // It does nothing in a fight
    MapSight,

    // The first time the hero's health would reach 0, it's left at 1
    // instead, and the find breaks. Only a find can have it, since a piece
    // of Gear can't break
    SurviveOnce,
};

// One rule a find or a piece of Gear changes
struct Perk
{
    PerkKind kind = PerkKind::IgnoreDarkDamage;
    int amount = 0;   // for DarkHitsHarder and MapSight. The others have
                      // none, and it's 0

    bool operator==(const Perk&) const = default;
};

}
