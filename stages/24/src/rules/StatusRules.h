// The five statuses' rules, each in this one place, as Status.h and Fight.h
// give them.
#pragma once
#include <vector>    // std::vector, for a number's parts
#include "Part.h"
#include "Status.h"

namespace rules
{

// The five statuses' rules, each in this one place, as Status.h and Fight.h
// give them: what Might, Shaken and Exposed do to a hit, what Footing does
// to a Guard, and how Bleed, Shaken and Exposed change as their holder's
// turn ends. What a status does to a number is the part it adds, as Part.h
// says. FightSteps carries them out, and Fight's intentions count them

// The Status parts of a hit, in the order of STATUSES: the attacker's Might,
// its points, the attacker's Shaken, -SHAKEN_LESS, and the target's Exposed,
// EXPOSED_MORE. Shaken and Exposed are the same whatever their points, which
// only say how many turns they last. Each is there only when it changes the
// hit
std::vector<Part> hitStatusParts(const StatusPoints& attacker,
                                 const StatusPoints& target);

// The Status part of the Guard that one time of a Guard effect gives: the
// giver's Footing, its points, or nothing when it has none
std::vector<Part> guardStatusParts(const StatusPoints& giver);

// The parts of the health a holder loses to its Bleed as its turn ends,
// ignoring Guard: its one Status part, the Bleed's points. It isn't a hit,
// so nothing that changes a hit changes it
std::vector<Part> bleedParts(const StatusPoints& holder);

// A living holder's statuses once its turn has ended: its Bleed halved,
// rounding down, and its Shaken and Exposed each 1 less, if they're above 0.
// Might and Footing never drop
StatusPoints afterTurnEnd(StatusPoints holder);

}
