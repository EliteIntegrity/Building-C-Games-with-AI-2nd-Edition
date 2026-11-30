#pragma once
#include <cstddef>   // std::size_t, for places in the hand and the fight
#include <string>    // std::string, for labels and notes
#include <vector>    // std::vector, for the events
#include <SDL3/SDL.h>
#include "rules/Card.h"
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/View.h"

namespace game
{

// Where the fight's pieces go and how they're drawn, in SDL's debug text,
// for DebugFight. Everything is in game units, and drawn from the View, so
// nothing the lamp hides can be drawn by mistake

// Where the button goes: End Turn, or New Fight once the fight is over
constexpr SDL_FRect BUTTON_AREA = {992.0f, 400.0f, 224.0f, 64.0f};

// Where the enemy at this place goes, in a row of this many
SDL_FRect enemyArea(std::size_t place, std::size_t count);

// Where the card at this place in the hand goes, a little higher when it's
// picked up
SDL_FRect cardArea(std::size_t place, bool pickedUp);

// Whether a point is in this area
bool isIn(float x, float y, const SDL_FRect& area);

// Draws the heading: the turn, or how the fight ended. It never shows the
// fight's seed, because anyone with the seed could deal the deck from it
// and know the draw pile's order, which the View keeps secret
void drawHeading(SDL_Renderer* renderer, const rules::FightView& view);

// Draws your health, Guard, Stamina and Light
void drawHero(SDL_Renderer* renderer, const rules::FightView& view);

// Draws an enemy: its name, health and Guard, and what the lamp lets you
// see of its next move. Its edge is thick when the picked-up card can be
// played at it, and it's dimmed once it's dead
void drawEnemy(SDL_Renderer* renderer, const SDL_FRect& area,
               const rules::EnemyView& enemy, rules::Visibility seen,
               const rules::Catalog& catalog, bool target);

// Draws a card from the hand: its name, its text and its cost. Its edge is
// bright when it can be played, and its face lighter while it's lifted,
// which is while it's pressed or picked up
void drawCard(SDL_Renderer* renderer, const SDL_FRect& area,
              const rules::Card& card, const rules::Catalog& catalog,
              bool canPlay, bool lifted);

// Draws the latest events under a heading, the oldest first
void drawEvents(SDL_Renderer* renderer,
                const std::vector<rules::Event>& events,
                const rules::FightView& view, const rules::Catalog& catalog);

// Draws a line under the events, such as where the fight's record was
// saved. An empty note draws nothing
void drawNote(SDL_Renderer* renderer, const std::string& note);

// Draws the button with this label: with a bright edge when it can be
// clicked, and a lighter face while it's pressed
void drawButton(SDL_Renderer* renderer, const std::string& label,
                bool allowed, bool pressed);

}
