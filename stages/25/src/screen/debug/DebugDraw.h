// The drawing the debug screens share, through a Canvas: where their
// pieces go, and the boxes, buttons and lines of text they're made of.
#pragma once
#include <cstddef>   // std::size_t, for how many characters fit
#include <string>    // std::string, for labels and text
#include <vector>    // std::vector, for lines of text
#include "screen/Palette.h"
#include "screen/draw/Canvas.h"

namespace screen::debug
{

// The drawing that the debug screens share, through a Canvas: where their
// pieces go, and the boxes, buttons and lines of text they're made of, in
// game units, in the colors of screen/Palette.h, which every screen
// shares, each page on the cave's color, unlit. FightChoice draws the
// choice of a practice fight with these, FightLog a fight's log,
// DevScreen the dev screen and ProblemList its pages of lines. A fight
// itself is drawn by the card table, in ../table

// The left edge of the text, its right edge, the space between things,
// and the top of a screen's title
constexpr int LEFT = 64;
constexpr int RIGHT = 1216;
constexpr int GAP = 16;
constexpr int TITLE_TOP = 16;

// Where a page of lines starts, under the title, and where it ends, the
// step from one line to the next, and how wide a line can be
constexpr int PAGE_TOP = 104;
constexpr int PAGE_BOTTOM = 680;
constexpr int LINE_HEIGHT = 24;
constexpr int PAGE_WIDTH = RIGHT - LEFT;

// The unit of the screen that a point of SDL's, in game units with
// fractions, falls in
draw::Point pointAt(float x, float y);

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

// Draws a button in this area with this label, at this size, in the middle,
// as every button is drawn, from playtest 4, in screen/Buttons.h: raised
// when it can be clicked, pushed in while it's pressed, and dim when it
// can't be
void drawButton(draw::Canvas& canvas, const draw::Box& area,
                const std::string& label, bool allowed, bool pressed,
                draw::TextSize size = draw::TextSize::Medium);

// Draws one of a row of options in this area with this label, at this
// size, in the middle: the chosen one with a lighter face and a thick
// edge, and any with a lighter face while it's pressed
void drawOption(draw::Canvas& canvas, const draw::Box& area,
                const std::string& label, bool chosen, bool pressed,
                draw::TextSize size = draw::TextSize::Medium);

}
