// The words part's own names for what an event or an intention names, from
// the catalog, which Words.cpp, Told.cpp and Moves.cpp share.
#pragma once
#include <string>    // std::string, for ids and names
#include "rules/Catalog.h"
#include "rules/Status.h"
#include "rules/View.h"

namespace words
{

// The names the words part gives what a View's ids and an event's by and id
// name, as Words.h's words say them. They're the words part's own, not
// shared, so only its files include this

// The name of the move with this id of the enemy with this id, or "" if
// the catalog hasn't it
std::string moveName(const rules::Catalog& catalog, const std::string& enemy,
                     const std::string& move);

// The name of the card or the find with this id: one of the hero's finds,
// when the hero has one with it, or else a card, or a find, or the id
std::string thingName(const std::string& id, const rules::FightView& view,
                      const rules::Catalog& catalog);

// The text with a capital at its start, as a sentence starts
std::string capitalized(std::string text);

// A status's name, as the screens show it, such as "Might"
std::string statusName(rules::Status status);

}
