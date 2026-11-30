// needsTarget(), whether a card is played at an enemy, as Card.h says.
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
