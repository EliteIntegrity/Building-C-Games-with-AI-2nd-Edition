#pragma once
#include "Catalog.h"
#include "Fight.h"
#include "Perk.h"

namespace rules
{

// The five perks' rules, each in this one place, as Perk.h and Fight.h give
// them. The hero has the perks of each find that isn't broken and each
// piece of Gear in play, and perks of one kind add up their amounts. MapSight
// is the one that does nothing in a fight: the map it reaches further on
// arrives in Chapter 16

// The sum of the amounts of the hero's perks of this kind
int perkAmount(const FightState& state, const Catalog& catalog,
               PerkKind kind);

// Whether the hero has at least one perk of this kind
bool hasPerk(const FightState& state, const Catalog& catalog, PerkKind kind);

// How much more one hit from this attacker on this target deals in the
// Dark, as it lands: DARK_EXTRA_DAMAGE for an enemy's hit on the hero, unless
// the hero has IgnoreDarkDamage, and for a hit the hero makes, on whoever it
// lands on, the amounts of the hero's DarkHitsHarder perks. Out of the Dark,
// 0. Each is HERO or an enemy's place
int darkExtra(const FightState& state, const Catalog& catalog, int attacker,
              int target);

// Whether the hero sees intentions in full in the Dim, as in the Bright,
// which SeeIntentionsInDim gives
bool seesInFullInDim(const FightState& state, const Catalog& catalog);

// The place in the hero's finds of the one that keeps the hero at 1 health
// when a hit or a Bleed would take the last: the first with SurviveOnce
// that isn't broken. -1 if there's none
int savingFind(const FightState& state, const Catalog& catalog);

}
