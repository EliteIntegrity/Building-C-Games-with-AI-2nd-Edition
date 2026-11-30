// The canvas, from Chapter 15: the drawing layer every screen draws
// through, in whole game units.
#pragma once
#include <cstdint>   // std::uint8_t, for the parts of a color
#include <string>    // std::string, for text and the names of pictures
#include <vector>    // std::vector, for spans and the lines text wraps into

// From Chapter 15: the drawing layer's canvas, which every screen draws
// through. A screen draws only through a Canvas, never with SDL itself, so
// the game can hand it the real canvas, which draws in the window with SDL
// and SDL_ttf, and a test can hand it the recording canvas, in
// tests/contracts/RecordingCanvas.h, which records what it drew, and check
// that without a window.
//
// Everything is in the game's own units: the screen is SCREEN_WIDTH by
// SCREEN_HEIGHT of them, whatever the window's size, with x across from the
// left and y down from the top, and the window scales them to fit, as the
// platform's Window does. Each call draws over what was drawn before it in
// the frame, and from Chapter 28, it can be turned, as a card in a fanned
// hand is. A canvas knows nothing about cards, fights or runs, only text,
// boxes, from Chapter 29 glows, which from the look survey's seams may add
// their light, and pictures, so this holds nothing from the rules, and
// nothing from SDL, so that the tests can include it.

namespace screen::draw
{

// How wide the screen is, in game units, as platform::GAME_WIDTH is
constexpr int SCREEN_WIDTH = 1280;

// How tall the screen is, in game units, as platform::GAME_HEIGHT is
constexpr int SCREEN_HEIGHT = 720;

// A color: its red, green and blue, each from 0 to 255, and its alpha, from
// 0, which covers nothing of what's under it, to 255, which covers all of
// it. What's drawn in a color with less than 255 is blended with what's
// under it
struct Color
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;

    bool operator==(const Color&) const = default;
};

// A point on the screen, in game units
struct Point
{
    int x = 0;
    int y = 0;

    bool operator==(const Point&) const = default;
};

// A box on the screen, in game units: its top-left corner, its width and
// its height. A box with no width or no height covers nothing
struct Box
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    // Whether the point is in the box: on its left or top edge, or between
    // its edges, but not at x + width or y + height, which belong to the
    // next box along or down, so boxes side by side never share a point
    constexpr bool contains(Point point) const
    {
        return point.x >= x && point.x < x + width && point.y >= y &&
               point.y < y + height;
    }

    bool operator==(const Box&) const = default;
};

// The whole screen, as a box
constexpr Box SCREEN = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};

// From Chapter 21: the box that a picture this many pixels wide and high is
// drawn in, when it's drawn into this box, as drawPicture() draws it: as
// big as fits inside the box at the picture's own shape, so that it's
// never stretched. One side is the box's own, and the other is the
// picture's shape at that side, rounded down. Across the box, it's in the
// middle, any odd unit left over going to its right; down the box, it
// stands on the bottom edge, as every cut-out figure stands on its
// picture's bottom edge, so a creature drawn into a box stands on the
// floor that the box's bottom is. So a picture of the box's shape fills
// it exactly: a card's picture, 1024 by 768, fills {0, 0, 144, 108}; and
// an enemy's, 1024 by 1024, drawn into {100, 50, 300, 150}, is drawn in
// {175, 50, 150, 150}, and into {100, 50, 150, 300}, in {100, 200, 150,
// 150}. A box with no width or no height, or a picture with none, gives a
// box with no width and no height at the box's top-left corner, which
// covers nothing
constexpr Box fittedBox(int pictureWidth, int pictureHeight, const Box& box)
{
    if (pictureWidth <= 0 || pictureHeight <= 0 || box.width <= 0 ||
        box.height <= 0)
    {
        return {box.x, box.y, 0, 0};
    }

    // The picture's width at the box's height, and the box's width, each
    // times the picture's height, so they compare in whole numbers
    const long long atBoxHeight =
        static_cast<long long>(pictureWidth) * box.height;
    const long long boxWidth = static_cast<long long>(box.width) *
                               pictureHeight;
    int width = box.width;
    int height = box.height;
    if (atBoxHeight <= boxWidth)
    {
        width = static_cast<int>(atBoxHeight / pictureHeight);
    }
    else
    {
        height = static_cast<int>(
            static_cast<long long>(pictureHeight) * box.width /
            pictureWidth);
    }
    return {box.x + (box.width - width) / 2, box.y + box.height - height,
            width, height};
}

// The sizes that text is drawn at, from the smallest. Each is a size of the
// font, as fontSize() gives it
enum class TextSize
{
    Tiny,     // for what must fit somewhere narrow, such as a number's parts
    Small,    // for most text, such as a card's
    Medium,   // for names and buttons
    Large,    // for the numbers that matter most
    Huge,     // for a screen's title
};

// The size of the font that text of this size is drawn in, in game units:
// the height of the font's em, as SDL_ttf opens a font at a size
constexpr int fontSize(TextSize size)
{
    switch (size)
    {
    case TextSize::Tiny:
        return 15;
    case TextSize::Small:
        return 20;
    case TextSize::Medium:
        return 25;
    case TextSize::Large:
        return 35;
    case TextSize::Huge:
        return 50;
    }
    return 20;
}

// The weights that text is drawn in, each a font of its own: Roboto Mono
// Light and Roboto Mono SemiBold, in third_party/RobotoMono
enum class Weight
{
    Light,      // for most text
    SemiBold,   // for what stands out
};

// Where a line of text goes across its box. Down its box, it always goes
// in the middle
enum class Align
{
    Left,     // it starts at the box's left edge
    Center,   // its middle is at the box's middle
    Right,    // it ends at the box's right edge
};

// A piece of text with its own color and weight, so that a line can mix
// them, as in "Swoop 3 + Might 2" with "Might 2" in another color
struct Span
{
    std::string text;
    Color color;
    Weight weight = Weight::Light;

    bool operator==(const Span&) const = default;
};

// What every screen draws through. The game hands a screen the real
// canvas, and a test hands it the recording canvas, so this says what every
// canvas does. Text is drawn a line at a time: a line of text, or of spans,
// has no newline in it, and wrapText() and wrapSpans() break text into the
// lines to draw. How wide text is, and how tall a line is, are each
// canvas's own, from its font, and the recording canvas's rules for them
// are in RecordingCanvas.h
class Canvas
{
public:
    // Lets whatever made a canvas destroy it through a Canvas
    virtual ~Canvas() = default;

    // Fills the box with the color
    virtual void fillBox(const Box& box, Color color) = 0;

    // Draws the box's edges in the color, this many units thick, inside the
    // box, so that nothing is drawn outside it. A thickness of 0 or less
    // draws nothing
    virtual void outlineBox(const Box& box, Color color, int thickness) = 0;

    // Draws a straight line from one point to the other, in the color, this
    // many units thick, with the points along its middle. A thickness of 0
    // or less draws nothing
    virtual void drawLine(Point from, Point to, Color color,
                          int thickness) = 0;

    // From Chapter 29: fills the box in one color and draws its edge in
    // another, with its corners rounded, as the bubble that holds an
    // enemy's next move is. Each corner is a quarter of a circle of this
    // radius, in game units, inside the box, meeting its two sides this far
    // from the corner, so the units of the box outside the quarter circles,
    // at its corners, are left as they were, and nothing is drawn outside
    // the box. The edge is this many units thick, inside the box, along its
    // sides and round its corners, and is drawn over the fill, as
    // outlineBox() draws over fillBox(). Where a curve crosses a unit, the
    // unit may be part covered, as a smoothed edge's is. A radius of 0 or
    // less gives square corners, so the box is drawn exactly as fillBox()
    // and then outlineBox() draw it, and a radius more than half the box's
    // width, or half its height, is taken as the smaller of those halves, so
    // a box wider than it's high, with a radius of half its height or more,
    // ends in half circles. A thickness of 0 or less draws no edge, and
    // edges that would meet in the middle cover the whole of the rounded box
    // in the edge's color, as outlineBox()'s do. A color with no alpha draws
    // nothing of its part, so a box can be filled alone, or outlined alone,
    // and a box with no width or no height covers nothing
    virtual void drawRoundedBox(const Box& box, int radius, Color fill,
                                Color edge, int thickness) = 0;

    // From Chapter 29: draws a glow, a soft round shape with no edge to
    // see, as dust in the lamplight, an ember from the cap lamp or a spark
    // at a blow is: round the middle of the unit at this point, reaching
    // this many units from it, in the color. At its middle it covers what's
    // under it as much as the color's alpha says, and further out less, by
    // the square of how near it is to its edge: a unit whose middle is d
    // units from the glow's covers as the color would with its alpha times
    // (1 - d / radius) squared, so all of it at the middle, a quarter of it
    // halfway out, and nothing at the radius or beyond, where what's under
    // it is left as it was. The real canvas may draw the fall in a few
    // steps, near enough, but never covers a unit more than one nearer the
    // middle. So a small glow is a soft dot, and a large faint one a haze
    // of light. A radius of 0 or less draws nothing
    virtual void drawGlow(Point middle, int radius, Color color) = 0;

    // From the look survey's seams: draws a glow of the same shape and fall
    // as drawGlow() does, but adding its light to what's under it, as the
    // first build's embers and sparks did, rather than covering it: each
    // unit's red, green and blue gain the color's, times as much as
    // drawGlow() would cover that unit with, up to 255 at the most, and
    // nothing is taken away. So a glow that adds never darkens what's under
    // it, and shows even against the brightest of it, as an ember does
    // against the lit wall by the lamp, and white adds the most light, and
    // black none. A radius of 0 or less, or a color with no alpha, draws
    // nothing
    virtual void addGlow(Point middle, int radius, Color color) = 0;

    // Draws a line of text in the box, at this size, in this color and
    // weight: across the box as the Align says, and down it in the middle,
    // the line being as tall as lineHeight() says. Text wider than its box
    // is drawn whole, past the box's edges, so a screen that needs it
    // inside measures it with lineWidth(), or wraps it, first
    virtual void drawText(const std::string& text, const Box& box,
                          TextSize size, Align align, Color color,
                          Weight weight) = 0;

    // Draws a line made of spans in the box, at this size: each span after
    // the one before it, in its own color and weight, and the whole line,
    // as wide as lineWidth() says, placed in the box as drawText() places a
    // line of text
    virtual void drawSpans(const std::vector<Span>& spans, const Box& box,
                           TextSize size, Align align) = 0;

    // How wide a line of text is, at this size and in this weight: 0 for no
    // text, never less for more of it, and never less at a bigger size
    virtual int lineWidth(const std::string& text, TextSize size,
                          Weight weight) const = 0;

    // How wide a line of spans is, at this size: its spans' widths
    // together, each as lineWidth() gives it for its text, in its weight
    virtual int lineWidth(const std::vector<Span>& spans,
                          TextSize size) const = 0;

    // How tall a line of text is, at this size: from its top to the top of
    // the line under it, so a screen steps this far down from one line to
    // the next. It's the same whatever the text, and in either weight, and
    // taller at each bigger size
    virtual int lineHeight(TextSize size) const = 0;

    // The lines that the text takes when it's wrapped to this width, at
    // this size and in this weight, from the first. Every canvas wraps by
    // these rules, and only how wide it measures text is its own:
    //
    // - A newline always ends a line, and is in none.
    // - Otherwise a line ends only at a space, when the word after the
    //   space won't fit on it, or in a word too wide for a line of its own.
    //   A word fits if the line, with the spaces before the word and the
    //   word, is no wider than the width, as lineWidth() says.
    // - The spaces where a line ends are in neither line, and nor are those
    //   at the start or end of the text or next to a newline, so no line
    //   starts or ends with a space. Spaces between words on a line stay as
    //   they are in the text.
    // - A word too wide for a line of its own starts a new line, and is
    //   broken where it must be: each line it fills holds as many of its
    //   characters as fit, but never fewer than one, and the rest of it
    //   starts the line after, where the words after it may join it.
    // - A character is a whole UTF-8 character, and is never split.
    // - Between two newlines with no word between them is an empty line,
    //   but the lines never start or end with an empty one, so text with
    //   no words in it, such as "" or "  ", takes no lines at all.
    //
    // So "Deal 3 damage", wrapped to the width of "Deal 3 dam", takes the
    // lines "Deal 3" and "damage", and "Rest\n\nHeal 15", wrapped to a
    // wider width, takes "Rest", "" and "Heal 15"
    virtual std::vector<std::string> wrapText(const std::string& text,
                                              int width, TextSize size,
                                              Weight weight) const = 0;

    // The lines that a line of spans takes when it's wrapped to this width,
    // at this size, from the first. They follow wrapText()'s rules, as if
    // the spans' text together were the text, with each span's part as
    // wide as it is in that span's weight, so a word can be made of pieces
    // of more than one span, and it stays whole as any word does. Each line
    // holds the pieces of the spans that fall on it, in order, one piece of
    // each, with its span's color and weight, so a span broken between
    // lines has a piece on each of them. Every piece holds some text, so a
    // line has no empty spans, and an empty line has no spans at all
    virtual std::vector<std::vector<Span>> wrapSpans(
        const std::vector<Span>& spans, int width, TextSize size) const = 0;

    // Draws the picture with this name into the box, from Chapter 21 at its
    // own shape, fitted inside the box and never stretched: in the box that
    // fittedBox() gives for the picture's size in pixels, which is its
    // file's. So a picture fills a box of its own shape, and is drawn
    // smaller, in the middle across and on the bottom edge, in a box of any
    // other. A picture's name is the path of its file among the game's
    // pictures, without ".png", such as "enemies/pale_crawler", as
    // src/screen/Pictures.h lists them. A canvas with no picture of that
    // name that it can draw, as before the art arrives, draws a labeled box
    // in its place, so the content can arrive before the art does: the
    // whole box, filled and outlined, with the picture's name in it, in
    // Tiny text, since a picture it doesn't have has no shape it knows
    virtual void drawPicture(const std::string& name, const Box& box) = 0;

    // From Chapter 29: draws the picture with this name into the box, as
    // drawPicture() above does, tinted by the color: each of its pixels'
    // red, green, blue and alpha is multiplied by the tint's, over 255. So
    // white at full alpha, {255, 255, 255, 255}, draws it exactly as
    // drawPicture() does; a gray darkens it evenly, as the caver and the
    // creatures darken as the Light falls, so {128, 128, 128, 255} about
    // halves each part of each pixel, and black draws it black where it's
    // painted, a silhouette, and nothing where it's clear; a color leaning
    // to red reddens it, as a figure that's hit is; and a tint with less
    // alpha fades it, so what's under it shows through, as a figure that
    // falls fades, and one with none draws nothing. A missing picture is
    // drawn as drawPicture() draws one, a labeled box, not tinted, so its
    // label can be read
    virtual void drawPicture(const std::string& name, const Box& box,
                             Color tint) = 0;

    // Lights the whole screen by the lamp's Light, from 0 to 10, as the
    // design's lamp lights the cave. It lights everything drawn before it
    // in the frame, and nothing drawn after it, so a screen calls it once a
    // frame, after what the lamp lights and before what it doesn't. The
    // lower the Light, the dimmer the screen, and the further in from its
    // edges the dark closes, so no Light lights the screen more than a
    // higher one. A Light below 0 lights it as 0 does, and one above 10 as
    // 10 does
    virtual void lightScreen(int light) = 0;

    // From Chapter 28: turns everything drawn from now until the matching
    // unturn() about this point, by this many thousandths of a radian,
    // clockwise on the screen, as a card held in a fanned hand is turned:
    // each box, rounded or not, line, glow, line of text and picture, whole,
    // as the turn takes every point of it, but never the lamplight, which
    // lights the whole screen. Turns nest, so one begun inside another turns
    // what's drawn again, about its own point, and a screen ends each turn
    // it begins before its frame is done. The recording canvas records with
    // each call the turns it was drawn in
    virtual void turn(Point about, int thousandths) = 0;

    // From Chapter 28: ends the latest turn() not yet ended, so what's
    // drawn after it is turned only by the turns begun before it. With no
    // turn begun, it does nothing
    virtual void unturn() = 0;
};

}
