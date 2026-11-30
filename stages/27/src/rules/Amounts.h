// What an effect comes to as things are now, as the parts of a hit or a
// Guard, worked out once for the steps and the intentions alike.
#pragma once
#include <vector>    // std::vector, for a number's parts
#include "Catalog.h"
#include "Effect.h"
#include "Fight.h"
#include "Part.h"
#include "Status.h"

namespace rules
{

// What an effect comes to as things are now, as Fight.h counts it, so the
// steps a fight is made of and the numbers its intentions show agree. From
// Chapter 14, a hit and a Guard come as their parts, as Part.h says, which
// are worked out here once, and what they come to is what their parts add
// up to

// Whether the effect's condition holds at this Light, as Effect.h says
bool conditionHolds(const Effect& effect, int light);

// The statuses of the hero, or of the enemy at this place
const StatusPoints& statusesOf(const FightState& state, int who);

// What these parts add up to
int partsTotal(const std::vector<Part>& parts);

// The parts of one hit of this amount, from this attacker, on this target,
// before Guard, as Part.h gives them: its Base part, this amount; the
// statuses' parts; the Dark's part or the perks'; and last, when those add
// up to less than 0, the Floor part that brings them up to 0, since a hit
// never deals less. Each is HERO or an enemy's place
std::vector<Part> hitParts(const FightState& state, const Catalog& catalog,
                           int amount, int attacker, int target);

// The parts of the Guard that one time of a Guard effect of this amount
// gives, from this giver, HERO or an enemy's place: its Base part, this
// amount, and the giver's Footing
std::vector<Part> guardParts(const FightState& state, int amount, int giver);

}
