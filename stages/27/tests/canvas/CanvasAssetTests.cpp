// Chapter 24's tests of the assets with SDL, in the real canvas's harness,
// as docs/WEB.md says: a picture decoded through platform/Assets.h, at its
// file's size, for its caller to free; a picture the canvas couldn't load,
// tried again the next time it's drawn, so one that comes later is drawn
// from then on; and a picture not drawn in 600 frames, let go, and read
// again through the assets the next time it's drawn. From Chapter 25, its
// folders are made as Node makes them too, as docs/SAME.md says
#include <filesystem>    // std::filesystem, to make the tests' folders
#include <string>        // std::string, for folders and names
#include <string_view>   // std::string_view, for pictures' names
#include <SDL3/SDL.h>
#include "doctest/doctest.h"
#include "CanvasHelpers.h"
#include "platform/Assets.h"
#include "screen/Pictures.h"

using namespace screen::draw;

namespace
{

// The colors these tests draw in
constexpr Color BLACK = {0, 0, 0};
constexpr Color GREEN = {30, 200, 40};

// Where these tests draw their picture, the shape of it, 2 by 1
constexpr Box AREA = {300, 300, 64, 32};

// How many frames in a row a picture may go undrawn and still be kept
constexpr int KEPT_FRAMES = 600;

// Saves a picture of nothing but green, 16 by 8, with this name, in this
// folder, where a canvas finds it
void saveGreen(const std::string& folder, const std::string& name)
{
    const std::string path = folder + "/" + name + ".png";
    // Made with the standard library, which makes only the folders that are
    // missing, as Node does too, as docs/SAME.md says
    std::filesystem::create_directories(folder + "/test");
    REQUIRE(std::filesystem::is_directory(folder + "/test"));
    SDL_Surface* art = SDL_CreateSurface(16, 8, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    SDL_FillSurfaceRect(art, nullptr,
                        SDL_MapSurfaceRGBA(art, GREEN.r, GREEN.g, GREEN.b,
                                           255));
    REQUIRE(SDL_SavePNG(art, path.c_str()));
    SDL_DestroySurface(art);
}

// Removes the picture with this name from this folder, if it's there
void removePicture(const std::string& folder, const std::string& name)
{
    SDL_RemovePath((folder + "/" + name + ".png").c_str());
}

// Draws one frame: starts it, clears the screen, and draws the picture
void drawFrame(TestScreen& screen, const std::string& name)
{
    screen.canvas().startFrame();
    screen.clear(BLACK);
    screen.canvas().drawPicture(name, AREA);
}

// Starts this many frames, drawing nothing in them
void skipFrames(TestScreen& screen, int count)
{
    for (int frame = 0; frame < count; ++frame)
    {
        screen.canvas().startFrame();
        screen.clear(BLACK);
    }
}

}

TEST_CASE("Through the assets, a picture comes decoded, at its file's size, "
          "for its caller to free")
{
    // One picture of each kind, at the size the list gives it
    for (const std::string_view name :
         {screen::CAVER_PICTURE, screen::TITLE_PICTURE,
          std::string_view("caves/upper"), std::string_view("cards/brace"),
          std::string_view("enemies/pale_crawler")})
    {
        CAPTURE(std::string(name));
        int width = 0;
        int height = 0;
        for (const screen::Picture& picture : screen::PICTURES)
        {
            if (picture.name == name)
            {
                width = picture.width;
                height = picture.height;
            }
        }
        SDL_Surface* decoded = platform::loadPicture(
            std::string(PICTURES_DIR) + "/" + std::string(name));
        REQUIRE(decoded != nullptr);
        CHECK(decoded->w == width);
        CHECK(decoded->h == height);
        SDL_DestroySurface(decoded);
    }

    // A picture in a folder of the test's own, with its pixels as saved
    const std::string folder = std::string(WORK_DIR) + "/asset_pictures";
    saveGreen(folder, "test/green");
    SDL_Surface* green = platform::loadPicture(folder + "/test/green");
    REQUIRE(green != nullptr);
    CHECK(green->w == 16);
    CHECK(green->h == 8);
    Uint8 r = 0;
    Uint8 g = 0;
    Uint8 b = 0;
    Uint8 a = 0;
    REQUIRE(SDL_ReadSurfacePixel(green, 3, 3, &r, &g, &b, &a));
    CHECK(Color{r, g, b} == GREEN);
    CHECK(a == 255);
    SDL_DestroySurface(green);
}

TEST_CASE("A picture the canvas couldn't load is tried again the next time "
          "it's drawn, so one that comes later is drawn from then on")
{
    const std::string folder = std::string(WORK_DIR) + "/late_pictures";
    std::filesystem::create_directories(folder);
    REQUIRE(std::filesystem::is_directory(folder));
    removePicture(folder, "test/late");
    TestScreen screen(folder);

    // Not there yet, so it's drawn as missing
    drawFrame(screen, "test/late");
    CHECK_FALSE(screen.pixel(AREA.x + 20, AREA.y + 10) == GREEN);

    // Once it's there, the next frame draws it
    saveGreen(folder, "test/late");
    drawFrame(screen, "test/late");
    CHECK(screen.allAre(AREA, GREEN));
}

TEST_CASE("A picture not drawn in 600 frames is let go, and read again "
          "through the assets the next time it's drawn")
{
    const std::string folder = std::string(WORK_DIR) + "/kept_pictures";
    saveGreen(folder, "test/kept");
    TestScreen screen(folder);
    drawFrame(screen, "test/kept");
    REQUIRE(screen.allAre(AREA, GREEN));

    // The file goes, so a picture read from it again is missing, and one
    // still held is drawn as it was
    removePicture(folder, "test/kept");

    // Drawn in one of the 600 frames before this one, so it's still held
    skipFrames(screen, KEPT_FRAMES - 1);
    drawFrame(screen, "test/kept");
    CHECK(screen.allAre(AREA, GREEN));

    // Drawn in none of the 600 frames before this one, so it was let go,
    // and is read again, and missing
    skipFrames(screen, KEPT_FRAMES);
    drawFrame(screen, "test/kept");
    CHECK_FALSE(screen.pixel(AREA.x + 20, AREA.y + 10) == GREEN);
}
