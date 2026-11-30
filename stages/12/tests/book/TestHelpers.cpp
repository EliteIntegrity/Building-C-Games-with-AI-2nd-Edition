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

const ChanceDef* findChance(const EnemyDef& enemy, const std::string& id)
{
    for (const ChanceDef& chance : enemy.chances)
    {
        if (chance.id == id)
        {
            return &chance;
        }
    }
    return nullptr;
}
