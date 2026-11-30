// The real canvas's turns, from Chapter 28, checked in its own harness: what's
// drawn between turn() and unturn() is turned about its point, as a card in
// the fanned hand is, boxes, text and pictures alike, and nothing drawn
// after it is, and a turned picture's edges are smooth
#include <cmath>     // std::cos and std::sin, for where a turn takes a point
#include <cstdlib>   // std::abs, for colors near enough
#include <string>    // std::string, for the pictures' folder
#include <vector>    // std::vector, for the turns a call records
#include "doctest/doctest.h"
#include "CanvasHelpers.h"
#include "../contracts/RecordingCanvas.h"

using namespace screen::draw;

// The colors these tests draw in
constexpr Color BLACK = {0, 0, 0};
constexpr Color RED = {220, 40, 30};
constexpr Color WHITE = {255, 255, 255};
constexpr Color GREEN = {30, 200, 40};
constexpr Color BLUE = {40, 60, 220};

// A quarter turn, in thousandths of a radian, as near as a whole number of
// them comes
constexpr int QUARTER = 1571;

TEST_CASE("The real canvas turns a box drawn between turn() and unturn() "
          "about its point, and nothing drawn after them")
{
    // A bar 100 across and 20 down, its middle at (400, 300), turned a
    // quarter about its middle, stands 20 across and 100 down
    TestScreen screen;
    screen.canvas().turn({400, 300}, QUARTER);
    screen.canvas().fillBox({350, 290, 100, 20}, RED);
    screen.canvas().unturn();
    CHECK(screen.allAre({391, 251, 18, 98}, RED));
    CHECK(screen.allAre({350, 290, 38, 20}, BLACK));
    CHECK(screen.allAre({412, 290, 38, 20}, BLACK));

    // and after unturn(), a box is upright again
    screen.canvas().fillBox({100, 100, 40, 10}, RED);
    CHECK(screen.allAre({100, 100, 40, 10}, RED));
    CHECK(screen.allAre({100, 111, 40, 10}, BLACK));
}

TEST_CASE("A small turn leans a box clockwise about its point, and its "
          "outline with it")
{
    // A tenth of a radian clockwise: the box's left side rises and its
    // right side falls, so the turned box covers what's just above the
    // upright box's top left corner, and beside its top right corner, and
    // not what's just inside its top left corner, nor its bottom right
    TestScreen screen;
    screen.canvas().turn({300, 300}, 100);
    screen.canvas().fillBox({200, 250, 200, 100}, RED);
    screen.canvas().outlineBox({200, 250, 200, 100}, WHITE, 2);
    screen.canvas().unturn();
    CHECK(screen.pixel(300, 300) == RED);
    CHECK(screen.pixel(215, 246) != BLACK);
    CHECK(screen.pixel(401, 262) != BLACK);
    CHECK(screen.pixel(200, 255) == BLACK);
    CHECK(screen.pixel(398, 335) == BLACK);

    // Its outline runs along the turned edges: the top edge, a quarter of
    // the way along, is above the upright one's
    CHECK(brightness(screen.pixel(250, 245)) > brightness(RED) + 100);
}

TEST_CASE("Text and a picture drawn turned are turned whole, about the "
          "point")
{
    // A line of text across, turned a quarter, stands down the screen
    TestScreen screen;
    screen.canvas().turn({400, 300}, QUARTER);
    screen.canvas().drawText("Wickdown Wickdown", {250, 285, 300, 30},
                             TextSize::Small, Align::Center, WHITE,
                             Weight::SemiBold);
    screen.canvas().unturn();
    const Box text = screen.drawnIn(SCREEN, BLACK);
    CAPTURE(text);
    CHECK(text.height > 3 * text.width);
    CHECK(text.x < 400);
    CHECK(text.x + text.width > 400);

    // A card's painting, 4 by 3, turned a quarter, is 3 by 4
    TestScreen painted(PICTURES_DIR);
    painted.canvas().turn({400, 300}, QUARTER);
    painted.canvas().drawPicture("cards/pick_swing", {320, 240, 160, 120});
    painted.canvas().unturn();
    const Box picture = painted.drawnIn(SCREEN, BLACK);
    CAPTURE(picture);
    CHECK(picture.width >= 118);
    CHECK(picture.width <= 124);
    CHECK(picture.height >= 158);
    CHECK(picture.height <= 164);
}

TEST_CASE("Turns nest, and the recording canvas records each call where "
          "it was drawn, with the turns it was drawn in")
{
    // Two quarter turns about the same point are a half turn: a box to the
    // right of the point is drawn to its left
    TestScreen screen;
    screen.canvas().turn({400, 300}, QUARTER);
    screen.canvas().turn({400, 300}, QUARTER);
    screen.canvas().fillBox({450, 290, 40, 20}, RED);
    screen.canvas().unturn();
    screen.canvas().unturn();
    CHECK(screen.allAre({312, 292, 36, 16}, RED));
    CHECK(screen.allAre({450, 290, 40, 20}, BLACK));

    // The recording canvas records the box where it was drawn, before it's
    // turned, with its turns, the outermost first, and nothing after them
    RecordingCanvas recording;
    recording.turn({400, 300}, QUARTER);
    recording.turn({300, 200}, -100);
    recording.fillBox({450, 290, 40, 20}, RED);
    recording.unturn();
    recording.fillBox({100, 100, 40, 10}, RED);
    recording.unturn();
    recording.fillBox({200, 100, 40, 10}, RED);
    recording.unturn();
    REQUIRE(recording.calls().size() == 3);
    CHECK(recording.calls()[0].box == Box{450, 290, 40, 20});
    CHECK(recording.calls()[0].turns ==
          std::vector<Turn>{{{400, 300}, QUARTER}, {{300, 200}, -100}});
    CHECK(recording.calls()[1].turns ==
          std::vector<Turn>{{{400, 300}, QUARTER}});
    CHECK(recording.calls()[2].turns.empty());
}

TEST_CASE("A turned picture's edges are smoothed over a pixel, as a turned "
          "box's are")
{
    // A picture of nothing but white, saved where a canvas finds it
    const std::string folder = std::string(WORK_DIR) + "/pictures";
    REQUIRE(madeFolder(folder + "/test"));
    SDL_Surface* art = SDL_CreateSurface(64, 64, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    SDL_FillSurfaceRect(art, nullptr,
                        SDL_MapSurfaceRGBA(art, 255, 255, 255, 255));
    REQUIRE(SDL_SavePNG(art, (folder + "/test/white.png").c_str()));
    SDL_DestroySurface(art);

    // Turned a tenth of a radian over black, and a white box beside it,
    // turned the same: along every row through their middles, the unit at
    // each edge of each is mostly part covered, neither black nor white,
    // as an edge smoothed over a pixel is, where one left rough isn't
    TestScreen screen(folder);
    screen.canvas().turn({400, 300}, 100);
    screen.canvas().drawPicture("test/white", {300, 200, 200, 200});
    screen.canvas().unturn();
    screen.canvas().turn({900, 300}, 100);
    screen.canvas().fillBox({800, 200, 200, 200}, WHITE);
    screen.canvas().unturn();
    const auto partly = [](Color color)
    {
        return brightness(color) > 0 && brightness(color) < 3 * 255;
    };
    for (const int middle : {400, 900})
    {
        CAPTURE(middle);
        int rows = 0;
        int smooth = 0;
        for (int y = 230; y < 370; y += 5)
        {
            int left = middle - 200;
            while (left < middle && screen.pixel(left, y) == BLACK)
            {
                ++left;
            }
            int right = middle + 200;
            while (right > middle && screen.pixel(right, y) == BLACK)
            {
                --right;
            }
            ++rows;
            smooth += partly(screen.pixel(left, y)) &&
                              partly(screen.pixel(right, y))
                          ? 1
                          : 0;
        }
        CHECK(4 * smooth >= 3 * rows);
    }
}

TEST_CASE("A turned picture, its edges smoothed, is still the right way "
          "round, each part of it where the turn takes it")
{
    // A picture of four colors, one in each quarter, clockwise from the
    // top left, saved where a canvas finds it
    const std::string folder = std::string(WORK_DIR) + "/pictures";
    REQUIRE(madeFolder(folder + "/test"));
    SDL_Surface* art = SDL_CreateSurface(64, 32, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    const SDL_Rect quarters[] = {
        {0, 0, 32, 16}, {32, 0, 32, 16}, {32, 16, 32, 16}, {0, 16, 32, 16}};
    const Color colors[] = {RED, GREEN, BLUE, WHITE};
    for (int quarter = 0; quarter < 4; ++quarter)
    {
        const Color& color = colors[quarter];
        SDL_FillSurfaceRect(art, &quarters[quarter],
                            SDL_MapSurfaceRGBA(art, color.r, color.g,
                                               color.b, 255));
    }
    REQUIRE(SDL_SavePNG(art, (folder + "/test/quarters.png").c_str()));
    SDL_DestroySurface(art);

    // Turned a tenth of a radian about its middle, the middle of each
    // quarter is that quarter's color, where the turn takes it
    TestScreen screen(folder);
    screen.canvas().turn({400, 300}, 100);
    screen.canvas().drawPicture("test/quarters", {300, 250, 200, 100});
    screen.canvas().unturn();
    const double cosine = std::cos(0.1);
    const double sine = std::sin(0.1);
    const int across[] = {-50, 50, 50, -50};
    const int down[] = {-25, -25, 25, 25};
    for (int quarter = 0; quarter < 4; ++quarter)
    {
        CAPTURE(quarter);
        const int x =
            static_cast<int>(400 + across[quarter] * cosine -
                             down[quarter] * sine);
        const int y =
            static_cast<int>(300 + across[quarter] * sine +
                             down[quarter] * cosine);
        const Color drawn = screen.pixel(x, y);
        const Color& color = colors[quarter];
        CAPTURE(drawn);
        CHECK(std::abs(drawn.r - color.r) <= 8);
        CHECK(std::abs(drawn.g - color.g) <= 8);
        CHECK(std::abs(drawn.b - color.b) <= 8);
    }
}
