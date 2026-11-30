#include "StarterFight.h"
#include "Catalog.h"

namespace rules
{

FightSetup starterFight(std::uint32_t seed)
{
    FightSetup setup;
    setup.enemies = {"pale_crawler"};
    setup.deck = starterDeck();
    setup.seed = seed;
    return setup;
}

}
