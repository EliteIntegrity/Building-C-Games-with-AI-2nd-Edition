// How well the real canvas draws Chapter 29's three, checked in its own
// harness beyond the contract's cases: a rounded box's curves smoothed and
// its sides sharp, turned or not, with no fill showing past an edge that
// covers it; a glow that follows its fall at every unit, turned with the
// rest, and drawn with any renderer the canvas is given; and a picture
// tinted, upright or turned, that leaves the next one drawn untinted; and
// from Part 6's review, a glow that adds and one that covers on one canvas
#include <cmath>     // std::sqrt, for how far a unit is from a middle
#include <cstdlib>   // std::abs, for colors near enough
#include <string>    // std::string, for the pictures' folder
#include "doctest/doctest.h"
#include "CanvasHelpers.h"

using namespace screen::draw;

namespace
{

// The colors these tests draw in, and paint their picture in
constexpr Color BLACK = {0, 0, 0};
constexpr Color WHITE = {255, 255, 255};
constexpr Color RED = {220, 40, 30};
constexpr Color GREEN = {30, 200, 40};
constexpr Color NONE = {0, 0, 0, 0};
constexpr Color HALF_GRAY = {128, 128, 128, 255};

// A quarter turn, in thousandths of a radian, as near as a whole number of
// them comes
constexpr int QUARTER = 1571;

// Whether a unit is part covered by white drawn on black: neither black
// nor white
bool partly(Color color)
{
    return brightness(color) > 0 && brightness(color) < 3 * 255;
}

// Whether two colors are within this much of each other in every part
bool near(Color one, Color other, int within)
{
    return std::abs(one.r - other.r) <= within &&
           std::abs(one.g - other.g) <= within &&
           std::abs(one.b - other.b) <= within;
}

// Saves a picture of nothing but green, this many pixels wide and high,
// where a canvas finds it in the harness's own pictures' folder, as
// test/look_green, and gives that folder
std::string saveGreen(int width, int height)
{
    const std::string folder = std::string(WORK_DIR) + "/pictures";
    REQUIRE(madeFolder(folder + "/test"));
    SDL_Surface* art =
        SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    SDL_FillSurfaceRect(art, nullptr,
                        SDL_MapSurfaceRGBA(art, GREEN.r, GREEN.g, GREEN.b,
                                           255));
    REQUIRE(SDL_SavePNG(art, (folder + "/test/look_green.png").c_str()));
    SDL_DestroySurface(art);
    return folder;
}

// A glow's cover, from 0 to 255, at the unit (x, y), its middle at (mx, my)
// and reaching this far, as Canvas.h says: all of it times (1 - d / radius)
// squared
double coverAt(int x, int y, double mx, double my, int radius)
{
    const double dx = x + 0.5 - mx;
    const double dy = y + 0.5 - my;
    const double left = 1.0 - std::sqrt(dx * dx + dy * dy) / radius;
    return left > 0.0 ? 255.0 * left * left : 0.0;
}

}

TEST_CASE("A rounded box's curves are smoothed, and its straight sides are "
          "sharp to the box's edge")
{
    // White, filled only, on black: along the rows through its top left
    // curve, the first unit lit is mostly part covered, as a smoothed
    // edge's is, where a rough curve's would be white
    TestScreen screen;
    const Box box = {200, 200, 400, 300};
    screen.canvas().drawRoundedBox(box, 60, WHITE, NONE, 0);
    int rows = 0;
    int smooth = 0;
    for (int y = 204; y < 250; y += 3)
    {
        int x = box.x;
        while (x < box.x + 60 && screen.pixel(x, y) == BLACK)
        {
            ++x;
        }
        CAPTURE(y);
        CAPTURE(x);
        ++rows;
        smooth += partly(screen.pixel(x, y)) ? 1 : 0;
    }
    CHECK(4 * smooth >= 3 * rows);

    // Its sides, between the curves, are white to the box's edge, and
    // nothing is outside it
    CHECK(screen.allAre({200, 262, 1, 176}, WHITE));
    CHECK(screen.allAre({599, 262, 1, 176}, WHITE));
    CHECK(screen.allAre({262, 200, 276, 1}, WHITE));
    CHECK(screen.allAre({262, 499, 276, 1}, WHITE));
    CHECK(screen.drawnIn({150, 150, 500, 400}, BLACK) == box);
}

TEST_CASE("A rounded box drawn turned is turned whole, and its sides are "
          "smoothed, as a turned box's are")
{
    // A bar 200 across and 40 down, its middle at (400, 300), turned a
    // quarter about its middle, stands 40 across and 200 down
    TestScreen screen;
    screen.canvas().turn({400, 300}, QUARTER);
    screen.canvas().drawRoundedBox({300, 280, 200, 40}, 10, RED, WHITE, 2);
    screen.canvas().unturn();
    const Box drawn = screen.drawnIn(SCREEN, BLACK);
    CAPTURE(drawn);
    CHECK(drawn.width >= 39);
    CHECK(drawn.width <= 43);
    CHECK(drawn.height >= 199);
    CHECK(drawn.height <= 203);
    CHECK(screen.pixel(400, 300) == RED);

    // Turned a tenth of a radian, white on black: along every row through
    // its middle, the unit at each of its sides is mostly part covered
    TestScreen leaning;
    leaning.canvas().turn({400, 300}, 100);
    leaning.canvas().drawRoundedBox({300, 200, 200, 200}, 20, WHITE, NONE,
                                    0);
    leaning.canvas().unturn();
    int rows = 0;
    int smooth = 0;
    for (int y = 240; y < 360; y += 5)
    {
        int left = 200;
        while (left < 400 && leaning.pixel(left, y) == BLACK)
        {
            ++left;
        }
        int right = 600;
        while (right > 400 && leaning.pixel(right, y) == BLACK)
        {
            --right;
        }
        ++rows;
        smooth += partly(leaning.pixel(left, y)) &&
                          partly(leaning.pixel(right, y))
                      ? 1
                      : 0;
    }
    CHECK(4 * smooth >= 3 * rows);
}

TEST_CASE("A rounded box's edge, drawn over its fill, shows the fill "
          "through it when it's see-through, and none past it when not")
{
    // An edge half see-through is blended over the fill along the sides,
    // as outlineBox() over fillBox() is
    const Box box = {200, 200, 300, 120};
    const Color faint = {255, 255, 255, 128};
    TestScreen square;
    square.canvas().fillBox(box, RED);
    square.canvas().outlineBox(box, faint, 4);
    TestScreen rounded;
    rounded.canvas().drawRoundedBox(box, 20, RED, faint, 4);
    for (const Point unit : {Point{350, 200}, Point{350, 203}, Point{200, 260},
                             Point{499, 260}, Point{350, 319},
                             Point{350, 250}})
    {
        CAPTURE(unit);
        CAPTURE(rounded.pixel(unit.x, unit.y));
        CHECK(near(rounded.pixel(unit.x, unit.y),
                   square.pixel(unit.x, unit.y), 1));
    }

    // and round its curves, where the edge's smoothed rim has the red fill
    // under it too: no unit of the top left corner that's lit is gray
    int gray = 0;
    for (int y = 200; y < 220; ++y)
    {
        for (int x = 200; x < 220; ++x)
        {
            const Color unit = rounded.pixel(x, y);
            gray += brightness(unit) >= 30 && unit.r <= unit.g ? 1 : 0;
        }
    }
    CHECK(gray == 0);

    // An edge that covers all it's drawn on leaves none of a green fill
    // showing past it: every unit of the top left corner that's outside
    // the edge's inner curve, by more than a unit, is gray, from black to
    // white, with no green in it
    TestScreen covered;
    covered.canvas().drawRoundedBox(box, 30, GREEN, WHITE, 4);
    int green = 0;
    for (int y = 200; y < 230; ++y)
    {
        for (int x = 200; x < 230; ++x)
        {
            const double dx = x + 0.5 - 230.0;
            const double dy = y + 0.5 - 230.0;
            const Color unit = covered.pixel(x, y);
            if (std::sqrt(dx * dx + dy * dy) > 26.0 + 3.0 &&
                !(unit.r == unit.g && unit.g == unit.b))
            {
                ++green;
            }
        }
    }
    CHECK(green == 0);
    CHECK(covered.pixel(350, 260) == GREEN);
}

TEST_CASE("A glow follows its fall at every unit, so it's smooth, with no "
          "rings or steps")
{
    // White on black, reaching 100: each unit's brightness is the fall's
    // cover, within a few levels of it, with its middle where Canvas.h
    // puts it, or a half unit up and to the left, where SDL's software
    // renderer puts a rectangle's corner
    constexpr int RADIUS = 100;
    TestScreen screen;
    screen.canvas().drawGlow({640, 360}, RADIUS, WHITE);
    int wrong = 0;
    for (int y = 360 - RADIUS - 2; y < 360 + RADIUS + 2; ++y)
    {
        for (int x = 640 - RADIUS - 2; x < 640 + RADIUS + 2; ++x)
        {
            const double there = coverAt(x, y, 640.5, 360.5, RADIUS);
            const double shifted = coverAt(x, y, 640.0, 360.0, RADIUS);
            const double low = there < shifted ? there : shifted;
            const double high = there < shifted ? shifted : there;
            const int red = screen.pixel(x, y).r;
            if (red < low - 3.0 || red > high + 3.0)
            {
                ++wrong;
            }
        }
    }
    CHECK(wrong == 0);
}

TEST_CASE("A glow drawn turned is drawn where the turn takes its middle")
{
    // A quarter turn about (400, 300) takes the middle of the unit at
    // (500, 300) to the middle of the unit at (399, 400)
    TestScreen screen;
    screen.canvas().turn({400, 300}, QUARTER);
    screen.canvas().drawGlow({500, 300}, 10, WHITE);
    screen.canvas().unturn();
    CHECK(screen.allAre({480, 280, 40, 40}, BLACK));
    const Box drawn = screen.drawnIn(SCREEN, BLACK);
    CAPTURE(drawn);
    CHECK(drawn.width > 0);
    CHECK(std::abs(drawn.x + drawn.width / 2 - 399) <= 1);
    CHECK(std::abs(drawn.y + drawn.height / 2 - 400) <= 1);
    CHECK(brightness(screen.pixel(399, 400)) >= 3 * 255 * 8 / 10);
}

TEST_CASE("A canvas given another renderer draws its glows with that one")
{
    // A glow is drawn with the first renderer, and then, once the canvas
    // is attached to a second, with the second
    TestScreen screen;
    screen.canvas().drawGlow({100, 100}, 10, WHITE);
    CHECK(brightness(screen.pixel(100, 100)) >= 3 * 255 * 8 / 10);
    SDL_Surface* other =
        SDL_CreateSurface(SCREEN_WIDTH, SCREEN_HEIGHT, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(other != nullptr);
    SDL_Renderer* renderer = SDL_CreateSoftwareRenderer(other);
    REQUIRE(renderer != nullptr);
    screen.canvas().attach(renderer);
    screen.canvas().startFrame();
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    screen.canvas().drawGlow({100, 100}, 10, WHITE);
    SDL_FlushRenderer(renderer);
    Color drawn;
    SDL_ReadSurfacePixel(other, 100, 100, &drawn.r, &drawn.g, &drawn.b,
                         &drawn.a);
    CAPTURE(drawn);
    CHECK(brightness(drawn) >= 3 * 255 * 8 / 10);

    // The canvas lets go of what it made with the second renderer before
    // that goes
    screen.canvas().attach(nullptr);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(other);
}

TEST_CASE("A picture drawn after a tinted one, upright or turned, is drawn "
          "as it was, untinted")
{
    const std::string folder = saveGreen(16, 16);
    TestScreen screen(folder);
    screen.canvas().drawPicture("test/look_green", {300, 300, 16, 16},
                                BLACK);
    screen.canvas().drawPicture("test/look_green", {400, 300, 16, 16});
    screen.canvas().turn({532, 332}, 100);
    screen.canvas().drawPicture("test/look_green", {500, 300, 64, 64},
                                HALF_GRAY);
    screen.canvas().unturn();
    screen.canvas().drawPicture("test/look_green", {600, 300, 16, 16});
    CHECK(screen.pixel(308, 308) == BLACK);
    CHECK(screen.pixel(408, 308) == GREEN);
    CHECK(near(screen.pixel(532, 332), Color{15, 100, 20}, 3));
    CHECK(screen.pixel(608, 308) == GREEN);
}

TEST_CASE("From Part 6's review, a glow that adds and one that covers, on "
          "one canvas, each draw as their own, in either order")
{
    // Embers and dust share the glow's texture in a real frame, so a glow
    // that adds, then one that covers, then one that adds again, on the
    // same wall, must each draw as it would on its own
    constexpr Color WALL = {120, 100, 140};
    constexpr Color EMBER = {255, 196, 104, 255};
    constexpr Color SHADE = {0, 0, 0, 128};
    TestScreen screen;
    screen.clear(WALL);
    screen.canvas().addGlow({300, 360}, 20, EMBER);
    screen.canvas().drawGlow({640, 360}, 20, SHADE);
    screen.canvas().addGlow({980, 360}, 20, EMBER);
    const Color added = screen.pixel(300, 360);
    const Color covered = screen.pixel(640, 360);
    const Color again = screen.pixel(980, 360);
    CAPTURE(added);
    CAPTURE(covered);
    CAPTURE(again);

    // Added, the ember's middle takes nothing of the wall's blue away, and
    // covered, the shade's middle is about half the wall
    CHECK(added.r >= WALL.r);
    CHECK(added.g >= WALL.g);
    CHECK(added.b > WALL.b);
    CHECK(covered.r < WALL.r * 3 / 4);
    CHECK(covered.g < WALL.g * 3 / 4);
    CHECK(covered.b < WALL.b * 3 / 4);
    CHECK(again == added);
}