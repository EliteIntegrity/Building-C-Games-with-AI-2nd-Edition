#pragma once
#include <string>    // std::string, for the text
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/View.h"

namespace game
{

// What an event says in the list of what happened, such as "You play Pick
// Swing at the left Drip Bat", with the names from the catalog. The View
// says which enemy is at each place, and each is called what
// rules::enemyName() calls it, as the enemies' boxes are
std::string eventText(const rules::Event& event, const rules::FightView& view,
                      const rules::Catalog& catalog);

}
