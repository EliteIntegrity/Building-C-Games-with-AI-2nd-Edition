// How the catalog finds a card, an enemy, a find, an encounter or a
// discovery by its id, as Catalog.h says.
#include "Catalog.h"

namespace rules
{

const CardDef* Catalog::findCard(const std::string& id) const
{
    const auto found = cards.find(id);
    if (found == cards.end())
    {
        return nullptr;
    }
    return &found->second;
}

const EnemyDef* Catalog::findEnemy(const std::string& id) const
{
    const auto found = enemies.find(id);
    if (found == enemies.end())
    {
        return nullptr;
    }
    return &found->second;
}

const FindDef* Catalog::findFind(const std::string& id) const
{
    const auto found = finds.find(id);
    if (found == finds.end())
    {
        return nullptr;
    }
    return &found->second;
}

const EncounterDef* Catalog::findEncounter(const std::string& id) const
{
    const auto found = encounters.find(id);
    if (found == encounters.end())
    {
        return nullptr;
    }
    return &found->second;
}

const DiscoveryDef* Catalog::findDiscovery(const std::string& id) const
{
    const auto found = discoveries.find(id);
    if (found == discoveries.end())
    {
        return nullptr;
    }
    return &found->second;
}

}
