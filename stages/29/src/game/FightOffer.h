// What the choice of fight offers, and how the fight chosen begins, put into
// the choice's words, since the screens may not include rules/StarterFight.h.
#pragma once
#include <string>    // std::string, for the start's line and deck ids
#include <vector>    // std::vector, for the starting deck
#include "rules/Catalog.h"
#include "rules/StarterFight.h"
#include "screen/debug/FightChoice.h"

namespace game
{

// What the choice of fight offers, and how the fight chosen begins: the
// game's fights until runs arrive, from rules/StarterFight.h, which the
// screens may not include, so the game puts them into the choice's words

// What the choice offers, from the catalog and the tuning's starting deck:
// each foe in rules::FOES, by its enemies' names, as in "2 Drip Bats"; each
// deck in rules::DECKS, with what it holds, as in "10 cards: 4 Pick Swing,
// 4 Brace, 2 Trim the Wick"; and no find, and then each find in the
// catalog, by id, with what it does, as printed on it
screen::debug::Offer fightOffer(const rules::Catalog& catalog,
                                const std::vector<std::string>& startingDeck);

// How the fight begins that these options of fightOffer()'s choose
rules::FightStart startOf(const screen::debug::Chosen& chosen,
                          const rules::Catalog& catalog);

// How a fight began, as its save says it, for the dev screen, as in "foe
// bats, deck starting, finds glowstone"
std::string startText(const rules::FightStart& start);

}
