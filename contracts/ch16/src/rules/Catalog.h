#pragma once
#include <map>       // std::map, which keeps the same order everywhere
#include <string>    // std::string, for ids
#include "Card.h"
#include "Enemy.h"
#include "Find.h"
#include "Outcome.h"

namespace rules
{

// Every definition in the game, by id. The content part fills it from the
// data files. It uses std::map because std::unordered_map visits its
// entries in a different order on different computers
struct Catalog
{
    std::map<std::string, CardDef> cards;
    std::map<std::string, EnemyDef> enemies;
    std::map<std::string, FindDef> finds;
    std::map<std::string, EncounterDef> encounters;
    std::map<std::string, DiscoveryDef> discoveries;

    // The definition with this id, or nullptr if there isn't one
    const CardDef* findCard(const std::string& id) const;
    const EnemyDef* findEnemy(const std::string& id) const;
    const FindDef* findFind(const std::string& id) const;
    const EncounterDef* findEncounter(const std::string& id) const;
    const DiscoveryDef* findDiscovery(const std::string& id) const;
};

}
