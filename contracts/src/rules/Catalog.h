#pragma once
#include <map>       // std::map, which keeps the same order everywhere
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for the starting deck
#include "Card.h"
#include "Enemy.h"

namespace rules
{

// Every definition in the game, by id. It uses std::map because
// std::unordered_map visits its entries in a different order on
// different computers
struct Catalog
{
    std::map<std::string, CardDef> cards;
    std::map<std::string, EnemyDef> enemies;

    // The definition with this id, or nullptr if there isn't one
    const CardDef* findCard(const std::string& id) const;
    const EnemyDef* findEnemy(const std::string& id) const;
};

// The starting cards and the Pale Crawler, made in code. Chapter 8 moves
// them into data files
Catalog starterCatalog();

// The ten cards a run starts with: 4 Pick Swing, 4 Brace and 2 Trim the
// Wick
std::vector<std::string> starterDeck();

}
