#pragma once
#include <string>    // std::string, for card and enemy ids
#include <vector>    // std::vector, for decks and piles
#include "rules/Catalog.h"
#include "rules/Fight.h"

// The starting catalog, plus a dummy with 20 health that never moves
rules::Catalog testCatalog();

// A deck of one card, this many times
std::vector<std::string> copies(const std::string& id, int count);

// A setup with this deck, drawn in its order, against these enemies
rules::FightSetup setupWith(const std::vector<std::string>& deck,
                            const std::vector<std::string>& enemies =
                                {"dummy"});

// The ids of the cards in a pile, in order
std::vector<std::string> idsOf(const std::vector<rules::Card>& pile);

// The last event of this kind, or nullptr if there hasn't been one
const rules::Event* lastEvent(const rules::Fight& fight,
                              rules::EventKind kind);
