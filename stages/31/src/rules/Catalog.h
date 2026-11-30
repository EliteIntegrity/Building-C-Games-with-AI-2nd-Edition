// The catalog: every definition in the game, by id, as content loads
// them from the data files.
#pragma once
#include <map>       // std::map, which keeps the same order everywhere
#include <string>    // std::string, for ids
#include "Card.h"
#include "Enemy.h"
#include "Find.h"
#include "Outcome.h"

namespace rules
{

// Every definition in the game, by id. A program loads it from the data
// files with content, and hands it to the rules, and tests may make their
// own. It uses std::map because std::unordered_map visits its entries in a
// different order on different computers
struct Catalog
{
    std::map<std::string, CardDef> cards;
    std::map<std::string, EnemyDef> enemies;
    std::map<std::string, FindDef> finds;

    // From Chapter 16: the fights, hard fights and bosses a run's places
    // are against, and the discoveries it may come upon
    std::map<std::string, EncounterDef> encounters;
    std::map<std::string, DiscoveryDef> discoveries;

    // The card with this id, or nullptr if there isn't one
    const CardDef* findCard(const std::string& id) const;

    // The definition with this id, or nullptr if there isn't one
    const EnemyDef* findEnemy(const std::string& id) const;

    // The find with this id, or nullptr if there isn't one
    const FindDef* findFind(const std::string& id) const;

    // From Chapter 16: the encounter with this id, or nullptr if there
    // isn't one
    const EncounterDef* findEncounter(const std::string& id) const;

    // From Chapter 16: the discovery with this id, or nullptr if there
    // isn't one
    const DiscoveryDef* findDiscovery(const std::string& id) const;
};

}
