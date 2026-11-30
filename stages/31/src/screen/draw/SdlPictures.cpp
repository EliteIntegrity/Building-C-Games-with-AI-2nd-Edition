// How the real canvas draws pictures, as the assets give them, from
// playtest 4 from the halving nearest their size, from Chapter 29 tinted,
// and a missing one as a labeled box, as SdlCanvas.h says.
#include <algorithm>   // std::min and std::max, for the label's lines
#include <cstddef>     // std::size_t, for places among the label's lines
#include <cstdint>     // std::uint8_t, for a pixel's parts
#include <string>      // std::string, for a picture's name and path
#include <vector>      // std::vector, for a missing picture's label's lines
#include <SDL3/SDL.h>
#include "SdlCanvas.h"
#include "platform/Assets.h"

// From Chapter 24, the canvas reads every picture through the assets,
// platform::loadPicture(), and opens no picture's file itself, as
// docs/WEB.md says, so in a browser it draws the copy that the browser
// decoded, and on Windows the PNG, as before. It keeps a picture only while
// it's drawn: one not drawn in any of the PICTURE_FRAMES frames before this
// one is let go, with its halvings, and read again the next time it's
// drawn. One it couldn't load, because it isn't ready yet, or can't be
// read, is drawn as missing, and tried again in the next frame it's drawn
// in, so one that comes later is drawn from then on. From Chapter 29, every
// picture is drawn tinted, and one drawn plainly is tinted white at full
// alpha, which leaves it exactly as it is

namespace screen::draw
{

namespace
{

// How a missing picture's box looks: its face, its edge, and its label
constexpr Color MISSING_FACE = {46, 42, 50};
constexpr Color MISSING_EDGE = {112, 106, 98};
constexpr Color MISSING_LABEL = {176, 168, 156};

// The space between a missing picture's edge and its label
constexpr int MISSING_PADDING = 4;

// From playtest 4: the smallest a picture's halvings go, across or down
constexpr int SMALLEST_HALVING = 16;

// From Chapter 29: the tint that leaves a picture as it is
constexpr Color UNTINTED = {255, 255, 255, 255};

// From Chapter 29: tints what's drawn from the texture by the color, until
// it's tinted again, as it is before every draw from a picture's texture
// but in triangles, which take their corners' colors instead
void tintTexture(SDL_Texture* texture, Color color)
{
    SDL_SetTextureColorMod(texture, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(texture, color.a);
}

// From playtest 4: undoes SDL_PremultiplySurfaceAlpha() on a surface of
// RGBA32 pixels, so a halving made from premultiplied pixels, which keeps
// a cut-out figure's edges from darkening, is drawn as the picture is
void unpremultiply(SDL_Surface* surface)
{
    if (!SDL_LockSurface(surface))
    {
        return;
    }
    for (int y = 0; y < surface->h; ++y)
    {
        auto* pixel = static_cast<std::uint8_t*>(surface->pixels) +
                      static_cast<std::ptrdiff_t>(y) * surface->pitch;
        for (int x = 0; x < surface->w; ++x, pixel += 4)
        {
            const int alpha = pixel[3];
            for (int part = 0; part < 3 && alpha > 0; ++part)
            {
                pixel[part] = static_cast<std::uint8_t>(
                    std::min(255, (pixel[part] * 255 + alpha / 2) / alpha));
            }
        }
    }
    SDL_UnlockSurface(surface);
}

}

void SdlCanvas::drawPicture(const std::string& name, const Box& box)
{
    drawPicture(name, box, UNTINTED);
}

void SdlCanvas::drawPicture(const std::string& name, const Box& box,
                            Color tint)
{
    if (renderer_ == nullptr || box.width <= 0 || box.height <= 0)
    {
        return;
    }
    const std::vector<SDL_Texture*>& halvings = picture(name);
    if (halvings.empty())
    {
        drawMissing(name, box);
        return;
    }

    // From Chapter 21, at its own shape, fitted inside the box, as
    // fittedBox() in Canvas.h says, so it's never stretched
    float width = 0;
    float height = 0;
    if (!SDL_GetTextureSize(halvings.front(), &width, &height))
    {
        return;
    }
    const Box fitted = fittedBox(static_cast<int>(width),
                                 static_cast<int>(height), box);
    if (fitted.width <= 0 || fitted.height <= 0 || tint.a == 0)
    {
        return;   // from Chapter 29, a tint with no alpha draws nothing
    }

    // From playtest 4, from the smallest halving still as wide as the box
    // is in the window's pixels, which linear scaling shrinks smoothly, as
    // it never shrinks one to less than half
    const float pixels =
        static_cast<float>(fitted.width) * fonts_.drawingScale();
    SDL_Texture* texture = halvings.front();
    for (SDL_Texture* halving : halvings)
    {
        float across = 0;
        float down = 0;
        if (SDL_GetTextureSize(halving, &across, &down) && across >= pixels)
        {
            texture = halving;
        }
    }
    const SDL_FRect where = {static_cast<float>(fitted.x),
                             static_cast<float>(fitted.y),
                             static_cast<float>(fitted.width),
                             static_cast<float>(fitted.height)};
    if (turned() != nullptr)
    {
        drawTurned(texture, where, true, tint);   // from Chapter 28
        return;
    }

    // From Chapter 29, its texture's mods tint it, set before every draw
    // from it, untinted too, so one drawn after a tinted one isn't tinted
    tintTexture(texture, tint);
    SDL_RenderTexture(renderer_, texture, nullptr, &where);
}

const std::vector<SDL_Texture*>& SdlCanvas::picture(const std::string& name)
{
    static const std::vector<SDL_Texture*> NONE;
    if (renderer_ == nullptr)
    {
        return NONE;
    }

    // From Chapter 24, one that was missing is tried again, but only once
    // a frame, however often it's drawn in it
    const auto [found, added] = pictures_.try_emplace(name);
    ReadyPicture& ready = found->second;
    if (added || (ready.halvings.empty() && ready.lastFrame != frame_))
    {
        ready.halvings = loadHalvings(name);
    }
    ready.lastFrame = frame_;
    return ready.halvings;
}

std::vector<SDL_Texture*> SdlCanvas::loadHalvings(const std::string& name)
{
    std::vector<SDL_Texture*> halvings;
    SDL_Surface* loaded = platform::loadPicture(pictureFolder_ + "/" + name);
    if (loaded == nullptr)
    {
        return halvings;
    }
    SDL_Surface* whole = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(loaded);
    if (whole == nullptr)
    {
        return halvings;
    }
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer_, whole);
    if (texture == nullptr)
    {
        SDL_DestroySurface(whole);
        return halvings;
    }
    halvings.push_back(texture);

    // From playtest 4, each halving from the one before, averaged with its
    // alpha premultiplied, as averaging needs, and then undone
    SDL_PremultiplySurfaceAlpha(whole, false);
    SDL_SetSurfaceBlendMode(whole, SDL_BLENDMODE_NONE);
    SDL_Surface* last = whole;
    while (last->w / 2 >= SMALLEST_HALVING && last->h / 2 >= SMALLEST_HALVING)
    {
        SDL_Surface* half = SDL_ScaleSurface(last, last->w / 2, last->h / 2,
                                             SDL_SCALEMODE_LINEAR);
        SDL_DestroySurface(last);
        last = half;
        if (half == nullptr)
        {
            break;
        }
        SDL_SetSurfaceBlendMode(half, SDL_BLENDMODE_NONE);
        SDL_Surface* shown = SDL_DuplicateSurface(half);
        if (shown == nullptr)
        {
            break;
        }
        unpremultiply(shown);
        SDL_Texture* smaller = SDL_CreateTextureFromSurface(renderer_, shown);
        SDL_DestroySurface(shown);
        if (smaller == nullptr)
        {
            break;
        }
        SDL_SetTextureBlendMode(smaller, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(smaller, SDL_SCALEMODE_LINEAR);
        halvings.push_back(smaller);
    }
    if (last != nullptr)
    {
        SDL_DestroySurface(last);
    }
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
    return halvings;
}

void SdlCanvas::letGoOfPictures()
{
    for (auto ready = pictures_.begin(); ready != pictures_.end();)
    {
        if (ready->second.lastFrame + PICTURE_FRAMES < frame_)
        {
            for (SDL_Texture* halving : ready->second.halvings)
            {
                SDL_DestroyTexture(halving);
            }
            ready = pictures_.erase(ready);
        }
        else
        {
            ++ready;
        }
    }
}

void SdlCanvas::drawMissing(const std::string& name, const Box& box)
{
    fillBox(box, MISSING_FACE);
    outlineBox(box, MISSING_EDGE, 1);

    // The label's lines go in the middle of the box, as many as fit in it,
    // and at least the first
    const int width = box.width - 2 * MISSING_PADDING;
    const std::vector<std::string> lines =
        wrapText(name, width, TextSize::Tiny, Weight::Light);
    const int step = lineHeight(TextSize::Tiny);
    const int room = step > 0 ? (box.height - 2 * MISSING_PADDING) / step : 0;
    const int shown =
        std::max(1, std::min(room, static_cast<int>(lines.size())));
    int y = box.y + (box.height - shown * step) / 2;
    for (int line = 0; line < shown && line < static_cast<int>(lines.size());
         ++line)
    {
        drawText(lines[static_cast<std::size_t>(line)],
                 {box.x, y, box.width, step}, TextSize::Tiny, Align::Center,
                 MISSING_LABEL, Weight::Light);
        y += step;
    }
}

}
