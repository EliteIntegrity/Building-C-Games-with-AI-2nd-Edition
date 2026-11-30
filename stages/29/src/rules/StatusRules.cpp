// What each status does to a hit or a Guard, and how it changes as a turn
// ends, as StatusRules.h says.
#include "StatusRules.h"

namespace rules
{

namespace
{

// A Status part of this amount, for this status
Part statusPart(Status status, int amount)
{
    return Part{PartKind::Status, amount, status};
}

}

std::vector<Part> hitStatusParts(const StatusPoints& attacker,
                                 const StatusPoints& target)
{
    // Might counts for each point. Shaken and Exposed are the same whatever
    // their points, which only say how many turns they last
    std::vector<Part> parts;
    if (attacker.might != 0)
    {
        parts.push_back(statusPart(Status::Might, attacker.might));
    }
    if (attacker.shaken > 0)
    {
        parts.push_back(statusPart(Status::Shaken, -SHAKEN_LESS));
    }
    if (target.exposed > 0)
    {
        parts.push_back(statusPart(Status::Exposed, EXPOSED_MORE));
    }
    return parts;
}

std::vector<Part> guardStatusParts(const StatusPoints& giver)
{
    if (giver.footing == 0)
    {
        return {};
    }
    return {statusPart(Status::Footing, giver.footing)};
}

std::vector<Part> bleedParts(const StatusPoints& holder)
{
    return {statusPart(Status::Bleed, holder.bleed)};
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
