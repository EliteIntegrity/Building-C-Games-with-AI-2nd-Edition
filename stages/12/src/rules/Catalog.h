#pragma once
#include <map>       // std::map, which keeps the same order everywhere
#include <string>    // std::string, for ids
#include "Card.h"
#include "Enemy.h"
#include "Find.h"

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

    // The card with this id, or nullptr if there isn't one
    const CardDef* findCard(const std::string& id) const;

    // The definition with this id, or nullptr if there isn't one
    const EnemyDef* findEnemy(const std::string& id) const;

    // The find with this id, or nullptr if there isn't one
    const FindDef* findFind(const std::string& id) const;
};

}
