#pragma once
#include <string>    // std::string, for the name
#include "Catalog.h"
#include "View.h"

namespace rules
{

// What the player calls the enemy at this place in a fight's View: its
// name in the catalog, or its id if the catalog doesn't have it, and which
// one it is when another enemy there, alive or dead, has the same id. Two
// are the left one and the right one, as in "left Drip Bat", and more are
// numbered from the left, as in "Drip Bat 3". A place with no enemy is
// "Enemy" and the place, as in "Enemy 5"
std::string enemyName(const FightView& view, int place,
                      const Catalog& catalog);

}
