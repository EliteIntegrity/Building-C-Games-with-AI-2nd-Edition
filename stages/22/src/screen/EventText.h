// What an event says in the list of what happened, in words, with the names
// from the catalog.
#pragma once
#include <string>    // std::string, for the text
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/View.h"

namespace screen
{

// What an event says in the list of what happened, such as "You play Pick
// Swing at the left Drip Bat", with the names from the catalog. The View
// says which enemy is at each place, and each is called what enemyName()
// calls it, as the enemies' boxes are, with "the" before it as theEnemy()
// puts it, so The Unlit is never "the The Unlit"
std::string eventText(const rules::Event& event, const rules::FightView& view,
                      const rules::Catalog& catalog);

}
