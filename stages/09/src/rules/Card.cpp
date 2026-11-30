#include "Card.h"

namespace rules
{

bool needsTarget(const CardDef& card)
{
    for (const Effect& effect : card.effects)
    {
        if (effect.target == Target::Chosen)
        {
            return true;
        }
    }
    return false;
}

}
