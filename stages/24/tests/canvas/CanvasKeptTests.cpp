// Our own tests of how the real canvas keeps its pictures, from Chapter 24,
// of what the contract's tests in CanvasAssetTests.cpp leave to it: a
// picture it couldn't load is tried again once a frame, however often it's
// drawn in it, and one drawn in every frame is never let go
#include <string>        // std::string, for folders and names
#include <SDL3/SDL.h>
#include "doctest/doctest.h"
#include "CanvasHelpers.h"

using namespace screen::draw;

namespace
{

// The colors these tests draw in
constexpr Color BLACK = {0, 0, 0};
constexpr Color BLUE = {20, 60, 220};

// Where these tests draw their picture, the shape of it, 2 by 1
constexpr Box AREA = {200, 200, 64, 32};

// How many frames in a row a picture may go undrawn and still be kept
constexpr int KEPT_FRAMES = 600;

// Saves a picture of nothing but blue, 16 by 8, as test/<name>.png in this
// folder, where a canvas finds it
void saveBlue(const std::string& folder, const std::string& name)
{
    REQUIRE(SDL_CreateDirectory((folder + "/test").c_str()));
    SDL_Surface* art = SDL_CreateSurface(16, 8, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    SDL_FillSurfaceRect(art, nullptr,
                        SDL_MapSurfaceRGBA(art, BLUE.r, BLUE.g, BLUE.b, 255));
    const std::string path = folder + "/test/" + name + ".png";
    REQUIRE(SDL_SavePNG(art, path.c_str()));
    SDL_DestroySurface(art);
}

// Removes test/<name>.png from this folder, if it's there
void removeBlue(const std::string& folder, const std::string& name)
{
    SDL_RemovePath((folder + "/test/" + name + ".png").c_str());
}

// Starts a frame, clears the screen, and draws the picture
void drawFrame(TestScreen& screen, const std::string& name)
{
    screen.canvas().startFrame();
    screen.clear(BLACK);
    screen.canvas().drawPicture(name, AREA);
}

}

TEST_CASE("A picture the canvas couldn't load is tried again once a frame, "
          "however often it's drawn in it")
{
    const std::string folder = std::string(WORK_DIR) + "/tried_pictures";
    REQUIRE(SDL_CreateDirectory(folder.c_str()));
    removeBlue(folder, "twice");
    TestScreen screen(folder);

    // Missing as it's first drawn, and still missing when drawn again in
    // the same frame, after its file has come
    drawFrame(screen, "test/twice");
    saveBlue(folder, "twice");
    screen.canvas().drawPicture("test/twice", AREA);
    CHECK_FALSE(screen.pixel(AREA.x + 20, AREA.y + 10) == BLUE);

    // and drawn from the next frame on
    drawFrame(screen, "test/twice");
    CHECK(screen.allAre(AREA, BLUE));
    removeBlue(folder, "twice");
}

TEST_CASE("A picture drawn in every frame is never let go")
{
    const std::string folder = std::string(WORK_DIR) + "/held_pictures";
    saveBlue(folder, "held");
    TestScreen screen(folder);
    drawFrame(screen, "test/held");
    REQUIRE(screen.allAre(AREA, BLUE));

    // With its file gone, it's still drawn as it was, from what the canvas
    // holds, long after the 600 frames since it was read
    removeBlue(folder, "held");
    for (int frame = 0; frame < KEPT_FRAMES + 100; ++frame)
    {
        drawFrame(screen, "test/held");
    }
    CHECK(screen.allAre(AREA, BLUE));
}
