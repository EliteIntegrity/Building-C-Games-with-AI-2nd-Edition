// The helpers for the real canvas's harness: Roboto Mono, and a screen on
// a surface, which SDL's software renderer draws on.
#pragma once
#include <memory>    // std::unique_ptr, for the canvas on a test's screen
#include <string>    // std::string, for folders
#include <SDL3/SDL.h>
#include "screen/draw/Canvas.h"
#include "screen/draw/Fonts.h"
#include "screen/draw/SdlCanvas.h"

// The helpers for the real canvas's harness, which checks the canvas that
// the game draws with, SdlCanvas, without a window: Roboto Mono, opened
// from FONT_DIR, and a screen of the game's size on a surface, which SDL's
// software renderer draws on, so a test can read back what was drawn

// Roboto Mono, opened from FONT_DIR. The test it's in fails if it can't be
screen::draw::Fonts openFonts();

// A real canvas with Roboto Mono and no renderer, which measures and wraps
// text as the game's does, made the first time it's asked for
const screen::draw::SdlCanvas& measuringCanvas();

// A screen of the game's size to draw on with the real canvas, with no
// window: a surface that SDL's software renderer draws on, and the canvas,
// attached to that renderer, with Roboto Mono and the pictures in a folder
class TestScreen
{
public:
    // A screen whose canvas finds its pictures in this folder, cleared to
    // black, with a frame started
    explicit TestScreen(const std::string& pictureFolder = "");

    // Lets go of the canvas, and then of the renderer and the surface
    ~TestScreen();

    // A screen owns SDL's surface and renderer, so it can't be copied
    TestScreen(const TestScreen&) = delete;
    TestScreen& operator=(const TestScreen&) = delete;

    // The real canvas, to draw on
    screen::draw::SdlCanvas& canvas();

    // Fills the whole screen with this color, as the platform clears the
    // window before each frame
    void clear(screen::draw::Color color);

    // The color of the unit at this point, once everything drawn so far is
    // on the surface
    screen::draw::Color pixel(int x, int y);

    // Whether every unit in this area is this color
    bool allAre(const screen::draw::Box& area, screen::draw::Color color);

    // The smallest box that holds every unit in this area that isn't this
    // color, or a box with no width if there's none
    screen::draw::Box drawnIn(const screen::draw::Box& area,
                              screen::draw::Color background);

private:
    SDL_Surface* surface_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    std::unique_ptr<screen::draw::SdlCanvas> canvas_;
};

// How bright a color is: its red, green and blue added together
int brightness(screen::draw::Color color);

// From Chapter 25: makes this folder, and any above it that are missing,
// with the standard library, as Node allows, as "Every Test in Node" in
// docs/SAME.md says, and whether the folder is there
bool madeFolder(const std::string& folder);
