#include "Amounts.h"
#include <algorithm>   // std::max, so a hit never deals less than 0
#include <cstddef>     // std::size_t, for an enemy's place
#include "PerkRules.h"
#include "StatusRules.h"

namespace rules
{

bool conditionHolds(const Effect& effect, int light)
{
    switch (effect.condition)
    {
    case Condition::Always:
        return true;
    case Condition::InDark:
        return light == 0;
    case Condition::NotDark:
        return light > 0;
    case Condition::LightAtLeast:
        return light >= effect.conditionAmount;
    case Condition::LightAtMost:
        return light <= effect.conditionAmount;
    case Condition::LightIs:
        return light == effect.conditionAmount;
    }
    return false;
}

const StatusPoints& statusesOf(const FightState& state, int who)
{
    if (who == HERO)
    {
        return state.statuses;
    }
    return state.enemies[static_cast<std::size_t>(who)].statuses;
}

int hitDamage(const FightState& state, const Catalog& catalog, int amount,
              int attacker, int target)
{
    // It's all added up first, and only then kept from going below 0
    const int dealt = hitWithStatuses(amount, statusesOf(state, attacker),
                                      statusesOf(state, target)) +
                      darkExtra(state, catalog, attacker, target);
    return std::max(dealt, 0);
}

int guardGiven(const FightState& state, int amount, int giver)
{
    return guardWithFooting(amount, statusesOf(state, giver));
}

}
