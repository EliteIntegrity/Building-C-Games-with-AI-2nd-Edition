// The real canvas's tinted pictures, rounded boxes and glows, from Chapter
// 29, checked in its own harness, unit by unit, as Canvas.h says each is
// drawn: white at full alpha draws a picture as it was, a gray darkens it
// evenly, black to a silhouette, a red reddens it and less alpha fades it,
// turned or not; a glow is brightest at its middle and gone at its edge,
// and from the look survey's seams, one that adds its light never darkens
// what's under it; and a rounded box leaves its corners clear. SDL's
// software renderer, which the harness draws with, puts each corner of a
// triangle on a whole pixel, so a glow's middle, or a curve drawn as
// triangles, may land up to a unit up and to the left of where it would be
// on a screen, and the checks of them leave room for that
#include <cstdlib>   // std::abs, for colors near enough
#include <string>    // std::string, for the pictures' folder
#include "doctest/doctest.h"
#include "CanvasHelpers.h"

using namespace screen::draw;

namespace
{

// The colors these tests draw in, and paint their pictures in
constexpr Color BLACK = {0, 0, 0};
constexpr Color WHITE = {255, 255, 255};
constexpr Color RED = {220, 40, 30};
constexpr Color GREEN = {30, 200, 40};
constexpr Color PALE = {200, 200, 200};

// The tints these tests draw pictures in: a half gray and a three-quarter
// one, as the Light falls; a red, as a figure that's hit; and white half
// faded, as a figure that falls
constexpr Color HALF_GRAY = {128, 128, 128, 255};
constexpr Color LIGHT_GRAY = {191, 191, 191, 255};
constexpr Color HURT = {255, 128, 128, 255};
constexpr Color FALLING = {255, 255, 255, 128};

// A creature's painting, cut out of its background, and a box it's drawn in
const std::string CRAWLER = "enemies/pale_crawler";
constexpr Box FIGURE = {100, 100, 160, 160};

// Saves a picture this many pixels wide and high, of this color on its left
// half and the same as clear as this on its right, where a canvas finds it
// in the harness's own pictures' folder, as test/<name>, and gives that
// folder
std::string savePicture(const std::string& name, int width, int height,
                        Color color, int rightAlpha)
{
    const std::string folder = std::string(WORK_DIR) + "/pictures";
    REQUIRE(madeFolder(folder + "/test"));
    SDL_Surface* art = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    const SDL_Rect left = {0, 0, width / 2, height};
    const SDL_Rect right = {width / 2, 0, width - width / 2, height};
    SDL_FillSurfaceRect(art, &left,
                        SDL_MapSurfaceRGBA(art, color.r, color.g, color.b,
                                           255));
    SDL_FillSurfaceRect(art, &right,
                        SDL_MapSurfaceRGBA(art, color.r, color.g, color.b,
                                           static_cast<Uint8>(rightAlpha)));
    REQUIRE(SDL_SavePNG(art, (folder + "/test/" + name + ".png").c_str()));
    SDL_DestroySurface(art);
    return folder;
}

// How many units in this area differ between two screens
int unitsDiffering(TestScreen& one, TestScreen& other, const Box& area)
{
    int differing = 0;
    for (int y = area.y; y < area.y + area.height; ++y)
    {
        for (int x = area.x; x < area.x + area.width; ++x)
        {
            if (!(one.pixel(x, y) == other.pixel(x, y)))
            {
                ++differing;
            }
        }
    }
    return differing;
}

// Whether two colors are within this much of each other in every part
bool near(Color one, Color other, int within)
{
    return std::abs(one.r - other.r) <= within &&
           std::abs(one.g - other.g) <= within &&
           std::abs(one.b - other.b) <= within;
}

}

TEST_CASE("A picture tinted white at full alpha is drawn exactly as "
          "drawPicture() draws it")
{
    TestScreen plain(PICTURES_DIR);
    plain.canvas().drawPicture(CRAWLER, FIGURE);
    const Box drawn = plain.drawnIn({0, 0, 400, 400}, BLACK);
    REQUIRE(drawn.width > 0);
    TestScreen tinted(PICTURES_DIR);
    tinted.canvas().drawPicture(CRAWLER, FIGURE, WHITE);
    CHECK(tinted.drawnIn({0, 0, 400, 400}, BLACK) == drawn);
    CHECK(unitsDiffering(plain, tinted, FIGURE) == 0);
}

TEST_CASE("A gray tint darkens a picture evenly, by as much as it says, as "
          "the Light falls")
{
    // Green all over, drawn at its own size on black, and green half clear
    // on its right, darkened as much there, and still blended with the
    // black under it
    const std::string folder = savePicture("green", 16, 16, GREEN, 255);
    savePicture("faint", 16, 16, GREEN, 128);
    TestScreen screen(folder);
    screen.canvas().drawPicture("test/green", {300, 300, 16, 16}, HALF_GRAY);
    screen.canvas().drawPicture("test/green", {400, 300, 16, 16},
                                LIGHT_GRAY);
    screen.canvas().drawPicture("test/faint", {500, 300, 16, 16}, HALF_GRAY);
    const Color half = {15, 100, 20};
    const Color threeQuarters = {22, 150, 30};
    const Color faint = {8, 50, 10};
    CAPTURE(screen.pixel(308, 308));
    CAPTURE(screen.pixel(408, 308));
    CAPTURE(screen.pixel(512, 308));
    CHECK(near(screen.pixel(308, 308), half, 2));
    CHECK(near(screen.pixel(408, 308), threeQuarters, 2));
    CHECK(near(screen.pixel(504, 308), half, 2));
    CHECK(near(screen.pixel(512, 308), faint, 2));
}

TEST_CASE("A black tint draws a picture black where it's painted, a "
          "silhouette, and leaves what's under it where it's clear")
{
    // Green on the left, and clear on the right, drawn at its own size on
    // white
    const std::string folder = savePicture("half", 32, 16, GREEN, 0);
    TestScreen screen(folder);
    screen.clear(WHITE);
    screen.canvas().drawPicture("test/half", {300, 300, 32, 16}, BLACK);
    CHECK(screen.allAre({300, 300, 16, 16}, BLACK));
    CHECK(screen.allAre({316, 300, 16, 16}, WHITE));
    CHECK(screen.drawnIn({280, 280, 80, 60}, WHITE) == Box{300, 300, 16, 16});

    // A real painting is a silhouette: every unit of it a gray, from black
    // where it's painted to the white under it where it's clear, and some
    // of it black
    TestScreen painted(PICTURES_DIR);
    painted.clear(WHITE);
    painted.canvas().drawPicture(CRAWLER, FIGURE, BLACK);
    int black = 0;
    int colored = 0;
    for (int y = FIGURE.y; y < FIGURE.y + FIGURE.height; ++y)
    {
        for (int x = FIGURE.x; x < FIGURE.x + FIGURE.width; ++x)
        {
            const Color unit = painted.pixel(x, y);
            black += unit == BLACK ? 1 : 0;
            colored += unit.r == unit.g && unit.g == unit.b ? 0 : 1;
        }
    }
    CHECK(black > FIGURE.width * FIGURE.height / 10);
    CHECK(colored == 0);
}

TEST_CASE("A tint leaning to red reddens a picture, as a figure that's hit "
          "is: its red kept and the rest taken down")
{
    // A pale gray, and the green, drawn at their own size on black
    const std::string folder = savePicture("pale", 16, 16, PALE, 255);
    savePicture("green", 16, 16, GREEN, 255);
    TestScreen screen(folder);
    screen.canvas().drawPicture("test/pale", {300, 300, 16, 16}, HURT);
    screen.canvas().drawPicture("test/green", {400, 300, 16, 16}, HURT);
    CAPTURE(screen.pixel(308, 308));
    CAPTURE(screen.pixel(408, 308));
    CHECK(near(screen.pixel(308, 308), Color{200, 100, 100}, 2));
    CHECK(near(screen.pixel(408, 308), Color{30, 100, 20}, 2));
}

TEST_CASE("A tint with less alpha fades a picture, as a figure that falls "
          "fades, and one with none draws nothing")
{
    // The green, and the green half clear on its right, on white: half
    // faded, the white shows half through the green, and three quarters
    // through the half that was half clear
    const std::string folder = savePicture("green", 16, 16, GREEN, 255);
    savePicture("faint", 16, 16, GREEN, 128);
    TestScreen screen(folder);
    screen.clear(WHITE);
    screen.canvas().drawPicture("test/green", {300, 300, 16, 16}, FALLING);
    screen.canvas().drawPicture("test/faint", {400, 300, 16, 16}, FALLING);
    screen.canvas().drawPicture("test/green", {500, 300, 16, 16},
                                Color{255, 255, 255, 0});
    CAPTURE(screen.pixel(308, 308));
    CAPTURE(screen.pixel(412, 308));
    CHECK(near(screen.pixel(308, 308), Color{142, 227, 147}, 3));
    CHECK(near(screen.pixel(404, 308), Color{142, 227, 147}, 3));
    CHECK(near(screen.pixel(412, 308), Color{199, 241, 201}, 3));
    CHECK(screen.allAre({500, 300, 16, 16}, WHITE));
}

TEST_CASE("A picture tinted and turned is tinted as one drawn upright")
{
    // SDL draws a turned picture's triangles with their corners' colors,
    // and not the picture's own color and alpha mods, so its tint must
    // reach them: darkened on black, and faded on white
    const std::string folder = savePicture("green", 16, 16, GREEN, 255);
    TestScreen dark(folder);
    dark.canvas().turn({332, 332}, 100);
    dark.canvas().drawPicture("test/green", {300, 300, 64, 64}, HALF_GRAY);
    dark.canvas().unturn();
    TestScreen faded(folder);
    faded.clear(WHITE);
    faded.canvas().turn({332, 332}, 100);
    faded.canvas().drawPicture("test/green", {300, 300, 64, 64}, FALLING);
    faded.canvas().unturn();
    CAPTURE(dark.pixel(332, 332));
    CAPTURE(faded.pixel(332, 332));
    CHECK(near(dark.pixel(332, 332), Color{15, 100, 20}, 3));
    CHECK(near(faded.pixel(332, 332), Color{142, 227, 147}, 3));
}
TEST_CASE("A glow is brightest at its middle, falls as it goes out, to a "
          "quarter halfway, and is gone at its edge")
{
    constexpr int RADIUS = 40;
    TestScreen screen;
    screen.canvas().drawGlow({640, 360}, RADIUS, WHITE);
    const int middle = brightness(screen.pixel(640, 360));
    CHECK(middle >= brightness(WHITE) * 9 / 10);
    for (const Point next : {Point{639, 359}, Point{640, 359}, Point{641, 359},
                             Point{639, 360}, Point{641, 360}, Point{639, 361},
                             Point{640, 361}, Point{641, 361}})
    {
        CAPTURE(next);
        CHECK(brightness(screen.pixel(next.x, next.y)) <= middle + 3);
    }

    // Out from the middle each way, never brighter further out, but by the
    // odd level a step's rounding gives, about a quarter as bright halfway,
    // and nothing at the radius or beyond
    for (const Point way : {Point{1, 0}, Point{-1, 0}, Point{0, 1},
                            Point{0, -1}})
    {
        CAPTURE(way);
        int before = middle;
        for (int out = 1; out <= RADIUS + 3; ++out)
        {
            CAPTURE(out);
            const int now = brightness(
                screen.pixel(640 + way.x * out, 360 + way.y * out));
            CHECK(now <= before + 3);
            if (out == RADIUS / 2)
            {
                CHECK(now >= brightness(WHITE) * 18 / 100);
                CHECK(now <= brightness(WHITE) * 32 / 100);
            }
            if (out >= RADIUS)
            {
                CHECK(now == 0);
            }
            before = now;
        }
    }

    // and nothing of it is outside the units less than its radius from its
    // middle, across and down, or past its radius on a slant, though the
    // faintest of those it reaches may round to nothing
    const Box drawn = screen.drawnIn({560, 280, 160, 160}, BLACK);
    CAPTURE(drawn);
    CHECK(drawn.x >= 601);
    CHECK(drawn.y >= 321);
    CHECK(drawn.x + drawn.width <= 680);
    CHECK(drawn.y + drawn.height <= 400);
    CHECK(drawn.width >= 2 * RADIUS * 3 / 4);
    for (const Point corner : {Point{669, 389}, Point{611, 331},
                               Point{669, 331}, Point{611, 389}})
    {
        CAPTURE(corner);
        CHECK(screen.pixel(corner.x, corner.y) == BLACK);
    }
}

TEST_CASE("A glow covers as much as its color's alpha says at its middle, "
          "one that reaches 1 is no more than its middle, and one that "
          "reaches 0 or less draws nothing")
{
    // Black at half its alpha, on white, leaves its middle about half gray
    TestScreen screen;
    screen.clear(WHITE);
    screen.canvas().drawGlow({200, 200}, 20, Color{0, 0, 0, 128});
    const Color middle = screen.pixel(200, 200);
    CAPTURE(middle);
    CHECK(near(middle, Color{127, 127, 127}, 12));
    CHECK(screen.pixel(220, 200) == WHITE);

    // One that reaches 1 lights its middle unit, and none a unit further
    // out than the renderer's whole pixels take it
    screen.clear(BLACK);
    screen.canvas().drawGlow({900, 200}, 1, RED);
    const Box dot = screen.drawnIn({880, 180, 40, 40}, BLACK);
    CAPTURE(dot);
    CHECK(brightness(screen.pixel(900, 200)) > 0);
    CHECK(dot.x >= 899);
    CHECK(dot.y >= 199);
    CHECK(dot.x + dot.width <= 901);
    CHECK(dot.y + dot.height <= 201);
    screen.canvas().drawGlow({600, 200}, 0, WHITE);
    screen.canvas().drawGlow({700, 200}, -5, WHITE);
    CHECK(screen.drawnIn({560, 160, 200, 80}, BLACK).width == 0);
}

TEST_CASE("From the look survey's seams, a glow that adds its light never "
          "darkens what's under it, and adds most at its middle, as an "
          "ember does on the lit wall")
{
    // An ember on a wall bluer than it: blended, it would take some of the
    // wall's blue away at its middle, as a glow drawn as drawGlow() does
    constexpr Color WALL = {120, 100, 140};
    constexpr Color EMBER = {255, 196, 104, 255};
    constexpr Box AROUND = {600, 320, 81, 81};
    TestScreen blended;
    blended.clear(WALL);
    blended.canvas().drawGlow({640, 360}, 20, EMBER);
    CHECK(blended.pixel(640, 360).b < WALL.b);

    // Added, it never takes any of any part of any unit away
    TestScreen screen;
    screen.clear(WALL);
    screen.canvas().addGlow({640, 360}, 20, EMBER);
    for (int y = AROUND.y; y < AROUND.y + AROUND.height; ++y)
    {
        for (int x = AROUND.x; x < AROUND.x + AROUND.width; ++x)
        {
            const Color unit = screen.pixel(x, y);
            if (unit.r < WALL.r || unit.g < WALL.g || unit.b < WALL.b)
            {
                CAPTURE(x);
                CAPTURE(y);
                CAPTURE(unit);
                CHECK(false);
            }
        }
    }

    // It adds all of its light at its middle, up to 255 at the most, a
    // quarter of it halfway out, and none at its radius or beyond
    const Color middle = screen.pixel(640, 360);
    CAPTURE(middle);
    CHECK(middle.r == 255);
    CHECK(middle.g == 255);
    CHECK(std::abs(middle.b - (WALL.b + EMBER.b)) <= 16);
    const Color halfway = screen.pixel(650, 360);
    CAPTURE(halfway);
    CHECK(std::abs(halfway.b - (WALL.b + EMBER.b / 4)) <= 10);
    CHECK(screen.pixel(661, 360) == WALL);
    CHECK(screen.pixel(640, 381) == WALL);

    // Less alpha adds less, and black adds nothing, nor does a glow with no
    // radius or no alpha
    TestScreen half;
    half.clear(WALL);
    half.canvas().addGlow({640, 360}, 20, Color{255, 196, 104, 128});
    CHECK(std::abs(half.pixel(640, 360).b - (WALL.b + EMBER.b / 2)) <= 12);
    TestScreen none;
    none.clear(WALL);
    none.canvas().addGlow({640, 360}, 20, Color{0, 0, 0, 255});
    none.canvas().addGlow({700, 360}, 0, WHITE);
    none.canvas().addGlow({760, 360}, 20, Color{255, 255, 255, 0});
    CHECK(none.allAre({560, 300, 260, 120}, WALL));

    // and on white, it leaves white as it was
    TestScreen white;
    white.clear(WHITE);
    white.canvas().addGlow({640, 360}, 20, EMBER);
    CHECK(white.allAre(AROUND, WHITE));
}

TEST_CASE("A rounded box is filled, edged inside its box and round its "
          "corners, and leaves its corners clear")
{
    // A radius of 20 and an edge 6 thick: each corner's quarter circle is
    // about a point 20 in from each side, the edge from 14 to 20 from it
    TestScreen screen;
    const Box box = {200, 200, 200, 100};
    screen.canvas().drawRoundedBox(box, 20, RED, WHITE, 6);
    CHECK(screen.drawnIn({150, 150, 300, 200}, BLACK) == box);

    // Its corners are clear, outside the quarter circles
    for (const Box& corner : {Box{200, 200, 5, 5}, Box{395, 200, 5, 5},
                              Box{200, 295, 5, 5}, Box{395, 295, 5, 5}})
    {
        CAPTURE(corner);
        CHECK(screen.allAre(corner, BLACK));
    }

    // The edge runs along its sides, inside the box, and the fill is
    // inside the edge
    CHECK(screen.allAre({290, 200, 20, 6}, WHITE));
    CHECK(screen.allAre({290, 294, 20, 6}, WHITE));
    CHECK(screen.allAre({200, 240, 6, 20}, WHITE));
    CHECK(screen.allAre({394, 240, 6, 20}, WHITE));
    CHECK(screen.allAre({206, 220, 188, 60}, RED));
    CHECK(screen.allAre({220, 206, 160, 88}, RED));

    // and round each corner: on its slant, the unit 16.3 from the corner's
    // middle is the edge's, and the one 12.0 from it the fill's, each more
    // than a unit from where the edge's curves are
    for (const Point toward : {Point{-1, -1}, Point{1, -1}, Point{1, 1},
                               Point{-1, 1}})
    {
        CAPTURE(toward);
        const int x = toward.x < 0 ? 220 : 379;
        const int y = toward.y < 0 ? 220 : 279;
        CHECK(screen.pixel(x + 12 * toward.x, y + 12 * toward.y) == WHITE);
        CHECK(screen.pixel(x + 9 * toward.x, y + 9 * toward.y) == RED);
    }
}

TEST_CASE("A rounded box with no radius is drawn as fillBox() and "
          "outlineBox() draw it, a radius past half is taken as half, and "
          "its edge is as thick as it says")
{
    // With no radius, exactly as a box filled and then outlined
    const Box box = {100, 100, 120, 60};
    const Box around = {90, 90, 140, 80};
    TestScreen square;
    square.canvas().fillBox(box, RED);
    square.canvas().outlineBox(box, WHITE, 2);
    for (const int radius : {0, -4})
    {
        CAPTURE(radius);
        TestScreen rounded;
        rounded.canvas().drawRoundedBox(box, radius, RED, WHITE, 2);
        CHECK(unitsDiffering(square, rounded, around) == 0);
    }

    // A radius past half the height is half the height, so the box ends
    // in half circles, the middle of each end its edge, and its corners
    // clear
    TestScreen half;
    half.canvas().drawRoundedBox(box, 30, RED, WHITE, 2);
    TestScreen past;
    past.canvas().drawRoundedBox(box, 500, RED, WHITE, 2);
    CHECK(past.drawnIn(around, BLACK) == box);
    CHECK(unitsDiffering(half, past, around) == 0);
    CHECK(past.pixel(100, 130) == WHITE);
    CHECK(past.pixel(219, 130) == WHITE);
    CHECK(past.pixel(160, 130) == RED);
    CHECK(past.allAre({100, 100, 6, 6}, BLACK));
    CHECK(past.allAre({214, 154, 6, 6}, BLACK));

    // With no thickness, no edge, and edges that would meet in the middle
    // cover the whole of it
    TestScreen bare;
    bare.canvas().drawRoundedBox(box, 10, RED, WHITE, 0);
    CHECK(bare.allAre({100, 110, 120, 40}, RED));
    CHECK(bare.allAre({110, 100, 100, 60}, RED));
    CHECK(bare.allAre({100, 100, 2, 2}, BLACK));
    TestScreen thick;
    thick.canvas().drawRoundedBox(box, 10, RED, WHITE, 30);
    CHECK(thick.allAre({100, 110, 120, 40}, WHITE));
    CHECK(thick.allAre({100, 100, 2, 2}, BLACK));

    // and a box with no width or height covers nothing
    TestScreen none;
    none.canvas().drawRoundedBox({300, 300, 0, 40}, 5, RED, WHITE, 2);
    none.canvas().drawRoundedBox({300, 300, 40, -2}, 5, RED, WHITE, 2);
    CHECK(none.drawnIn({280, 280, 80, 80}, BLACK).width == 0);
}
