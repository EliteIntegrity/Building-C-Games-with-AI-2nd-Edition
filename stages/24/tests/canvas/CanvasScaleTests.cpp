// From playtest 4: the real canvas's text in a window that scales the game
// up, checked in its own harness: it's drawn from the font at the size it
// takes in the window's pixels, never a small size scaled up, so large
// words are as crisp as small ones, and it measures as it always did; and
// a picture shrunk a long way is smooth
#include <algorithm> // std::max, for where the word ends
#include <cstdlib>   // std::abs, for how far apart two values are
#include <memory>    // std::unique_ptr, for the canvas
#include <string>    // std::string, for the word
#include <SDL3/SDL.h>
#include "doctest/doctest.h"
#include "CanvasHelpers.h"

using namespace screen::draw;

namespace
{

// How many pixels a game unit is in the window these tests draw in, twice
// the game's size, as a maximized window on a large screen is
constexpr int SCALE = 2;

// The brightness of the pixel at this point of a surface, from 0 to 255:
// its red, as the white text on black that these tests draw has
int redAt(SDL_Surface* surface, int x, int y)
{
    Uint8 r = 0;
    Uint8 g = 0;
    Uint8 b = 0;
    Uint8 a = 0;
    SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a);
    return r;
}

}

TEST_CASE("In a window that scales the game up, text is drawn from the font "
          "at the size it takes there, and still measures in game units")
{
    SDL_Surface* window = SDL_CreateSurface(
        SCREEN_WIDTH * SCALE, SCREEN_HEIGHT * SCALE, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(window != nullptr);
    SDL_Renderer* renderer = SDL_CreateSoftwareRenderer(window);
    REQUIRE(renderer != nullptr);
    REQUIRE(SDL_SetRenderLogicalPresentation(
        renderer, SCREEN_WIDTH, SCREEN_HEIGHT,
        SDL_LOGICAL_PRESENTATION_LETTERBOX));
    auto canvas = std::make_unique<SdlCanvas>(openFonts(), "");
    canvas->attach(renderer);
    canvas->startFrame();
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // It measures as it does at a pixel a unit
    const std::string word = "Won";
    CHECK(canvas->lineWidth(word, TextSize::Huge, Weight::SemiBold) ==
          measuringCanvas().lineWidth(word, TextSize::Huge,
                                      Weight::SemiBold));

    // A Huge word drawn at 100, 100, in white on black, is drawn from the
    // font at twice Huge's size, whose letters' edges are a pixel wide, not
    // two, as they'd be if a Huge word were scaled up: of the pixels it
    // lights, about one in eight is partly lit, against one in two scaled
    // up, as the fonts measured when this was written
    const int height = canvas->lineHeight(TextSize::Huge);
    const int width = canvas->lineWidth(word, TextSize::Huge,
                                        Weight::SemiBold);
    canvas->drawText(word, {100, 100, 400, height}, TextSize::Huge,
                     Align::Left, {255, 255, 255, 255}, Weight::SemiBold);
    SDL_FlushRenderer(renderer);
    int partly = 0;
    int fully = 0;
    int right = 0;
    for (int y = 100 * SCALE; y < (100 + height) * SCALE; ++y)
    {
        for (int x = 90 * SCALE; x < 520 * SCALE; ++x)
        {
            const int red = redAt(window, x, y);
            partly += red > 40 && red <= 215 ? 1 : 0;
            fully += red > 215 ? 1 : 0;
            right = red > 40 ? std::max(right, x) : right;
        }
    }
    REQUIRE(fully > 0);
    CHECK(partly * 4 < fully);

    // and it ends where it measures, in the window's pixels, but for the
    // space after its last letter
    CHECK(std::abs(right + 1 - (100 + width) * SCALE) <= width * SCALE / 10);

    canvas.reset();
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(window);
}

TEST_CASE("A picture drawn much smaller than its file is drawn smoothly, "
          "each pixel the average of what it covers")
{
    // A picture of white lines on black, every fourth row and column, which
    // a quarter of its size covers 7 of every 16 pixels of in white. Drawn
    // that small with linear scaling alone, each pixel would take its color
    // from the few it fell between, and come out black or white
    const std::string folder = std::string(WORK_DIR) + "/pictures";
    REQUIRE(SDL_CreateDirectory((folder + "/test").c_str()));
    SDL_Surface* art = SDL_CreateSurface(64, 64, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    for (int y = 0; y < 64; ++y)
    {
        for (int x = 0; x < 64; ++x)
        {
            const Uint8 shade = x % 4 == 0 || y % 4 == 0 ? 255 : 0;
            SDL_WriteSurfacePixel(art, x, y, shade, shade, shade, 255);
        }
    }
    REQUIRE(SDL_SavePNG(art, (folder + "/test/lines.png").c_str()));
    SDL_DestroySurface(art);

    TestScreen screen(folder);
    screen.canvas().drawPicture("test/lines", {200, 200, 16, 16});
    for (const Point point : {Point{204, 204}, Point{207, 210},
                              Point{211, 205}})
    {
        CAPTURE(point.x);
        CAPTURE(point.y);
        const int red = screen.pixel(point.x, point.y).r;
        CHECK(red > 80);
        CHECK(red < 145);
    }
}
