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
// for DebugFight, and the pages of lines that ProblemList shows.
// Everything is in game units, and a fight is drawn from its View, so
// nothing the lamp hides can be drawn by mistake

// Where the button goes: End Turn, or New Fight once the fight is over
constexpr SDL_FRect BUTTON_AREA = {992.0f, 400.0f, 224.0f, 64.0f};

// Where a page of lines starts, under the title, and where it ends, the
// space from one line to the next, and how many characters fit on a line
constexpr float PAGE_TOP = 104.0f;
constexpr float PAGE_BOTTOM = 680.0f;
constexpr float LINE_HEIGHT = 24.0f;
constexpr std::size_t PAGE_CHARACTERS = 72;

// Where the enemy at this place goes, in a row of this many
SDL_FRect enemyArea(std::size_t place, std::size_t count);

// Where the button for the fight at this place goes, in the choice of this
// many fights, which stand in a row across the middle
SDL_FRect choiceArea(std::size_t place, std::size_t count);

// Where the card at this place in the hand goes, a little higher when it's
// picked up
SDL_FRect cardArea(std::size_t place, bool pickedUp);

// Whether a point is in this area
bool isIn(float x, float y, const SDL_FRect& area);

// Text broken into lines of at most this many characters, between words. A
// word too long for a line has one to itself, broken where it must be
std::vector<std::string> wrapText(const std::string& text,
                                  std::size_t characters);

// Draws a title at the top, in large letters, where a fight's heading goes
void drawTitle(SDL_Renderer* renderer, const std::string& title);

// Draws a line of small text at this height, from the left edge of the
// page, in the text's color, or dim
void drawLine(SDL_Renderer* renderer, float y, const std::string& text,
              bool dim);

// Draws the heading: the turn, or how the fight ended. It never shows the
// fight's seed, because anyone with the seed could deal the deck from it
// and know the draw pile's order, which the View keeps secret
void drawHeading(SDL_Renderer* renderer, const rules::FightView& view);

// Draws your health, Guard, Stamina and Light
void drawHero(SDL_Renderer* renderer, const rules::FightView& view);

// Draws the enemy at this place in the View: its name, as
// rules::enemyName() gives it, as in "Left Drip Bat", its health and
// Guard, and what the lamp lets you see of its next move. Its edge is thick
// when the picked-up card can be played at it, and it's dimmed once it's
// dead
void drawEnemy(SDL_Renderer* renderer, const SDL_FRect& area,
               const rules::FightView& view, std::size_t place,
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

// Draws a button in this area with this label: with a bright edge when it
// can be clicked, and a lighter face while it's pressed
void drawButton(SDL_Renderer* renderer, const SDL_FRect& area,
                const std::string& label, bool allowed, bool pressed);

}
