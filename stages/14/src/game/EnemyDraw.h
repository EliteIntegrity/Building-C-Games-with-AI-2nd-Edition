#pragma once
#include <cstddef>   // std::size_t, for an enemy's place
#include <vector>    // std::vector, for the events and the enemies shown
#include <SDL3/SDL.h>
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/View.h"

namespace game
{

// How DebugFight draws the row of enemies, in SDL's debug text, where
// DebugDraw.h puts them. It was in FightDraw.h until the parts of each
// intention's number made that too long. An enemy is drawn from the View,
// so nothing the lamp hides can be drawn by mistake, and its name and its
// moves come from the catalog

// The places in the View of the enemies that have a box in the row, from
// left to right, where enemyArea() puts them: every enemy while there are
// no more than ROOMY_ENEMIES, the dead too, and in a fight with more, as
// one with enemies called into it can have, only the living
std::vector<std::size_t> enemiesShown(const rules::FightView& view);

// Which enemies, by their place in the View, have arrived since your last
// turn ended: those called in during the enemies' turn just gone or this
// turn, and in the first turn, any called in as the fight began. The
// events say so, as Arrived
std::vector<bool> newArrivals(const std::vector<rules::Event>& events,
                              std::size_t enemies);

// Draws the enemy at this place in the View: its name, as
// rules::enemyName() gives it, as in "Left Drip Bat", its health, its
// Guard, what the lamp lets you see of what it will do in the enemies'
// turn, or that it won't act, and its statuses. Under what the lamp shows
// of the move come, in tiny text, its name, where the lamp shows it in
// full, and the parts of its number, as intentionParts() gives them, such
// as "Swoop 3 + Might 2", and then how many times an attack lands, when
// it's more than once. Its edge is thick when the
// picked-up card can be played at it, and it's dimmed once it's dead. A box
// narrower than ENEMY_WIDTH has its text tiny. One that has just arrived,
// as newArrivals() says, has a tab on its top edge that says so, while it's
// alive. Once the fight is over, it shows no more of what it would do
void drawEnemy(SDL_Renderer* renderer, const SDL_FRect& area,
               const rules::FightView& view, std::size_t place,
               const rules::Catalog& catalog, bool target, bool arrived);

}
