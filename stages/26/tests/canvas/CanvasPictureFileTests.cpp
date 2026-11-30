// From Chapter 21: every picture in the list in src/screen/Pictures.h has
// its file among the game's pictures, at its size, and with or without its
// background, as the list says, read pixel by pixel with SDL, as the real
// canvas reads it. The contract's own tests read each file's header in
// tests.exe, which may not use SDL, so the pixels are checked here, with
// the art orders' words for a background:
//
// - A transparent picture's corners are fully transparent, and at least one
//   pixel of its bottom row is fully opaque, since its figure stands on the
//   picture's bottom edge.
// - A picture painted to its edges has no pixel that isn't fully opaque.
#include <cstddef>       // std::size_t, for places among the pixels
#include <cstdint>       // std::uint8_t, for a pixel's alpha
#include <ostream>       // std::ostream, so doctest can show a string_view
#include <string>        // std::string, for the pictures' paths
#include <SDL3/SDL.h>
#include "doctest/doctest.h"
#include "screen/Pictures.h"

using namespace screen;

namespace
{

// The alpha of the pixel at x and y, in a surface of RGBA32 pixels, whose
// bytes are red, green, blue and alpha
std::uint8_t alphaAt(const SDL_Surface* surface, int x, int y)
{
    const auto* row = static_cast<const std::uint8_t*>(surface->pixels) +
                      static_cast<std::size_t>(y) *
                          static_cast<std::size_t>(surface->pitch);
    return row[static_cast<std::size_t>(x) * 4 + 3];
}

}

TEST_CASE("Every picture in the list has its file, at its size, with or "
          "without its background, as the list says")
{
    for (const Picture& picture : PICTURES)
    {
        CAPTURE(picture.name);
        const std::string path =
            std::string(PICTURES_DIR) + "/" + std::string(picture.name) +
            ".png";
        SDL_Surface* loaded = SDL_LoadPNG(path.c_str());
        REQUIRE(loaded != nullptr);
        SDL_Surface* surface =
            SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(loaded);
        REQUIRE(surface != nullptr);
        CHECK(surface->w == picture.width);
        CHECK(surface->h == picture.height);
        const int right = surface->w - 1;
        const int bottom = surface->h - 1;

        if (picture.background == Background::Transparent)
        {
            CHECK(alphaAt(surface, 0, 0) == 0);
            CHECK(alphaAt(surface, right, 0) == 0);
            CHECK(alphaAt(surface, 0, bottom) == 0);
            CHECK(alphaAt(surface, right, bottom) == 0);
            int standing = 0;
            for (int x = 0; x <= right; ++x)
            {
                standing += alphaAt(surface, x, bottom) == 255 ? 1 : 0;
            }
            CHECK(standing > 0);
        }
        else
        {
            int seeThrough = 0;
            for (int y = 0; y <= bottom; ++y)
            {
                for (int x = 0; x <= right; ++x)
                {
                    seeThrough += alphaAt(surface, x, y) < 255 ? 1 : 0;
                }
            }
            CHECK(seeThrough == 0);
        }
        SDL_DestroySurface(surface);
    }
}
