#pragma once
#include <map>       // std::map, which keeps the same order everywhere
#include <string>    // std::string, for ids
#include "Enemy.h"

namespace rules
{

// Every definition in the game, by id. It uses std::map because
// std::unordered_map visits its entries in a different order on
// different computers
struct Catalog
{
    std::map<std::string, EnemyDef> enemies;

    // The definition with this id, or nullptr if there isn't one
    const EnemyDef* findEnemy(const std::string& id) const;
};

// The Pale Crawler, made in code. Chapter 6 adds the starting cards, and
// Chapter 8 moves them all into data files
Catalog starterCatalog();

}
