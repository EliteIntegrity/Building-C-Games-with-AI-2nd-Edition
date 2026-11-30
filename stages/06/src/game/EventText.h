#pragma once
#include <string>    // std::string, for the text
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/Fight.h"

namespace game
{

// What an event says in the list of what happened, such as "You play Pick
// Swing at the Pale Crawler", with the names from the catalog. The fight's
// state says which enemy is at each place
std::string eventText(const rules::Event& event,
                      const rules::FightState& state,
                      const rules::Catalog& catalog);

}
