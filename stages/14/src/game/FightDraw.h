#pragma once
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
// find comes from the catalog. The row of enemies is drawn as EnemyDraw.h
// says

// Draws the heading: the turn, or how the fight ended. It never shows the
// fight's seed, because anyone with the seed could deal the deck from it
// and know the draw pile's order, which the View keeps secret. Only the dev
// screen shows it
void drawHeading(SDL_Renderer* renderer, const rules::FightView& view);

// Draws what you have, a line each: your health, Guard, Stamina, Light and
// statuses, your finds, with the broken ones marked, the Gear in play, and
// the cards used up
void drawHero(SDL_Renderer* renderer, const rules::FightView& view,
              const rules::Catalog& catalog);

// Draws a card from the hand: its name, its text and its cost. A text too
// long for the card is drawn smaller. Its edge is bright when it can be
// played, and its face lighter while it's lifted, which is while it's
// pressed or picked up
void drawCard(SDL_Renderer* renderer, const SDL_FRect& area,
              const rules::Card& card, const rules::Catalog& catalog,
              bool canPlay, bool lifted);

// Draws the latest events under a heading, the oldest first. The fight's
// log has them all, with every number explained
void drawEvents(SDL_Renderer* renderer,
                const std::vector<rules::Event>& events,
                const rules::FightView& view, const rules::Catalog& catalog);

// Draws a line under the events, such as where the fight was saved. An
// empty note draws nothing
void drawNote(SDL_Renderer* renderer, const std::string& note);

}
