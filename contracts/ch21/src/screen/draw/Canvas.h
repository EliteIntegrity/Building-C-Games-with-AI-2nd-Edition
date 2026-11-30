#pragma once
#include <string>    // std::string, for text and the names of pictures
#include <vector>    // std::vector, for text wrapped into lines

namespace screen::draw
{

// The screen's size in game units. The platform scales them to fit the
// window, with bars at the edges, so every screen is laid out for this one
// size
constexpr float WIDTH = 1280.0f;
constexpr float HEIGHT = 720.0f;

// A color: red, green, blue, and how opaque it is, each from 0 to 255
struct Color
{
    unsigned char r = 0;
    unsigned char g = 0;
    unsigned char b = 0;
    unsigned char a = 255;
};

// A box in game units, from its top-left corner
struct Box
{
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
};

// The sizes of text that the screens use. A heading and the game's name are
// in IM Fell English, a type from old printed books, and the rest is in
// Roboto Mono, like an expedition's typewritten notes
enum class TextSize
{
    Small,    // small print, such as a chip's words
    Normal,   // most text
    Large,    // numbers the player must notice
    Title,    // the game's name, in IM Fell English's small capitals
    Fine,     // the finest print: a card's words on its face
    Heading,  // a screen's or a panel's heading, in IM Fell English
};

// Where each line of text sits across its box
enum class Align
{
    Left,
    Center,
    Right,
};

// A piece of text with its own color, and bold or not. A line of the log,
// or a card's text, is made of these, so the numbers and words that
// matter stand out
struct Span
{
    std::string text;
    Color color;
    bool bold = false;
};

// A corner of a triangle, in game units, with a color that blends across
// the triangle into its other corners' colors
struct Vertex
{
    float x = 0.0f;
    float y = 0.0f;
    Color color;
};

// How something drawn mixes with what's under it: covering it, as paint
// does, or adding to it, as light does
enum class Blend
{
    Cover,
    Add,
};

// The tint that leaves a picture as it was painted
constexpr Color WHITE = {255, 255, 255, 255};

// Everything a screen draws with. A screen is handed a Canvas to draw each
// frame on, and draws only through it. So a test can hand a screen a
// Canvas that records what it draws, with no window at all
class Canvas
{
public:
    virtual ~Canvas() = default;

    // Fills a box, with its corners rounded by this much
    virtual void fill(const Box& box, Color color, float round = 0.0f) = 0;

    // Draws the edge of a box, this thick, with its corners rounded by
    // this much
    virtual void outline(const Box& box, Color color, float thickness = 1.0f,
                         float round = 0.0f) = 0;

    // Draws a straight line from one point to another, this thick, such as
    // a passage on the map
    virtual void line(float x1, float y1, float x2, float y2, Color color,
                      float thickness = 1.0f) = 0;

    // Draws text in a box, from its top, wrapped between words to the
    // box's width. Lines below the box's bottom aren't drawn
    virtual void text(const std::string& text, const Box& box, TextSize size,
                      Color color, Align align = Align::Left) = 0;

    // The lines that text wraps into at this size, across this width, as
    // text() would draw them
    virtual std::vector<std::string> wrap(const std::string& text,
                                          TextSize size,
                                          float width) const = 0;

    // How wide one line of text is at this size
    virtual float width(const std::string& line, TextSize size) const = 0;

    // How far apart lines of text are at this size
    virtual float lineHeight(TextSize size) const = 0;

    // Draws pieces of text one after another, each in its own color and
    // weight, as text() draws one text: from the box's top, wrapped to its
    // width. Lines break only between words, wherever the pieces begin and
    // end, so a "3" and the "." after it stay together
    virtual void spans(const std::vector<Span>& spans, const Box& box,
                       TextSize size, Align align = Align::Left) = 0;

    // The lines that pieces of text wrap into at this size, across this
    // width, as spans() would draw them, each line its own pieces
    virtual std::vector<std::vector<Span>> wrapSpans(
        const std::vector<Span>& spans, TextSize size, float width) const = 0;

    // Draws triangles: every three indices name one triangle's corners, and
    // each corner's color blends across its triangle. Art drawn in code is
    // made of these, its shapes, its shading and its glows
    virtual void triangles(const std::vector<Vertex>& corners,
                           const std::vector<int>& indices,
                           Blend blend = Blend::Cover) = 0;

    // Whether the assets folder has a picture with this name
    virtual bool hasPicture(const std::string& name) const = 0;

    // Draws the picture with this name, from the assets folder, stretched
    // to fill the box, with each of its colors multiplied by the tint's. So
    // WHITE leaves it as it was painted, and a gray darkens it. A picture
    // that isn't there draws a box with its name in it instead, so content
    // can arrive before its art does
    virtual void picture(const std::string& name, const Box& box,
                         Color tint = WHITE) = 0;

    // Rotates everything drawn from now until the matching endRotation()
    // by this many radians, clockwise on the screen, about the point (x, y),
    // as a card in a fanned hand is turned. Rotations can be nested, each
    // about its own point
    virtual void beginRotation(float x, float y, float radians) = 0;

    // Ends the latest beginRotation()
    virtual void endRotation() = 0;

    // Darkens everything drawn so far to match this much Light, from 0 to
    // 10, closing in from the edges as the Light falls
    virtual void lamplight(int light) = 0;
};

}
