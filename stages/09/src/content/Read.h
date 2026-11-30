#pragma once
#include <optional>  // std::optional, for an effect with a problem
#include <set>       // std::set, for the cards' ids as written
#include <string>    // std::string, for ids, wheres and notes
#include <vector>    // std::vector, for the problems and notes
#include <nlohmann/json.hpp>
#include "Json.h"
#include "Load.h"
#include "rules/Catalog.h"
#include "rules/Effect.h"

namespace content
{

// Reads cards.json's list of cards into the catalog, adding each card's
// problems in the file's order, and returns the cards' ids as they're
// written, when they're text, for the starting deck to name
std::set<std::string> readCards(const Parsed& file, rules::Catalog& catalog,
                                std::vector<Problem>& problems);

// Reads enemies.json's list of enemies into the catalog, adding each
// enemy's problems in the file's order
void readEnemies(const Parsed& file, rules::Catalog& catalog,
                 std::vector<Problem>& problems);

// Reads tuning.json's object, adding its problems. The starting deck is
// checked against the cards' ids as written, unless cards.json isn't a
// list, when cardIds is nullptr
Tuning readTuning(const Parsed& file, const std::set<std::string>* cardIds,
                  std::vector<Problem>& problems);

// Reads one effect of a card or, when onMove, of an enemy's move, noting
// what's wrong with it after its where, such as "effect 2: ". Returns the
// effect, or nothing if anything is wrong with it
std::optional<rules::Effect> readEffect(const nlohmann::json& value,
                                        const std::string& where, bool onMove,
                                        std::vector<std::string>& notes);

}
