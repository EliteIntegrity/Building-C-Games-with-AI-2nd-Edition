// The real canvas's harness's helpers, as CanvasHelpers.h says
#include "CanvasHelpers.h"
#include <algorithm>   // std::min and std::max, for the box drawn in
#include <filesystem>  // std::filesystem, to make the tests' folders
#include <utility>     // std::move, for the fonts
#include "doctest/doctest.h"

using namespace screen::draw;

Fonts openFonts()
{
    Fonts fonts;
    const std::string problem = fonts.open(FONT_DIR);
    INFO(problem);
    REQUIRE(problem.empty());
    return fonts;
}

const SdlCanvas& measuringCanvas()
{
    static const SdlCanvas canvas(openFonts(), "");
    return canvas;
}

TestScreen::TestScreen(const std::string& pictureFolder)
{
    surface_ =
        SDL_CreateSurface(SCREEN_WIDTH, SCREEN_HEIGHT, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(surface_ != nullptr);
    renderer_ = SDL_CreateSoftwareRenderer(surface_);
    REQUIRE(renderer_ != nullptr);
    canvas_ = std::make_unique<SdlCanvas>(openFonts(), pictureFolder);
    canvas_->attach(renderer_);
    canvas_->startFrame();
    clear(Color{0, 0, 0});
}

TestScreen::~TestScreen()
{
    canvas_.reset();
    if (renderer_ != nullptr)
    {
        SDL_DestroyRenderer(renderer_);
    }
    if (surface_ != nullptr)
    {
        SDL_DestroySurface(surface_);
    }
}

SdlCanvas& TestScreen::canvas()
{
    return *canvas_;
}

void TestScreen::clear(Color color)
{
    SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
    SDL_RenderClear(renderer_);
}

Color TestScreen::pixel(int x, int y)
{
    SDL_FlushRenderer(renderer_);
    Color color;
    SDL_ReadSurfacePixel(surface_, x, y, &color.r, &color.g, &color.b,
                         &color.a);
    return color;
}

bool TestScreen::allAre(const Box& area, Color color)
{
    for (int y = area.y; y < area.y + area.height; ++y)
    {
        for (int x = area.x; x < area.x + area.width; ++x)
        {
            if (!(pixel(x, y) == color))
            {
                return false;
            }
        }
    }
    return true;
}

Box TestScreen::drawnIn(const Box& area, Color background)
{
    int left = area.x + area.width;
    int top = area.y + area.height;
    int right = area.x;
    int bottom = area.y;
    for (int y = area.y; y < area.y + area.height; ++y)
    {
        for (int x = area.x; x < area.x + area.width; ++x)
        {
            if (!(pixel(x, y) == background))
            {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x + 1);
                bottom = std::max(bottom, y + 1);
            }
        }
    }
    if (right <= left)
    {
        return Box{};
    }
    return Box{left, top, right - left, bottom - top};
}

int brightness(Color color)
{
    return color.r + color.g + color.b;
}

bool madeFolder(const std::string& folder)
{
    // Only the folders that are missing are made, where SDL's
    // SDL_CreateDirectory() would make them all from the path's first
    // piece, which in Node is a Windows path's drive
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
    return std::filesystem::is_directory(folder);
}
