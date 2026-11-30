#pragma once
#include <string>    // std::string, for wheres and notes
#include <vector>    // std::vector, for the problems, effects and notes
#include <nlohmann/json.hpp>
#include "Json.h"
#include "Load.h"
#include "rules/Catalog.h"
#include "rules/Effect.h"

namespace content
{

// Reads cards.json's list of cards into the catalog, adding each card's
// problems in the file's order. A card with problems goes in too, since
// the catalog is handed over only when there are none
void readCards(const Parsed& file, rules::Catalog& catalog,
               std::vector<Problem>& problems);

// Reads enemies.json's list of enemies into the catalog, adding each
// enemy's problems in the file's order. An enemy with problems goes in
// too, as a card does
void readEnemies(const Parsed& file, rules::Catalog& catalog,
                 std::vector<Problem>& problems);

// Reads tuning.json's object, adding its problems. The starting deck is
// checked against the ids of the cards in cards.json's list, unless
// cards.json isn't a list, when cards is nullptr
Tuning readTuning(const Parsed& file, const nlohmann::json* cards,
                  std::vector<Problem>& problems);

// Reads the effects in a card's list of effects or, when onMove, a move's,
// noting what's wrong with each after where and its place, as in
// "effect 2: " when where is "". The list is nullptr when there isn't one
// to read. Returns whether the list and every effect in it are fine
bool readEffects(const nlohmann::json* list, const std::string& where,
                 bool onMove, std::vector<rules::Effect>& effects,
                 std::vector<std::string>& notes);

}
