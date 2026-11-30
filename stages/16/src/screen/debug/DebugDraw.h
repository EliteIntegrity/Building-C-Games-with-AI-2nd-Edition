#pragma once
#include <cstddef>   // std::size_t, for places in the hand and the fight
#include <string>    // std::string, for labels and text
#include <vector>    // std::vector, for lines of text
#include "screen/draw/Canvas.h"

namespace screen::debug
{

// The drawing that the debug screens share, through a Canvas: their colors,
// where the pieces of a fight go, and the boxes, buttons and lines of text
// they're made of, in game units. FightScreen draws a fight with these,
// FightChoice the choice before it, FightLog its log, DevScreen the dev
// screen and ProblemList its pages of lines. They're the game's screens
// until the card table and the run's screens arrive, in ../table and ../run

// The colors: the text; the headings, and whatever can't be used now; the
// face of a card or a button, and of one that's pressed, picked up or
// chosen; an enemy's face; and the edge of whatever can be clicked now,
// which is also the color of what an enemy will do next
constexpr draw::Color TEXT = {230, 220, 200};
constexpr draw::Color DIM = {140, 134, 124};
constexpr draw::Color FACE = {72, 60, 44};
constexpr draw::Color FACE_LIFTED = {112, 94, 66};
constexpr draw::Color PANEL = {36, 38, 50};
constexpr draw::Color EDGE = {200, 168, 104};

// The cave behind a fight, which the lamp lights, so it dims and closes in
// as the Light falls, while what's drawn over it stays as it is
constexpr draw::Color CAVE = {46, 38, 30};

// The left edge of the text, the right edge of the enemies, the space
// between enemies, and between cards, and the top of a screen's title
constexpr int LEFT = 64;
constexpr int RIGHT = 1216;
constexpr int GAP = 16;
constexpr int TITLE_TOP = 16;

// Where the button goes: End Turn, or New Fight once the fight is over
constexpr draw::Box BUTTON_AREA = {992, 412, 224, 64};

// Where the button that opens the fight's log goes, above that one
constexpr draw::Box LOG_BUTTON_AREA = {992, 332, 224, 56};

// The usual width of an enemy's box, and how many have room in a row at
// that width. More share the room those take, in narrower boxes
constexpr int ENEMY_WIDTH = 256;
constexpr std::size_t ROOMY_ENEMIES = 3;

// Where a page of lines starts, under the title, and where it ends, the
// step from one line to the next, and how wide a line can be
constexpr int PAGE_TOP = 104;
constexpr int PAGE_BOTTOM = 680;
constexpr int LINE_HEIGHT = 24;
constexpr int PAGE_WIDTH = RIGHT - LEFT;

// Text with a capital at its start, as a name on its own is shown, such as
// "Left Drip Bat"
std::string capitalized(std::string text);

// Where the enemy at this place goes, in a row of this many, from the
// right-hand end: at ENEMY_WIDTH in a row of up to ROOMY_ENEMIES, and in a
// longer one narrower, sharing the room that ROOMY_ENEMIES take
draw::Box enemyArea(std::size_t place, std::size_t count);

// Where the card at this place in a hand of this many goes, a little higher
// when it's picked up. Up to five cards have room to spare, and more share
// the hand's width
draw::Box cardArea(std::size_t place, std::size_t count, bool pickedUp);

// The unit of the screen that a point of SDL's, in game units with
// fractions, falls in
draw::Point pointAt(float x, float y);

// Items, such as "Might 2", joined with commas into lines no wider than
// this at this size, never breaking an item between lines. An item too
// wide for a line has one to itself
std::vector<std::string> packItems(const draw::Canvas& canvas,
                                   const std::vector<std::string>& items,
                                   int width, draw::TextSize size);

// The size a line of text is drawn at to fit in this width: Small when it
// fits, or else Tiny. Text that doesn't fit even then is cut, and ends with
// "..."
draw::TextSize fitSize(const draw::Canvas& canvas, std::string& text,
                       int width);

// How many characters fit in this width at this size, for lines whose
// characters line up in columns, as the dev screen's event lines do. Roboto
// Mono's characters are all as wide as each other, as the recording
// canvas's are, so a column is as wide as any one character
std::size_t charactersIn(const draw::Canvas& canvas, int width,
                         draw::TextSize size);

// Draws a box with this face, and an edge this many units thick
void drawBox(draw::Canvas& canvas, const draw::Box& box, draw::Color face,
             draw::Color edge, int thickness);

// Draws a line of text with its top-left corner here, in a box as wide as
// the text and as tall as its line
void drawTextAt(draw::Canvas& canvas, const std::string& text, int x, int y,
                draw::TextSize size, draw::Color color,
                draw::Weight weight = draw::Weight::Light);

// Draws a title at the top, in Huge text, where a fight's heading goes
void drawTitle(draw::Canvas& canvas, const std::string& title,
               draw::Color color = TEXT);

// Draws a line of Small text at this height, from the left edge of the
// page, in the text's color, or dim
void drawLine(draw::Canvas& canvas, int y, const std::string& text,
              bool dim);

// Draws a button in this area with this label, at this size, in the middle:
// with a bright edge when it can be clicked, and a lighter face while it's
// pressed
void drawButton(draw::Canvas& canvas, const draw::Box& area,
                const std::string& label, bool allowed, bool pressed,
                draw::TextSize size = draw::TextSize::Medium);

// Draws one of a row of options in this area with this label: the chosen
// one with a lighter face and a thick edge, and any with a lighter face
// while it's pressed
void drawOption(draw::Canvas& canvas, const draw::Box& area,
                const std::string& label, bool chosen, bool pressed);

}
