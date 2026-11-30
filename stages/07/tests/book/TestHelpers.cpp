#include "TestHelpers.h"

using namespace rules;

FightSetup setupWith(const std::vector<std::string>& deck)
{
    return setupWith(deck, {"dummy"});
}

FightSetup firstFight(std::uint32_t seed)
{
    FightSetup setup = firstFight();
    setup.seed = seed;
    return setup;
}
