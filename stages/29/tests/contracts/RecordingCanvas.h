// The recording canvas, from Chapter 15: a canvas for tests that draws
// nothing, but records each call made to draw on it.
#pragma once
#include <cstddef>   // std::size_t, for a call's place
#include <string>    // std::string, for text and the names of pictures
#include <vector>    // std::vector, for calls, spans and lines
#include "doctest/doctest.h"
#include "screen/draw/Canvas.h"

// From Chapter 15: the recording canvas, a canvas for tests that draws
// nothing, but records each call made to draw on it, just as it was made,
// so a test can hand a screen one, and check what it drew, and where,
// without a window. It measures text by its own rules, which stand in for
// the real canvas's font, Roboto Mono, and come near enough to it that a
// screen laid out on it is laid out the same in the game:
//
// - Every character, a space too, is 3/5 of its font's size wide, as
//   fontSize() gives it, in either weight, as Roboto Mono's are: 9 units at
//   Tiny, 12 at Small, 15 at Medium, 21 at Large and 30 at Huge. A
//   character is a whole UTF-8 character, however many bytes it takes.
// - A line is 4/3 of its font's size tall, rounded down, as Roboto Mono's
//   is, near enough: 20 units at Tiny, 26 at Small, 33 at Medium, 46 at
//   Large and 66 at Huge.
// - A line of spans is as wide as its spans together, as Canvas.h says.
//
// It wraps text and spans by the rules in Canvas.h, with those widths.
// Measuring and wrapping record nothing, since they draw nothing. It has
// only the pictures it's given, so one given none, as most tests' are,
// draws every picture as a labeled box, as the game does before the art
// arrives. From Chapter 21, a picture it's given with its size in pixels is
// drawn at its own shape, fitted inside its box, as the real canvas draws
// it, and fittedBox() in Canvas.h says, and the call records the box it was
// drawn in, so a test can see that it kept its shape. From Chapter 28, it
// turns nothing either, but each call records the turns it was drawn in,
// as turn() began them, so a test can see a card drawn turned, and one
// drawn upright. From Chapter 29, it records a picture drawn tinted as a
// Picture, with its tint, so a test finds it as it finds any picture,
// and a rounded box and a glow as calls of their own kinds, so a test can
// see each, and where it was drawn. From the look survey's seams, a glow
// that adds its light is a Glow too, marked as one that adds.

namespace screen::draw
{

// From Chapter 28: a turn a call was drawn in, as Canvas::turn() was given
// it: the point it turned about, and by how many thousandths of a radian,
// clockwise
struct Turn
{
    Point about;
    int thousandths = 0;

    bool operator==(const Turn&) const = default;
};

// The kinds of call made to draw on a canvas, one for each of the Canvas
// functions that draw
enum class CallKind
{
    FillBox,      // fillBox()
    OutlineBox,   // outlineBox()
    Line,         // drawLine()
    Text,         // drawText()
    Spans,        // drawSpans()
    Picture,      // drawPicture(), from Chapter 29 tinted or not
    Light,        // lightScreen()
    RoundedBox,   // from Chapter 29, drawRoundedBox()
    Glow,         // from Chapter 29, drawGlow(), and from the look
                  // survey's seams addGlow()
};

// One call made to draw on a recording canvas, as it was made: its kind,
// its place among the calls, and what it was given, even what no canvas
// would draw, such as a box with no width. What its kind isn't given stays
// as it starts
struct Call
{
    CallKind kind = CallKind::FillBox;

    // Its place among the calls the canvas has recorded, in the order they
    // were made, from 0, so a test can tell what was drawn over what
    std::size_t place = 0;

    // The box: for a FillBox, an OutlineBox, a Text, a Spans, a Picture and
    // from Chapter 29 a RoundedBox, as it was given. For a Glow, the square
    // round the units it can cover, those less than its radius from its
    // middle across and down: {x - r + 1, y - r + 1, 2r - 1, 2r - 1}, for a
    // glow about {x, y} that reaches r, which covers nothing when r is 0 or
    // less
    Box box;

    // From Chapter 21, for a Picture: the box it was drawn in, inside its
    // box. For a picture the canvas was given with its size, it's the box
    // that fittedBox() gives for that size, at the picture's own shape. For
    // a missing one, drawn as a labeled box, and one given by name alone,
    // whose shape the canvas doesn't know, it's the whole box
    Box drawn;

    // The color: for a FillBox, an OutlineBox, a Line, a Text and from
    // Chapter 29 a Glow, and a RoundedBox's fill
    Color color;

    // From Chapter 29, a RoundedBox's edge's color
    Color edge;

    // How many units thick: for an OutlineBox, a Line and from Chapter 29 a
    // RoundedBox's edge
    int thickness = 0;

    // From Chapter 29: for a RoundedBox, the radius its corners are rounded
    // by, and for a Glow, how far it reaches, each as it was given, even 0
    // or less
    int radius = 0;

    // From Chapter 29, a Glow's middle
    Point middle;

    // From the look survey's seams, for a Glow: whether it adds its light
    // to what's under it, as addGlow() draws it, rather than covering it,
    // as drawGlow() does
    bool adds = false;

    // A Line's ends
    Point from;
    Point to;

    // For a Text, its text; for a Spans, its spans' text together, as
    // textOf() gives it; and for a Picture, its name, which is the label of
    // the box it's drawn as when it's missing
    std::string text;

    // A Spans call's spans
    std::vector<Span> spans;

    // The size and the Align: for a Text and a Spans
    TextSize size = TextSize::Small;
    Align align = Align::Left;

    // The weight: for a Text
    Weight weight = Weight::Light;

    // For a Picture: whether the canvas had no picture with its name, so
    // that it drew a labeled box in its place
    bool missing = false;

    // From Chapter 29, for a Picture: the tint it was drawn in, as it was
    // given, or white at full alpha for one drawn with no tint, which that
    // tint draws the same, so the two are recorded alike
    Color tint = {255, 255, 255, 255};

    // For a Light: the Light, as it was given, even outside 0 to 10
    int light = 0;

    // From Chapter 28: the turns it was drawn in, the outermost first, as
    // turn() began them, or none for a call drawn upright. A call is marked
    // with each turn as that turn ends, so once a screen's frame is done,
    // with every turn it began ended, each call says how it was turned
    std::vector<Turn> turns;

    bool operator==(const Call&) const = default;
};

// A canvas for tests that records what's drawn on it, measures text by the
// rules at the top of this file, and helps a test find what was drawn
// where
class RecordingCanvas final : public Canvas
{
public:
    // A canvas with no pictures, so that every picture it's asked to draw
    // is missing
    RecordingCanvas() = default;

    // A canvas with the pictures of these names, and no others. It doesn't
    // know their shapes, so it records each as drawn in its whole box
    explicit RecordingCanvas(std::vector<std::string> pictures);

    // From Chapter 21: gives the canvas the picture with this name, this
    // many pixels wide and high, so that it's no longer missing, and it's
    // drawn at its own shape, fitted inside each box, as fittedBox() says.
    // Given again, a picture takes its new size
    void addPicture(const std::string& name, int width, int height);

    // Records a FillBox, with its box and color
    void fillBox(const Box& box, Color color) override;

    // Records an OutlineBox, with its box, color and thickness
    void outlineBox(const Box& box, Color color, int thickness) override;

    // Records a Line, with its ends, color and thickness
    void drawLine(Point from, Point to, Color color, int thickness) override;

    // Records a Text, with its text, box, size, Align, color and weight
    void drawText(const std::string& text, const Box& box, TextSize size,
                  Align align, Color color, Weight weight) override;

    // Records a Spans, with its spans, their text together, its box, size
    // and Align
    void drawSpans(const std::vector<Span>& spans, const Box& box,
                   TextSize size, Align align) override;

    // Records a Picture, with its name, its box, whether it's missing,
    // which it is unless the canvas was given a picture of that name, and
    // the box it was drawn in, at its shape if the canvas knows it
    void drawPicture(const std::string& name, const Box& box) override;

    // From Chapter 29: records a Picture as drawPicture() above does, with
    // its tint too
    void drawPicture(const std::string& name, const Box& box,
                     Color tint) override;

    // From Chapter 29: records a RoundedBox, with its box, radius, fill,
    // edge and thickness
    void drawRoundedBox(const Box& box, int radius, Color fill, Color edge,
                        int thickness) override;

    // From Chapter 29: records a Glow, with its middle, radius and color,
    // and the square round the units it can cover as its box
    void drawGlow(Point middle, int radius, Color color) override;

    // From the look survey's seams: records a Glow as drawGlow() above
    // does, marked as one that adds its light
    void addGlow(Point middle, int radius, Color color) override;

    // Records a Light, with the Light as it was given
    void lightScreen(int light) override;

    // From Chapter 28: begins a turn, which draws nothing, and marks each
    // call made until it ends as it ends
    void turn(Point about, int thousandths) override;

    // From Chapter 28: ends the latest turn, marking each call made since it
    // began with it, ahead of the turns begun inside it, which marked them
    // as they ended
    void unturn() override;

    // How many characters the text has, times a character's width at this
    // size, which is the same in either weight
    int lineWidth(const std::string& text, TextSize size,
                  Weight weight) const override;

    // The width of each span's text, in its weight, added together
    int lineWidth(const std::vector<Span>& spans,
                  TextSize size) const override;

    // 4/3 of the font's size, rounded down
    int lineHeight(TextSize size) const override;

    // The lines the text takes, by the rules in Canvas.h, at these widths
    std::vector<std::string> wrapText(const std::string& text, int width,
                                      TextSize size,
                                      Weight weight) const override;

    // The lines the spans take, by the rules in Canvas.h, at these widths
    std::vector<std::vector<Span>> wrapSpans(const std::vector<Span>& spans,
                                             int width,
                                             TextSize size) const override;

    // Every call made to draw on it, in the order they were made
    const std::vector<Call>& calls() const;

    // Forgets every call, as a test might between two frames, so that the
    // next call's place is 0 again
    void clear();

    // The calls of this kind, in order
    std::vector<Call> callsOf(CallKind kind) const;

    // The Text and Spans calls that drew exactly this text, in order, a
    // Spans call's text being its spans' text together
    std::vector<Call> callsWithText(const std::string& text) const;

    // The Picture calls that drew the picture of this name, in order,
    // whether it was missing or not
    std::vector<Call> callsOfPicture(const std::string& name) const;

    // The calls drawn over this point, in order, so that the last is on
    // top: each FillBox, OutlineBox, Text, Spans, Picture, and from Chapter
    // 29 RoundedBox and Glow, whose box holds it, as Box::contains() says, a
    // Picture's box being the one it was drawn in, and a Glow's the square
    // it records. A Line or a Light has no box, so it's never among them
    std::vector<Call> callsAt(Point point) const;

    // The calls drawn inside this area, in order: each FillBox, OutlineBox,
    // Text, Spans, Picture, and from Chapter 29 RoundedBox and Glow, whose
    // box is inside it, on its edges included, a Picture's box being the
    // one it was drawn in, and a Glow's the square it records, and each
    // Line whose ends both are. A Light, which lights the whole screen, is
    // never among them
    std::vector<Call> callsInside(const Box& area) const;

    // The text drawn, in order: the text of each Text and Spans call
    std::vector<std::string> texts() const;

    // The text drawn inside this area, in order: the text of each Text and
    // Spans call among callsInside() of it
    std::vector<std::string> textsInside(const Box& area) const;

private:
    // Records a call made to draw, giving it the next place
    void record(Call call);

    // The pictures it has, by name, with the size of each, in pixels, or
    // no width and no height for one given by name alone
    struct Shape
    {
        std::string name;
        int width = 0;
        int height = 0;
    };
    std::vector<Shape> pictures_;
    std::vector<Call> calls_;

    // From Chapter 28: a turn begun and not yet ended, with the place of
    // the first call made in it
    struct Turning
    {
        Turn turn;
        std::size_t first = 0;
    };
    std::vector<Turning> turning_;   // the latest last
};

inline void RecordingCanvas::turn(Point about, int thousandths)
{
    turning_.push_back({{about, thousandths}, calls_.size()});
}

inline void RecordingCanvas::unturn()
{
    if (turning_.empty())
    {
        return;
    }
    const Turning ended = turning_.back();
    turning_.pop_back();
    for (std::size_t place = ended.first; place < calls_.size(); ++place)
    {
        std::vector<Turn>& turns = calls_[place].turns;
        turns.insert(turns.begin(), ended.turn);
    }
}

// The text of a line of spans: each span's text, one after another
std::string textOf(const std::vector<Span>& spans);

// Lines of text as one line, so a failed check of them is easy to read:
// each line in square brackets, with a space between, as in "[Rest] []
// [Heal 15]", or "" for no lines
std::string linesText(const std::vector<std::string>& lines);

// A call as short text, so a failed check of it is easy to read: its
// place, its kind and what it was given, as in "#2 Text "End Turn" in {992,
// 412, 224, 64} medium center e6dcc8ff semibold", and for a Picture drawn
// in less than its box, the box it was drawn in, as in "#0 Picture
// enemies/pale_crawler in {100, 50, 300, 150} drawn in {175, 50, 150,
// 150}". From Chapter 29, a Picture drawn tinted says its tint, as in
// ", tint 404040ff" after the rest, a RoundedBox is as in "#3 RoundedBox
// {100, 80, 240, 90} radius 12 1c1814ff edge e6dcc8ff 2 thick", and a Glow
// as in "#4 Glow {640, 360} radius 6 ffc864b4"
std::string callText(const Call& call);

}

namespace doctest
{

// Shows a color in a failed check as its red, green, blue and alpha, in
// hexadecimal, as in e6dcc8ff
template <>
struct StringMaker<screen::draw::Color>
{
    // The color as text
    static String convert(const screen::draw::Color& color);
};

// Shows a point in a failed check, as in {16, 24}
template <>
struct StringMaker<screen::draw::Point>
{
    // The point as text
    static String convert(const screen::draw::Point& point);
};

// Shows a box in a failed check, as in {16, 24, 200, 40}
template <>
struct StringMaker<screen::draw::Box>
{
    // The box as text
    static String convert(const screen::draw::Box& box);
};

// Shows a span in a failed check, as in {"Might 2" e6dcc8ff semibold}
template <>
struct StringMaker<screen::draw::Span>
{
    // The span as text
    static String convert(const screen::draw::Span& span);
};

// Shows a line of spans in a failed check, its spans in square brackets
template <>
struct StringMaker<std::vector<screen::draw::Span>>
{
    // The line as text
    static String convert(const std::vector<screen::draw::Span>& spans);
};

// Shows lines of spans in a failed check, each line in square brackets
template <>
struct StringMaker<std::vector<std::vector<screen::draw::Span>>>
{
    // The lines as text
    static String convert(
        const std::vector<std::vector<screen::draw::Span>>& lines);
};

// Shows a call in a failed check, as callText() writes it
template <>
struct StringMaker<screen::draw::Call>
{
    // The call as text
    static String convert(const screen::draw::Call& call);
};

}
