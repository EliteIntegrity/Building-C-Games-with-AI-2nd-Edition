#pragma once
#include <cstddef>   // std::size_t, for places in the hand and the fight
#include <string>    // std::string, for labels and text
#include <vector>    // std::vector, for lines of text
#include <SDL3/SDL.h>

namespace game
{

// The drawing that the debug screens share, in SDL's debug text: colors,
// text, boxes and buttons, and where the pieces of a fight go. Everything is
// in game units. FightDraw.h draws a fight with these, FightChoice the
// choice before it, and ProblemList its pages of lines

// The colors: the text; the headings, and whatever can't be used now; the
// face of a card or a button, and of one that's pressed, picked up or
// chosen; an enemy's face; and the edge of whatever can be clicked now,
// which is also the color of what an enemy will do next
constexpr SDL_Color TEXT = {230, 220, 200, SDL_ALPHA_OPAQUE};
constexpr SDL_Color DIM = {140, 134, 124, SDL_ALPHA_OPAQUE};
constexpr SDL_Color FACE = {72, 60, 44, SDL_ALPHA_OPAQUE};
constexpr SDL_Color FACE_LIFTED = {112, 94, 66, SDL_ALPHA_OPAQUE};
constexpr SDL_Color PANEL = {36, 38, 50, SDL_ALPHA_OPAQUE};
constexpr SDL_Color EDGE = {200, 168, 104, SDL_ALPHA_OPAQUE};

// The sizes SDL's debug text is drawn at: 2 times its own, as most text
// is, or its own, for what wouldn't fit otherwise
constexpr float SMALL = 2.0f;
constexpr float TINY = 1.0f;
constexpr float LARGE = 4.0f;

// The left edge of the text, the right edge of the enemies, the space
// between enemies, and between cards, and the top of a screen's heading
constexpr float LEFT = 64.0f;
constexpr float RIGHT = 1216.0f;
constexpr float GAP = 16.0f;
constexpr float HEADING_TOP = 32.0f;

// Where the button goes: End Turn, or New Fight once the fight is over
constexpr SDL_FRect BUTTON_AREA = {992.0f, 412.0f, 224.0f, 64.0f};

// Where the button that opens the fight's log goes, above that one
constexpr SDL_FRect LOG_BUTTON_AREA = {992.0f, 332.0f, 224.0f, 56.0f};

// The usual width of an enemy's box, and how many have room in a row at
// that width. More share the room those take, in narrower boxes
constexpr float ENEMY_WIDTH = 256.0f;
constexpr std::size_t ROOMY_ENEMIES = 3;

// Where a page of lines starts, under the title, and where it ends, the
// space from one line to the next, and how many characters fit on a line
constexpr float PAGE_TOP = 104.0f;
constexpr float PAGE_BOTTOM = 680.0f;
constexpr float LINE_HEIGHT = 24.0f;
constexpr std::size_t PAGE_CHARACTERS = 72;

// Sets the color for what the renderer draws next
void setColor(SDL_Renderer* renderer, const SDL_Color& color);

// Draws a line of debug text at this scale, with its top-left corner at
// x, y
void drawText(SDL_Renderer* renderer, float x, float y, float scale,
              const std::string& text);

// How wide a line of debug text is at this scale
float textWidth(const std::string& text, float scale);

// How many characters of debug text fit in this width at this scale
std::size_t charactersIn(float width, float scale);

// How tall a line of debug text is at this scale, without the space
// between lines
float textHeight(float scale);

// Draws a box with this face, and an edge this many units thick
void drawBox(SDL_Renderer* renderer, const SDL_FRect& box,
             const SDL_Color& face, const SDL_Color& edge, int thickness);

// Text with a capital at its start, as a name on its own is shown, such as
// "Left Drip Bat"
std::string capitalized(std::string text);

// Where the enemy at this place goes, in a row of this many, from the
// right-hand end: at ENEMY_WIDTH in a row of up to ROOMY_ENEMIES, and in
// a longer one narrower, sharing the room that ROOMY_ENEMIES take
SDL_FRect enemyArea(std::size_t place, std::size_t count);

// Where the card at this place in a hand of this many goes, a little higher
// when it's picked up. Up to five cards have room to spare, and more share
// the hand's width
SDL_FRect cardArea(std::size_t place, std::size_t count, bool pickedUp);

// Whether a point is in this area
bool isIn(float x, float y, const SDL_FRect& area);

// Text broken into lines of at most this many characters, between words. A
// word too long for a line has one to itself, broken where it must be
std::vector<std::string> wrapText(const std::string& text,
                                  std::size_t characters);

// Items, such as "Might 2", joined with commas into lines of at most this
// many characters, never breaking an item between lines
std::vector<std::string> packItems(const std::vector<std::string>& items,
                                   std::size_t characters);

// The scale a line of text is drawn at to fit in this width: SMALL when it
// fits, or else TINY. Text that doesn't fit even then is cut, and ends with
// "..."
float fitScale(std::string& text, float width);

// Draws a title at the top, in large letters, where a fight's heading goes
void drawTitle(SDL_Renderer* renderer, const std::string& title);

// Draws a line of small text at this height, from the left edge of the
// page, in the text's color, or dim
void drawLine(SDL_Renderer* renderer, float y, const std::string& text,
              bool dim);

// Draws a button in this area with this label, at this scale: with a bright
// edge when it can be clicked, and a lighter face while it's pressed
void drawButton(SDL_Renderer* renderer, const SDL_FRect& area,
                const std::string& label, bool allowed, bool pressed,
                float scale = SMALL);

// Draws one of a row of options in this area with this label: the chosen
// one with a lighter face and a thick edge, and any with a lighter face
// while it's pressed
void drawOption(SDL_Renderer* renderer, const SDL_FRect& area,
                const std::string& label, bool chosen, bool pressed);

}
