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

    // The card with this id, or nullptr if there isn't one
    const CardDef* findCard(const std::string& id) const;

    // The definition with this id, or nullptr if there isn't one
    const EnemyDef* findEnemy(const std::string& id) const;
};

// Pick Swing, Brace, Trim the Wick and the Pale Crawler, made in code.
// Chapter 8 moves them all into data files
Catalog starterCatalog();

// The design's starting deck, as card ids: 4 Pick Swing, then 4 Brace, then
// 2 Trim the Wick. A fight shuffles it, so this order is only where the
// shuffle starts
std::vector<std::string> starterDeck();

}
