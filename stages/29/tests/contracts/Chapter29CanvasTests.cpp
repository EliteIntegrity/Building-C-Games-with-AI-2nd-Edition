// Chapter 29's tests of the canvas's new calls, as the recording canvas
// records them, for the card table's look: a picture drawn tinted, darker
// as the Light falls, redder when it's hit or fainter as it falls, is
// recorded as a picture, with its tint; a rounded box, as the bubble that
// holds an enemy's next move is, and a glow, as dust, an ember or a spark
// is, are recorded as calls of their own, with what they were given, where
// they were drawn, in order and turned, as every call is
#include <cstddef>   // std::size_t, for places among the calls
#include <string>    // std::string, for pictures' names
#include <vector>    // std::vector, for calls and turns
#include "doctest/doctest.h"
#include "RecordingCanvas.h"

using namespace screen::draw;

namespace
{

// The colors these tests draw in: the cave, a bubble's fill and edge, an
// ember's glow and a speck of dust's
constexpr Color CAVE = {24, 20, 18};
constexpr Color PLATE = {28, 24, 20};
constexpr Color CHALK = {230, 220, 200};
constexpr Color EMBER = {255, 200, 100, 180};
constexpr Color DUST = {200, 190, 160, 90};

// The tints these tests draw pictures in: white at full alpha, which leaves
// a picture as it was; a gray, as the Dim darkens a figure; black, for a
// silhouette; a red, as a figure that's hit; and white half faded, as a
// figure that falls
constexpr Color UNTINTED = {255, 255, 255, 255};
constexpr Color DIM = {64, 64, 64, 255};
constexpr Color BLACK = {0, 0, 0, 255};
constexpr Color HURT = {255, 140, 140, 255};
constexpr Color FALLING = {255, 255, 255, 128};

// A creature's picture, and its size in pixels, as the list of pictures has
// it, and the box a figure is drawn into
const std::string CRAWLER = "enemies/pale_crawler";
constexpr int CRAWLER_SIZE = 1024;
constexpr Box FIGURE = {100, 50, 300, 150};

}

TEST_CASE("A picture drawn tinted is recorded as a picture, with its tint, "
          "fitted at its shape as any picture is")
{
    RecordingCanvas canvas;
    canvas.addPicture(CRAWLER, CRAWLER_SIZE, CRAWLER_SIZE);
    canvas.drawPicture(CRAWLER, FIGURE, DIM);
    canvas.drawPicture("enemies/drip_bat", {400, 50, 300, 150}, BLACK);

    // So a test finds a figure drawn tinted as it finds any picture
    const std::vector<Call>& calls = canvas.calls();
    REQUIRE(calls.size() == 2);
    CHECK(calls[0].kind == CallKind::Picture);
    CHECK(calls[0].text == CRAWLER);
    CHECK(calls[0].tint == DIM);
    CHECK_FALSE(calls[0].missing);
    CHECK(calls[0].box == FIGURE);
    CHECK(calls[0].drawn == Box{175, 50, 150, 150});
    REQUIRE(canvas.callsOfPicture(CRAWLER).size() == 1);
    CHECK(canvas.callsOfPicture(CRAWLER)[0].tint == DIM);
    CHECK(canvas.callsAt({250, 100}).size() == 1);
    CHECK(canvas.callsAt({120, 100}).empty());
    CHECK(callText(calls[0]) ==
          "#0 Picture enemies/pale_crawler in {100, 50, 300, 150} drawn in "
          "{175, 50, 150, 150}, tint 404040ff");

    // and a missing one is still a labeled box, in the whole of its box
    CHECK(calls[1].kind == CallKind::Picture);
    CHECK(calls[1].missing);
    CHECK(calls[1].tint == BLACK);
    CHECK(calls[1].drawn == calls[1].box);
    CHECK(callText(calls[1]) ==
          "#1 Picture enemies/drip_bat in {400, 50, 300, 150}, missing, "
          "tint 000000ff");
}

TEST_CASE("A picture drawn with white at full alpha is recorded just as one "
          "drawn without a tint, and any other tint as it was given")
{
    // White at full alpha draws a picture exactly as drawPicture() does, so
    // the two are recorded alike, and a picture drawn with no tint is
    // recorded with that one
    RecordingCanvas plain;
    RecordingCanvas tinted;
    for (RecordingCanvas* canvas : {&plain, &tinted})
    {
        canvas->addPicture(CRAWLER, CRAWLER_SIZE, CRAWLER_SIZE);
    }
    plain.drawPicture(CRAWLER, FIGURE);
    tinted.drawPicture(CRAWLER, FIGURE, UNTINTED);
    REQUIRE(plain.calls().size() == 1);
    CHECK(plain.calls()[0].tint == UNTINTED);
    CHECK(tinted.calls() == plain.calls());
    CHECK(callText(tinted.calls()[0]) ==
          "#0 Picture enemies/pale_crawler in {100, 50, 300, 150} drawn in "
          "{175, 50, 150, 150}");

    // Every other tint is recorded whole, its alpha too: darkened,
    // reddened, faded, and both at once
    for (const Color tint : {DIM, BLACK, HURT, FALLING,
                             Color{128, 70, 70, 200},
                             Color{255, 255, 255, 0}})
    {
        CAPTURE(tint);
        tinted.clear();
        tinted.drawPicture(CRAWLER, FIGURE, tint);
        REQUIRE(tinted.calls().size() == 1);
        CHECK(tinted.calls()[0].tint == tint);
        CHECK(tinted.calls()[0].drawn == plain.calls()[0].drawn);
        CHECK_FALSE(tinted.calls()[0] == plain.calls()[0]);
    }
}
TEST_CASE("A rounded box is recorded with its box, its radius, its fill, "
          "its edge and how thick its edge is")
{
    RecordingCanvas canvas;
    const Box bubble = {100, 80, 240, 90};
    canvas.fillBox(SCREEN, CAVE);
    canvas.drawRoundedBox(bubble, 12, PLATE, CHALK, 2);
    canvas.drawText("Attack 9", {110, 100, 220, 40}, TextSize::Medium,
                    Align::Center, CHALK, Weight::SemiBold);

    const std::vector<Call> rounded = canvas.callsOf(CallKind::RoundedBox);
    REQUIRE(rounded.size() == 1);
    CHECK(rounded[0].place == 1);
    CHECK(rounded[0].box == bubble);
    CHECK(rounded[0].radius == 12);
    CHECK(rounded[0].color == PLATE);
    CHECK(rounded[0].edge == CHALK);
    CHECK(rounded[0].thickness == 2);
    CHECK(callText(rounded[0]) ==
          "#1 RoundedBox {100, 80, 240, 90} radius 12 1c1814ff edge e6dcc8ff "
          "2 thick");

    // It's a call of its own kind, not a FillBox or an OutlineBox
    CHECK(canvas.callsOf(CallKind::FillBox).size() == 1);
    CHECK(canvas.callsOf(CallKind::OutlineBox).empty());

    // It's drawn where its box is, over what was drawn before it and under
    // what's drawn after it, and the text in it is inside it
    const std::vector<Call> under = canvas.callsAt({200, 120});
    REQUIRE(under.size() == 3);
    CHECK(under[0].kind == CallKind::FillBox);
    CHECK(under[1].kind == CallKind::RoundedBox);
    CHECK(under[2].kind == CallKind::Text);
    CHECK(canvas.callsAt({90, 120}).size() == 1);
    CHECK(canvas.callsInside(bubble).size() == 2);
    CHECK(linesText(canvas.textsInside(bubble)) == "[Attack 9]");

    // and what no canvas would draw is recorded as it was given
    canvas.drawRoundedBox({0, 0, 0, 40}, -3, PLATE, CHALK, 0);
    const Call& last = canvas.calls().back();
    CHECK(last.kind == CallKind::RoundedBox);
    CHECK(last.box == Box{0, 0, 0, 40});
    CHECK(last.radius == -3);
    CHECK(last.thickness == 0);
    CHECK(canvas.callsAt({0, 10}).size() == 1);
}

TEST_CASE("A glow is recorded with its middle, its radius and its color, "
          "and the square round the units it can reach as its box")
{
    RecordingCanvas canvas;
    canvas.drawGlow({640, 360}, 6, EMBER);
    canvas.drawGlow({20, 30}, 1, DUST);
    canvas.drawGlow({500, 500}, 0, DUST);
    canvas.drawGlow({500, 500}, -4, DUST);

    const std::vector<Call> glows = canvas.callsOf(CallKind::Glow);
    REQUIRE(glows.size() == 4);
    CHECK(glows[0].middle == Point{640, 360});
    CHECK(glows[0].radius == 6);
    CHECK(glows[0].color == EMBER);
    CHECK(callText(glows[0]) == "#0 Glow {640, 360} radius 6 ffc864b4");

    // Its box holds the units less than its radius from its middle, across
    // and down, so one that reaches 6 is 11 units across, and one that
    // reaches 1 is its middle unit alone
    CHECK(glows[0].box == Box{635, 355, 11, 11});
    CHECK(glows[1].box == Box{20, 30, 1, 1});
    CHECK(canvas.callsAt({640, 360}).size() == 1);
    CHECK(canvas.callsAt({645, 365}).size() == 1);
    CHECK(canvas.callsAt({646, 360}).empty());
    CHECK(canvas.callsAt({634, 360}).empty());
    CHECK(canvas.callsInside({635, 355, 11, 11}).size() == 1);
    CHECK(canvas.callsInside({636, 355, 11, 11}).empty());

    // One that reaches 0 or less is recorded as it was given, and covers
    // nothing, so it's at no point
    CHECK(glows[2].radius == 0);
    CHECK(glows[3].radius == -4);
    CHECK(glows[3].middle == Point{500, 500});
    CHECK(canvas.callsAt({500, 500}).empty());

    // and a glow draws no text
    CHECK(canvas.texts().empty());
}

TEST_CASE("Tinted pictures, rounded boxes and glows are drawn in order "
          "with every other call, and turned as every other call is")
{
    RecordingCanvas canvas;
    canvas.drawPicture("caves/upper", SCREEN);
    canvas.drawGlow({300, 400}, 4, DUST);
    canvas.drawPicture(CRAWLER, {700, 200, 200, 200}, DIM);
    canvas.lightScreen(2);
    canvas.turn({640, 600}, 120);
    canvas.drawRoundedBox({600, 520, 80, 110}, 8, PLATE, CHALK, 1);
    canvas.drawGlow({640, 560}, 10, EMBER);
    canvas.unturn();
    canvas.drawRoundedBox({100, 100, 200, 60}, 10, PLATE, CHALK, 2);

    const std::vector<Call>& calls = canvas.calls();
    const std::vector<CallKind> kinds = {
        CallKind::Picture,    CallKind::Glow, CallKind::Picture,
        CallKind::Light,      CallKind::RoundedBox, CallKind::Glow,
        CallKind::RoundedBox};
    REQUIRE(calls.size() == kinds.size());
    for (std::size_t place = 0; place < calls.size(); ++place)
    {
        CAPTURE(calls[place]);
        CHECK(calls[place].place == place);
        CHECK(calls[place].kind == kinds[place]);
    }

    // So the lamplight lights the figure drawn tinted and the dust before
    // it, as a screen draws them, and the turn turns what's drawn in it
    CHECK(calls[2].tint == DIM);
    CHECK(calls[1].place < calls[3].place);
    CHECK(calls[2].place < calls[3].place);
    const std::vector<Turn> turned = {{{640, 600}, 120}};
    CHECK(calls[1].turns.empty());
    CHECK(calls[4].turns == turned);
    CHECK(calls[5].turns == turned);
    CHECK(calls[6].turns.empty());
}
