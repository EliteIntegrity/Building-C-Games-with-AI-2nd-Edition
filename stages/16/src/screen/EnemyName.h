#pragma once
#include <string>    // std::string, for the name
#include "rules/Catalog.h"
#include "rules/View.h"

namespace screen
{

// What the player calls the enemy at this place in a fight's View: its
// name in the catalog, or its id if the catalog doesn't have it, and which
// one it is when another enemy there, alive or dead, has the same id. Two
// are the left one and the right one, as in "left Drip Bat", and more are
// numbered from the left, as in "Drip Bat 3". A place with no enemy is
// "Enemy" and the place, as in "Enemy 5". It's made from the View and the
// catalog alone, since naming an enemy is the screens' job, and it was the
// rules' until Chapter 15
std::string enemyName(const rules::FightView& view, int place,
                      const rules::Catalog& catalog);

}
