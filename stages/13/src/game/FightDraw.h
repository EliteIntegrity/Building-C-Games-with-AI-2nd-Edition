#pragma once
#include <cstddef>   // std::size_t, for an enemy's place
#include <string>    // std::string, for the note
#include <vector>    // std::vector, for the events
#include <SDL3/SDL.h>
#include "rules/Card.h"
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/View.h"

namespace game
{

// How DebugFight draws a fight, in SDL's debug text, with the pieces where
// DebugDraw.h puts them. A fight is drawn from its View, so nothing the
// lamp hides can be drawn by mistake, and what's printed on a card or a
// find comes from the catalog

// Draws the heading: the turn, or how the fight ended. It never shows the
// fight's seed, because anyone with the seed could deal the deck from it
// and know the draw pile's order, which the View keeps secret
void drawHeading(SDL_Renderer* renderer, const rules::FightView& view);

// Draws what you have, a line each: your health, Guard, Stamina, Light and
// statuses, your finds, with the broken ones marked, the Gear in play, and
// the cards used up
void drawHero(SDL_Renderer* renderer, const rules::FightView& view,
              const rules::Catalog& catalog);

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
// turn, or that it won't act, and its statuses. Its edge is thick when the
// picked-up card can be played at it, and it's dimmed once it's dead. A
// box narrower than ENEMY_WIDTH has its text tiny. One that has just
// arrived, as newArrivals() says, has a tab on its top edge that says so,
// while it's alive. Once the fight is over, it shows no more of what it
// would do
void drawEnemy(SDL_Renderer* renderer, const SDL_FRect& area,
               const rules::FightView& view, std::size_t place,
               const rules::Catalog& catalog, bool target, bool arrived);

// Draws a card from the hand: its name, its text and its cost. A text too
// long for the card is drawn smaller. Its edge is bright when it can be
// played, and its face lighter while it's lifted, which is while it's
// pressed or picked up
void drawCard(SDL_Renderer* renderer, const SDL_FRect& area,
              const rules::Card& card, const rules::Catalog& catalog,
              bool canPlay, bool lifted);

// Draws the latest events under a heading, the oldest first
void drawEvents(SDL_Renderer* renderer,
                const std::vector<rules::Event>& events,
                const rules::FightView& view, const rules::Catalog& catalog);

// Draws a line under the events, such as where the fight was saved. An
// empty note draws nothing
void drawNote(SDL_Renderer* renderer, const std::string& note);

}
