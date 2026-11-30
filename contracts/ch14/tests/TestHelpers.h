#pragma once
#include <string>    // std::string, for card and enemy ids
#include <vector>    // std::vector, for decks and piles
#include "rules/Catalog.h"
#include "rules/Fight.h"

// The catalog the data files hold. A test fails at once if they have
// problems
rules::Catalog starterCatalog();

// The deck a run starts with, from the data files
std::vector<std::string> starterDeck();

// The starting catalog, plus a dummy with 20 health that never moves
rules::Catalog testCatalog();

// A deck of one card, this many times
std::vector<std::string> copies(const std::string& id, int count);

// A setup with this deck, kept in its order, against these enemies
rules::FightSetup setupWith(const std::vector<std::string>& deck,
                            const std::vector<std::string>& enemies =
                                {"dummy"});

// The first fight of a run: the starting deck, shuffled with seed 42,
// against a Pale Crawler
rules::FightSetup firstFight();

// The ids of the cards in a pile, in order
std::vector<std::string> idsOf(const std::vector<rules::Card>& pile);

// The last event of this kind, or nullptr if there hasn't been one
const rules::Event* lastEvent(const rules::Fight& fight,
                              rules::EventKind kind);

// Plays a fight the simplest way. It plays the first card in the hand that
// it can, on the first living enemy if the card needs one, and when it
// can't play anything, it ends the turn. It stops when the fight is over,
// or after 200 choices
void playSimply(rules::Fight& fight);
