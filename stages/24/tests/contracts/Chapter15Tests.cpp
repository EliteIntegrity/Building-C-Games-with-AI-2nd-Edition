// Chapter 15's tests of the drawing layer's canvas, in Canvas.h: its types,
// and that the recording canvas, which a screen's test hands the screen in
// place of the real one, records each call as it was made, and finds what
// was drawn where. Its measuring and wrapping are in
// Chapter15WrapTests.cpp and Chapter15SpanTests.cpp, and its pictures and
// the lamplight in Chapter15PictureTests.cpp
#include <cstddef>   // std::size_t, for calls' places
#include <string>    // std::string, for text
#include <vector>    // std::vector, for calls and spans
#include "doctest/doctest.h"
#include "RecordingCanvas.h"

using namespace screen::draw;

// The colors these tests draw in
constexpr Color TEXT = {230, 220, 200};
constexpr Color GOLD = {200, 168, 104};
constexpr Color RED = {200, 60, 50};
constexpr Color PANEL = {36, 38, 50};
constexpr Color SHADE = {0, 0, 0, 128};

// The places of these calls, in order, with a space between, as in "0 1 2",
// so a failed check of which calls a helper found is easy to read
static std::string placesOf(const std::vector<Call>& calls)
{
    std::string places;
    for (const Call& call : calls)
    {
        places += (places.empty() ? "" : " ") + std::to_string(call.place);
    }
    return places;
}

// Draws a button as a screen might, through any canvas: its face, its edge,
// and its label in the middle
static void drawButton(Canvas& canvas, const Box& area,
                       const std::string& label)
{
    canvas.fillBox(area, PANEL);
    canvas.outlineBox(area, GOLD, 1);
    canvas.drawText(label, area, TextSize::Medium, Align::Center, TEXT,
                    Weight::SemiBold);
}

// Draws a small screen, which the helpers' tests look through: a button
// at the top left, a line of spans beside it, a picture under them, a line
// under the button, the lamplight, and then a card's name, which the lamp
// doesn't light. Each call's place is in the comment after it
static void drawScene(Canvas& canvas)
{
    drawButton(canvas, {0, 0, 100, 50}, "End Turn");              // 0, 1, 2
    canvas.drawSpans({{"Swoop ", TEXT}, {"3", RED, Weight::SemiBold}},
                     {200, 0, 100, 30}, TextSize::Small, Align::Left); // 3
    canvas.drawPicture("enemies/pale_crawler", {200, 40, 100, 100});  // 4
    canvas.drawLine({0, 60}, {100, 60}, GOLD, 1);                    // 5
    canvas.lightScreen(6);                                           // 6
    canvas.drawText("Pick Swing", {0, 600, 200, 30}, TextSize::Small,
                    Align::Left, TEXT, Weight::SemiBold);            // 7
}

TEST_CASE("The canvas draws in the game's own 1280 by 720 units")
{
    CHECK(SCREEN_WIDTH == 1280);
    CHECK(SCREEN_HEIGHT == 720);
    CHECK(SCREEN == Box{0, 0, 1280, 720});
}

TEST_CASE("A color, a point, a box and a span hold what they're given")
{
    // A color starts black, and covers all of what's under it
    CHECK(Color{} == Color{0, 0, 0, 255});
    CHECK(Color{230, 220, 200} == Color{230, 220, 200, 255});
    CHECK(Color{1, 2, 3, 4} != Color{1, 2, 3, 5});
    CHECK(Color{1, 2, 3} != Color{1, 2, 4});

    CHECK(Point{} == Point{0, 0});
    CHECK(Point{3, 4} != Point{4, 3});
    CHECK(Box{} == Box{0, 0, 0, 0});
    CHECK(Box{1, 2, 3, 4} != Box{1, 2, 3, 5});
    CHECK(Box{1, 2, 3, 4} != Box{2, 1, 3, 4});

    // A span starts empty, black and Light
    const Span span;
    CHECK(span.text.empty());
    CHECK(span.color == Color{});
    CHECK(span.weight == Weight::Light);
    CHECK(Span{"Might 2", GOLD, Weight::SemiBold} !=
          Span{"Might 2", GOLD, Weight::Light});
    CHECK(Span{"Might 2", GOLD} != Span{"Might 2", RED});
    CHECK(Span{"Might 2", GOLD} != Span{"Might 3", GOLD});
}

TEST_CASE("A box holds the points from its corner up to its far edges")
{
    const Box box = {100, 200, 50, 20};
    CHECK(box.contains({100, 200}));
    CHECK(box.contains({149, 219}));
    CHECK(box.contains({120, 210}));
    CHECK_FALSE(box.contains({99, 210}));
    CHECK_FALSE(box.contains({120, 199}));

    // Its far edges belong to the next box along or down, so boxes side by
    // side never share a point
    CHECK_FALSE(box.contains({150, 210}));
    CHECK_FALSE(box.contains({120, 220}));
    CHECK(Box{150, 200, 50, 20}.contains({150, 210}));
    CHECK(Box{100, 220, 50, 20}.contains({120, 220}));

    // A box with no width or height holds no point at all
    CHECK_FALSE(Box{100, 200, 0, 20}.contains({100, 200}));
    CHECK_FALSE(Box{100, 200, 50, 0}.contains({100, 200}));
    CHECK_FALSE(Box{100, 200, -50, 20}.contains({90, 210}));

    // and it can be asked as the game is built
    static_assert(SCREEN.contains({0, 0}));
    static_assert(SCREEN.contains({1279, 719}));
    static_assert(!SCREEN.contains({1280, 0}));
}

TEST_CASE("Each text size is a size of the font, from the smallest")
{
    CHECK(fontSize(TextSize::Tiny) == 15);
    CHECK(fontSize(TextSize::Small) == 20);
    CHECK(fontSize(TextSize::Medium) == 25);
    CHECK(fontSize(TextSize::Large) == 35);
    CHECK(fontSize(TextSize::Huge) == 50);
    static_assert(fontSize(TextSize::Small) == 20);
}

TEST_CASE("The recording canvas records each call as it was made, in order")
{
    RecordingCanvas canvas;
    CHECK(canvas.calls().empty());

    const std::vector<Span> spans = {
        {"Swoop 3", TEXT}, {" + ", TEXT}, {"Might 2", GOLD, Weight::SemiBold}};
    canvas.fillBox({10, 20, 300, 200}, PANEL);
    canvas.outlineBox({10, 20, 300, 200}, GOLD, 3);
    canvas.drawLine({10, 240}, {310, 250}, SHADE, 2);
    canvas.drawText("End Turn", {992, 412, 224, 64}, TextSize::Medium,
                    Align::Center, TEXT, Weight::SemiBold);
    canvas.drawSpans(spans, {700, 300, 256, 30}, TextSize::Tiny,
                     Align::Right);
    canvas.drawPicture("enemies/pale_crawler", {700, 88, 256, 160});
    canvas.lightScreen(6);

    // Each with its kind, its place, and what it was given, and with what
    // its kind isn't given as it starts
    const std::vector<Call>& calls = canvas.calls();
    REQUIRE(calls.size() == 7);
    CHECK(calls[0] == Call{.kind = CallKind::FillBox,
                           .place = 0,
                           .box = {10, 20, 300, 200},
                           .color = PANEL});
    CHECK(calls[1] == Call{.kind = CallKind::OutlineBox,
                           .place = 1,
                           .box = {10, 20, 300, 200},
                           .color = GOLD,
                           .thickness = 3});
    CHECK(calls[2] == Call{.kind = CallKind::Line,
                           .place = 2,
                           .color = SHADE,
                           .thickness = 2,
                           .from = {10, 240},
                           .to = {310, 250}});
    CHECK(calls[3] == Call{.kind = CallKind::Text,
                           .place = 3,
                           .box = {992, 412, 224, 64},
                           .color = TEXT,
                           .text = "End Turn",
                           .size = TextSize::Medium,
                           .align = Align::Center,
                           .weight = Weight::SemiBold});

    // A Spans keeps its spans as they were, with their text together
    CHECK(calls[4] == Call{.kind = CallKind::Spans,
                           .place = 4,
                           .box = {700, 300, 256, 30},
                           .text = "Swoop 3 + Might 2",
                           .spans = spans,
                           .size = TextSize::Tiny,
                           .align = Align::Right});

    // A canvas given no pictures has none, so this one is missing
    // From Chapter 21, a Picture records the box it was drawn in too, and a
    // missing one is drawn in the whole of its box
    CHECK(calls[5] == Call{.kind = CallKind::Picture,
                           .place = 5,
                           .box = {700, 88, 256, 160},
                           .drawn = {700, 88, 256, 160},
                           .text = "enemies/pale_crawler",
                           .missing = true});
    CHECK(calls[6] == Call{.kind = CallKind::Light, .place = 6, .light = 6});
}

TEST_CASE("The recording canvas records what it's given, even what no canvas "
          "would draw")
{
    RecordingCanvas canvas;
    canvas.fillBox({50, 50, -20, 0}, PANEL);
    canvas.outlineBox({0, 0, 10, 10}, GOLD, 0);
    canvas.drawLine({5, 5}, {5, 5}, TEXT, -1);
    canvas.drawText("", {}, TextSize::Huge, Align::Left, TEXT, Weight::Light);
    canvas.drawText("Far too wide for its box", {0, 0, 10, 10},
                    TextSize::Small, Align::Center, RED, Weight::Light);
    canvas.drawSpans({}, {0, 0, 100, 20}, TextSize::Small, Align::Left);
    canvas.drawSpans({{"", TEXT}}, {0, 0, 100, 20}, TextSize::Small,
                     Align::Left);
    canvas.lightScreen(-1);
    canvas.lightScreen(11);

    const std::vector<Call>& calls = canvas.calls();
    REQUIRE(calls.size() == 9);
    CHECK(calls[0].box == Box{50, 50, -20, 0});
    CHECK(calls[1].thickness == 0);
    CHECK(calls[2].from == calls[2].to);
    CHECK(calls[2].thickness == -1);
    CHECK(calls[3].text.empty());
    CHECK(calls[3].size == TextSize::Huge);
    CHECK(calls[4].text == "Far too wide for its box");
    CHECK(calls[4].box == Box{0, 0, 10, 10});
    CHECK(calls[5].spans.empty());
    CHECK(calls[5].text.empty());
    CHECK(calls[6].spans == std::vector<Span>{{"", TEXT}});

    // A Light is recorded as it was given, though it lights the screen as
    // 0 or 10 would
    CHECK(calls[7].light == -1);
    CHECK(calls[8].light == 11);
}

TEST_CASE("Measuring and wrapping record nothing")
{
    RecordingCanvas canvas;
    const std::vector<Span> spans = {{"Swoop 3", TEXT}};
    CHECK(canvas.lineWidth("Pick Swing", TextSize::Small, Weight::Light) > 0);
    CHECK(canvas.lineWidth(spans, TextSize::Small) > 0);
    CHECK(canvas.lineHeight(TextSize::Small) > 0);
    CHECK(canvas.wrapText("Deal 5 damage", 60, TextSize::Small,
                          Weight::Light)
              .size() > 1);
    CHECK(canvas.wrapSpans(spans, 60, TextSize::Small).size() > 1);
    CHECK(canvas.calls().empty());
}

TEST_CASE("A screen draws on the recording canvas through a Canvas")
{
    RecordingCanvas recording;
    Canvas& canvas = recording;
    drawButton(canvas, {992, 412, 224, 64}, "End Turn");

    REQUIRE(recording.calls().size() == 3);
    const std::vector<Call> labels = recording.callsWithText("End Turn");
    REQUIRE(labels.size() == 1);
    CHECK(labels[0].box == Box{992, 412, 224, 64});
    CHECK(labels[0].align == Align::Center);
    CHECK(labels[0].weight == Weight::SemiBold);

    // and what it measures is measured by the recording canvas's rules
    CHECK(canvas.lineWidth("End Turn", TextSize::Medium, Weight::SemiBold) ==
          8 * 15);
}

TEST_CASE("Clearing forgets every call, and the next is at place 0 again")
{
    RecordingCanvas canvas;
    drawScene(canvas);
    REQUIRE(canvas.calls().size() == 8);
    canvas.clear();
    CHECK(canvas.calls().empty());
    CHECK(canvas.texts().empty());

    drawButton(canvas, {0, 0, 100, 50}, "End Turn");
    CHECK(placesOf(canvas.calls()) == "0 1 2");
}

TEST_CASE("The recording canvas finds the calls of a kind, a text or a "
          "picture")
{
    RecordingCanvas canvas;
    drawScene(canvas);
    CHECK(placesOf(canvas.callsOf(CallKind::FillBox)) == "0");
    CHECK(placesOf(canvas.callsOf(CallKind::Text)) == "2 7");
    CHECK(placesOf(canvas.callsOf(CallKind::Spans)) == "3");
    CHECK(placesOf(canvas.callsOf(CallKind::Line)) == "5");
    CHECK(placesOf(canvas.callsOf(CallKind::Light)) == "6");

    // A text is found whole, and a Spans by its spans' text together
    CHECK(placesOf(canvas.callsWithText("End Turn")) == "2");
    CHECK(placesOf(canvas.callsWithText("Swoop 3")) == "3");
    CHECK(placesOf(canvas.callsWithText("Pick Swing")) == "7");
    CHECK(canvas.callsWithText("Swoop").empty());
    CHECK(canvas.callsWithText("end turn").empty());

    // A picture's name isn't text the screen drew, though a missing one's
    // box is labeled with it
    CHECK(canvas.callsWithText("enemies/pale_crawler").empty());
    CHECK(placesOf(canvas.callsOfPicture("enemies/pale_crawler")) == "4");
    CHECK(canvas.callsOfPicture("enemies/drip_bat").empty());

    // and a text drawn twice is found twice
    canvas.drawText("Pick Swing", {0, 640, 200, 30}, TextSize::Small,
                    Align::Left, TEXT, Weight::SemiBold);
    CHECK(placesOf(canvas.callsWithText("Pick Swing")) == "7 8");
}

TEST_CASE("The recording canvas finds what was drawn over a point")
{
    RecordingCanvas canvas;
    drawScene(canvas);

    // In the order drawn, so the last is on top
    CHECK(placesOf(canvas.callsAt({50, 25})) == "0 1 2");
    CHECK(placesOf(canvas.callsAt({0, 0})) == "0 1 2");
    CHECK(placesOf(canvas.callsAt({99, 49})) == "0 1 2");
    CHECK(placesOf(canvas.callsAt({250, 20})) == "3");
    CHECK(placesOf(canvas.callsAt({250, 60})) == "4");
    CHECK(placesOf(canvas.callsAt({10, 610})) == "7");

    // A box's far edges are the next box's, as Box::contains() says
    CHECK(canvas.callsAt({100, 25}).empty());
    CHECK(canvas.callsAt({50, 50}).empty());

    // and a line and the lamplight have no box, so they're over no point
    CHECK(canvas.callsAt({50, 60}).empty());
    CHECK(canvas.callsAt({640, 360}).empty());
}

TEST_CASE("The recording canvas finds what was drawn inside an area")
{
    RecordingCanvas canvas;
    drawScene(canvas);

    // Each box wholly inside it, on its edges included, and each line
    // whose ends both are, but never the lamplight
    CHECK(placesOf(canvas.callsInside({0, 0, 100, 50})) == "0 1 2");
    CHECK(placesOf(canvas.callsInside({0, 0, 100, 70})) == "0 1 2 5");
    CHECK(canvas.callsInside({0, 0, 99, 50}).empty());
    CHECK(canvas.callsInside({1, 0, 100, 50}).empty());
    CHECK(placesOf(canvas.callsInside({200, 0, 100, 140})) == "3 4");
    CHECK(placesOf(canvas.callsInside(SCREEN)) == "0 1 2 3 4 5 7");

    // and the text drawn, in order, everywhere or inside an area
    CHECK(linesText(canvas.texts()) == "[End Turn] [Swoop 3] [Pick Swing]");
    CHECK(linesText(canvas.textsInside({0, 0, 1280, 100})) ==
          "[End Turn] [Swoop 3]");
    CHECK(linesText(canvas.textsInside({0, 560, 1280, 160})) ==
          "[Pick Swing]");
    CHECK(canvas.textsInside({200, 40, 100, 100}).empty());
}

TEST_CASE("A call's place says what it was drawn over, and what it lit")
{
    RecordingCanvas canvas;
    drawScene(canvas);
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    REQUIRE(lights.size() == 1);

    // The button and the picture were drawn before the lamplight, so it
    // lights them, and the card's name after it, so it doesn't
    const std::vector<Call> button = canvas.callsWithText("End Turn");
    const std::vector<Call> picture =
        canvas.callsOfPicture("enemies/pale_crawler");
    const std::vector<Call> card = canvas.callsWithText("Pick Swing");
    REQUIRE(button.size() == 1);
    REQUIRE(picture.size() == 1);
    REQUIRE(card.size() == 1);
    CHECK(button[0].place < lights[0].place);
    CHECK(picture[0].place < lights[0].place);
    CHECK(card[0].place > lights[0].place);

    // and the button's label is drawn over its face
    const std::vector<Call> under = canvas.callsAt({50, 25});
    REQUIRE(under.size() == 3);
    CHECK(under.back().kind == CallKind::Text);
    CHECK(under.front().kind == CallKind::FillBox);
}

TEST_CASE("A call is written out in short, for a failed check")
{
    RecordingCanvas canvas;
    drawScene(canvas);
    const std::vector<Call>& calls = canvas.calls();
    REQUIRE(calls.size() == 8);
    CHECK(callText(calls[0]) == "#0 FillBox {0, 0, 100, 50} 242632ff");
    CHECK(callText(calls[1]) ==
          "#1 OutlineBox {0, 0, 100, 50} c8a868ff 1 thick");
    CHECK(callText(calls[2]) == "#2 Text \"End Turn\" in {0, 0, 100, 50} "
                                "medium center e6dcc8ff semibold");
    CHECK(callText(calls[3]) ==
          "#3 Spans [{\"Swoop \" e6dcc8ff light}, {\"3\" c83c32ff semibold}] "
          "in {200, 0, 100, 30} small left");
    CHECK(callText(calls[4]) ==
          "#4 Picture enemies/pale_crawler in {200, 40, 100, 100}, missing");
    CHECK(callText(calls[5]) == "#5 Line {0, 60} to {100, 60} c8a868ff 1 "
                                "thick");
    CHECK(callText(calls[6]) == "#6 Light 6");
}
