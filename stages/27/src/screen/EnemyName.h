// What the player calls each enemy in a fight, on its box and in a
// sentence, as in "the left Drip Bat".
#pragma once
#include <string>    // std::string, for the name
#include "rules/Catalog.h"
#include "rules/View.h"

namespace screen
{

// What the player calls the enemy at this place in a fight's View, as its
// name stands alone, on its box: its name in the catalog, or its id if the
// catalog doesn't have it, and which one it is when another enemy there,
// alive or dead, has the same id. Two are the left one and the right one,
// as in "left Drip Bat", and more are numbered from the left, as in "Drip
// Bat 3". A name that brings its own "The", as The Unlit's does, keeps it
// while it's the only one of its kind, and a left, a right or a number
// takes its place, as in "left Lamp Thief" for two of The Lamp Thief. A
// place with no enemy is "Enemy" and the place, as in "Enemy 5". It's
// made from the View and the catalog alone, since naming an enemy is the
// screens' job, and it was the rules' until Chapter 15
std::string enemyName(const rules::FightView& view, int place,
                      const rules::Catalog& catalog);

// The enemy at this place as a sentence names it, with "the" before
// enemyName()'s name, as in "the left Drip Bat", but never twice, so The
// Unlit is "the Unlit". At a sentence's start, its "The" has a capital, as
// in "The Unlit's Snuff"
std::string theEnemy(const rules::FightView& view, int place,
                     const rules::Catalog& catalog,
                     bool startsSentence = false);

}
