#pragma once
#include "Status.h"

namespace rules
{

// The five statuses' rules, each in this one place, as Status.h and Fight.h
// give them: what Might, Shaken and Exposed do to a hit, what Footing does
// to a Guard, and how Bleed, Shaken and Exposed change as their holder's
// turn ends. FightSteps carries them out, and Fight's intentions count them

// A hit's damage from the amount of one time of a Damage effect, with the
// attacker's Might and Shaken and the target's Exposed counted, but nothing
// else, before it's kept from going below 0
int hitWithStatuses(int amount, const StatusPoints& attacker,
                    const StatusPoints& target);

// The Guard that one time of a Guard effect of this amount gives, with the
// giver's Footing
int guardWithFooting(int amount, const StatusPoints& giver);

// The health a holder loses to its Bleed as its turn ends, ignoring Guard.
// It isn't a hit, so nothing that changes a hit changes it
int bleedLoss(const StatusPoints& holder);

// A living holder's statuses once its turn has ended: its Bleed halved,
// rounding down, and its Shaken and Exposed each 1 less, if they're above 0.
// Might and Footing never drop
StatusPoints afterTurnEnd(StatusPoints holder);

}
