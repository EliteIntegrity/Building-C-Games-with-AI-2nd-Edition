#pragma once
#include "Catalog.h"
#include "Effect.h"
#include "Fight.h"
#include "Status.h"

namespace rules
{

// What an effect comes to as things are now, as Fight.h counts it, so the
// steps a fight is made of and the numbers its intentions show agree

// Whether the effect's condition holds at this Light, as Effect.h says
bool conditionHolds(const Effect& effect, int light);

// The statuses of the hero, or of the enemy at this place
const StatusPoints& statusesOf(const FightState& state, int who);

// What one hit of this amount, from this attacker, deals this target before
// Guard: with the statuses and the Dark's extra counted, and never less
// than 0. Each is HERO or an enemy's place
int hitDamage(const FightState& state, const Catalog& catalog, int amount,
              int attacker, int target);

// The Guard that one time of a Guard effect of this amount gives, from this
// giver, HERO or an enemy's place
int guardGiven(const FightState& state, int amount, int giver);

}
