#include "StatusRules.h"

namespace rules
{

int hitWithStatuses(int amount, const StatusPoints& attacker,
                    const StatusPoints& target)
{
    // Might counts for each point. Shaken and Exposed are the same whatever
    // their points, which only say how many turns they last
    int dealt = amount + attacker.might;
    if (attacker.shaken > 0)
    {
        dealt -= SHAKEN_LESS;
    }
    if (target.exposed > 0)
    {
        dealt += EXPOSED_MORE;
    }
    return dealt;
}

int guardWithFooting(int amount, const StatusPoints& giver)
{
    return amount + giver.footing;
}

int bleedLoss(const StatusPoints& holder)
{
    return holder.bleed;
}

StatusPoints afterTurnEnd(StatusPoints holder)
{
    holder.bleed /= 2;
    if (holder.shaken > 0)
    {
        --holder.shaken;
    }
    if (holder.exposed > 0)
    {
        --holder.exposed;
    }
    return holder;
}

}
