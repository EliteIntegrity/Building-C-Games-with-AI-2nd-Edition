// How Amounts.h works out what an effect comes to: whether its condition
// holds, and the parts of a hit and a Guard.
#include "Amounts.h"
#include <cstddef>   // std::size_t, for an enemy's place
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

int partsTotal(const std::vector<Part>& parts)
{
    int total = 0;
    for (const Part& part : parts)
    {
        total += part.amount;
    }
    return total;
}

std::vector<Part> hitParts(const FightState& state, const Catalog& catalog,
                           int amount, int attacker, int target)
{
    // It's all added up first, in the order of the parts' kinds, and only
    // then kept from going below 0
    std::vector<Part> parts = {Part{PartKind::Base, amount}};
    for (const Part& part : hitStatusParts(statusesOf(state, attacker),
                                           statusesOf(state, target)))
    {
        parts.push_back(part);
    }
    for (const Part& part : darkParts(state, catalog, attacker, target))
    {
        parts.push_back(part);
    }
    const int total = partsTotal(parts);
    if (total < 0)
    {
        parts.push_back(Part{PartKind::Floor, -total});
    }
    return parts;
}

std::vector<Part> guardParts(const FightState& state, int amount, int giver)
{
    std::vector<Part> parts = {Part{PartKind::Base, amount}};
    for (const Part& part : guardStatusParts(statusesOf(state, giver)))
    {
        parts.push_back(part);
    }
    return parts;
}

}
