// The words the runner's show command gives each thing it shows, from
// the end of Chapter 26: the words the screens' tips and cards give it.
#pragma once
#include <string>    // std::string, for the words
#include "rules/Catalog.h"
#include "rules/Card.h"
#include "rules/Find.h"
#include "rules/RunView.h"
#include "rules/Status.h"
#include "rules/View.h"

namespace runner
{

// The words a player reads in the game, made here from the Views and the
// catalog alone, as the screens make them. The runner may not use the
// screens, so these say what screen/table/Tips.cpp, screen/EnemyName.cpp,
// screen/PartText.cpp and the run's screens say, word for word, and our
// tests in tests/engine/ShowTests.cpp hold them to the screens' own tips

// What the player calls the enemy at this place in a fight, alone, as
// its box names it, such as "left Drip Bat", as screen::enemyName() does
std::string enemyName(const rules::FightView& view, int place,
                      const rules::Catalog& catalog);

// The enemy at this place as a sentence names it, such as "the left Drip
// Bat", with a capital at a sentence's start, as screen::theEnemy() does
std::string theEnemy(const rules::FightView& view, int place,
                     const rules::Catalog& catalog,
                     bool startsSentence = false);

// What the enemy at this place will do, as far as the lamp shows it, as
// its intention's tip says, such as "The Pale Crawler's Bite will hit you
// for 6. Your Guard takes it first."
std::string intentionWords(const rules::FightView& view, int place,
                           const rules::Catalog& catalog);

// What a status does to its holder, you or an enemy, as its tip says, such
// as "Might 2: each hit you make deals 2 more damage, for the whole fight."
std::string statusWords(rules::Status status, int points, bool hero);

// A find, as its tip says: its name, what's printed on it, and whether it
// has broken
std::string findWords(const rules::Find& find, const rules::Catalog& catalog);

// A piece of Gear in play, as its tip says
std::string gearWords(const rules::Card& card, const rules::Catalog& catalog);

// The Light, and what it lets you see, as the lamp's tip says
std::string lightWords(const rules::FightView& view);

// Your Guard, your Stamina and your health in a fight, as their tips say
std::string guardWords(const rules::FightView& view);
std::string staminaWords(const rules::FightView& view);
std::string healthWords(const rules::FightView& view);

// A card's name, from the catalog, or its id if the catalog hasn't it
std::string cardName(const std::string& id, const rules::Catalog& catalog);

// A find's name, from the catalog, or its id if the catalog hasn't it
std::string findName(const std::string& id, const rules::Catalog& catalog);

// A card as its face shows it: its name, cost, kind and keywords, and its
// text, as in "Pick Swing: 1 Stamina, Attack. Deal 6 damage."
std::string cardWords(const std::string& id, const rules::Catalog& catalog);

// The zone a level is in, as the map says it, as in "the upper caves", or
// below the last level, "the bottom of the cave"
std::string zoneName(int level);

// A place's kind as the map labels it, as in "Hard fight", or "?" where the
// lamplight doesn't reach
std::string placeLabel(const rules::PlaceView& place);

}
