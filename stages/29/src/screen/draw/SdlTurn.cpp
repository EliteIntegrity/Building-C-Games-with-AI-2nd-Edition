// How the real canvas turns what it draws, as Canvas.h says.
#include <array>     // std::array, for a box's corners
#include <cmath>     // std::cos and std::sin, for the turns
#include <cstddef>   // std::size_t, for a ring's corners
#include <vector>    // std::vector, for the corners and triangles
#include <SDL3/SDL.h>
#include "SdlCanvas.h"

namespace screen::draw
{

namespace
{

// Degrees in a radian, and thousandths of a radian in one
constexpr float DEGREES = 57.2957795f;
constexpr float THOUSANDTHS = 1000.0f;

// A box's corners, from its top left, clockwise, grown by this much on
// every side, or shrunk by a negative amount, in game units
using Corners = std::array<SDL_FPoint, 4>;

// From the fan's seams: where on a texture each of a box's corners is,
// from its top left, clockwise, as SDL's texture coordinates, each from 0
// to 1, or all at 0 for a shape with no texture
using Places = std::array<SDL_FPoint, 4>;
constexpr Places NO_TEXTURE = {};

// A color as SDL's, with each part from 0 to 1, and as it is with nothing
// of it left, for the far side of a smoothed edge
SDL_FColor colorOf(Color color, bool clear = false)
{
    return SDL_FColor{static_cast<float>(color.r) / 255.0f,
                      static_cast<float>(color.g) / 255.0f,
                      static_cast<float>(color.b) / 255.0f,
                      clear ? 0.0f : static_cast<float>(color.a) / 255.0f};
}

// The triangles of a shape, built a band at a time, and drawn at once
struct Mesh
{
    std::vector<SDL_Vertex> corners;
    std::vector<int> triangles;

    // Adds a ring of four corners in one color, at these places on the
    // texture, if there is one, and gives back where its first is
    int ring(const Corners& at, SDL_FColor color, const Places& on)
    {
        const int first = static_cast<int>(corners.size());
        for (std::size_t corner = 0; corner < 4; ++corner)
        {
            corners.push_back(SDL_Vertex{at[corner], color, on[corner]});
        }
        return first;
    }

    // Adds the band between two rings of corners, one inside the other,
    // each ring in its own color, so a band between a color and the same
    // color with nothing of it left fades across it, and from the fan's
    // seams, at its own places on the texture, if there is one
    void band(const Corners& outer, SDL_FColor outerColor,
              const Corners& inner, SDL_FColor innerColor,
              const Places& outerOn = NO_TEXTURE,
              const Places& innerOn = NO_TEXTURE)
    {
        const int first = ring(outer, outerColor, outerOn);
        ring(inner, innerColor, innerOn);
        for (int side = 0; side < 4; ++side)
        {
            const int next = (side + 1) % 4;
            triangles.insert(triangles.end(),
                             {first + side, first + next, first + 4 + next,
                              first + side, first + 4 + next,
                              first + 4 + side});
        }
    }

    // Adds the four corners, filled between them in one color, and from
    // the fan's seams, at these places on the texture, if there is one
    void quad(const Corners& at, SDL_FColor color,
              const Places& on = NO_TEXTURE)
    {
        const int first = ring(at, color, on);
        triangles.insert(triangles.end(), {first, first + 1, first + 2,
                                           first, first + 2, first + 3});
    }

    // Draws its triangles with the renderer, blended as every shape is,
    // and from the fan's seams, with this texture, if it's given one
    void draw(SDL_Renderer* renderer, SDL_Texture* texture = nullptr) const
    {
        SDL_RenderGeometry(renderer, texture, corners.data(),
                           static_cast<int>(corners.size()),
                           triangles.data(),
                           static_cast<int>(triangles.size()));
    }
};

}

void SdlCanvas::turn(Point about, int thousandths)
{
    // Turning by r about p moves a point q to p + r(q - p), which is r q
    // plus p - r p, and the turns before it then move that on
    const Turned before = turns_.empty() ? Turned{} : turns_.back();
    const float radians = static_cast<float>(thousandths) / THOUSANDTHS;
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    const float px = static_cast<float>(about.x);
    const float py = static_cast<float>(about.y);
    const float shiftX = px - (cosine * px - sine * py);
    const float shiftY = py - (sine * px + cosine * py);
    Turned now;
    now.a = before.a * cosine + before.b * sine;
    now.b = -before.a * sine + before.b * cosine;
    now.c = before.c * cosine + before.d * sine;
    now.d = -before.c * sine + before.d * cosine;
    now.x0 = before.a * shiftX + before.b * shiftY + before.x0;
    now.y0 = before.c * shiftX + before.d * shiftY + before.y0;
    now.degrees = before.degrees + radians * DEGREES;
    turns_.push_back(now);
}

void SdlCanvas::unturn()
{
    if (!turns_.empty())
    {
        turns_.pop_back();
    }
}

const SdlCanvas::Turned* SdlCanvas::turned() const
{
    return turns_.empty() ? nullptr : &turns_.back();
}

namespace
{

// Where the corners of a rectangle land, turned so, grown by this much on
// every side, or shrunk by a negative amount
template <typename Turn>
Corners landed(const Turn& turn, const SDL_FRect& rect, float grown)
{
    const float left = rect.x - grown;
    const float top = rect.y - grown;
    const float right = rect.x + rect.w + grown;
    const float bottom = rect.y + rect.h + grown;
    const auto land = [&turn](float x, float y)
    {
        return SDL_FPoint{turn.a * x + turn.b * y + turn.x0,
                          turn.c * x + turn.d * y + turn.y0};
    };
    return {land(left, top), land(right, top), land(right, bottom),
            land(left, bottom)};
}

// Where the corners of a box land, as a rectangle's do
template <typename Turn>
Corners landed(const Turn& turn, const Box& box, float grown)
{
    return landed(turn,
                  SDL_FRect{static_cast<float>(box.x),
                            static_cast<float>(box.y),
                            static_cast<float>(box.width),
                            static_cast<float>(box.height)},
                  grown);
}

}

void SdlCanvas::fillTurned(const Box& box, Color color)
{
    // Its edges fade over a pixel of the window, half inside and half
    // outside, so a turned edge is smooth; a box too thin for that is
    // filled as it is
    const Turned& turn = *turned();
    const float pixel = 1.0f / fonts_.drawingScale();
    const SDL_FColor full = colorOf(color);
    Mesh mesh;
    if (static_cast<float>(box.width) <= pixel ||
        static_cast<float>(box.height) <= pixel)
    {
        mesh.quad(landed(turn, box, 0.0f), full);
    }
    else
    {
        const Corners inside = landed(turn, box, -pixel / 2.0f);
        mesh.quad(inside, full);
        mesh.band(landed(turn, box, pixel / 2.0f), colorOf(color, true),
                  inside, full);
    }
    mesh.draw(renderer_);
}

void SdlCanvas::outlineTurned(const Box& box, Color color, int thickness)
{
    // A band from the box's edge to the thickness inside it, each of its
    // sides fading over a pixel, half on either side
    const Turned& turn = *turned();
    const float pixel = 1.0f / fonts_.drawingScale();
    const float thick = static_cast<float>(thickness);
    if (2.0f * thick + pixel >= static_cast<float>(box.width) ||
        2.0f * thick + pixel >= static_cast<float>(box.height))
    {
        fillTurned(box, color);
        return;
    }
    const float half = (thick < pixel ? thick : pixel) / 2.0f;
    const SDL_FColor full = colorOf(color);
    const SDL_FColor clear = colorOf(color, true);
    const Corners outer = landed(turn, box, -half);
    const Corners inner = landed(turn, box, half - thick);
    Mesh mesh;
    mesh.band(landed(turn, box, pixel / 2.0f), clear, outer, full);
    mesh.band(outer, full, inner, full);
    mesh.band(inner, full, landed(turn, box, -thick - pixel / 2.0f), clear);
    mesh.draw(renderer_);
}

void SdlCanvas::drawTurned(SDL_Texture* texture, const SDL_FRect& where,
                           bool smoothed, Color tint)
{
    // From the fan's seams, a picture's edges fade over a pixel of the
    // window, half inside and half outside, as a turned box's do: the
    // texture is drawn whole on the rectangle shrunk by half a pixel, and
    // its edges' own colors across the band around it, from all of them to
    // nothing. One too thin for that is drawn as text is. From Chapter 29,
    // its corners are the tint's color, which SDL multiplies the texture's
    // by, as it ignores the texture's own mods in triangles, so white at
    // full alpha leaves it as it is
    const Turned& turn = *turned();
    const float pixel = 1.0f / fonts_.drawingScale();
    if (smoothed && where.w > pixel && where.h > pixel)
    {
        const float half = pixel / 2.0f;
        const float u = half / where.w;
        const float v = half / where.h;
        const Places inside = {SDL_FPoint{u, v}, SDL_FPoint{1.0f - u, v},
                               SDL_FPoint{1.0f - u, 1.0f - v},
                               SDL_FPoint{u, 1.0f - v}};
        const Places edges = {SDL_FPoint{0.0f, 0.0f}, SDL_FPoint{1.0f, 0.0f},
                              SDL_FPoint{1.0f, 1.0f}, SDL_FPoint{0.0f, 1.0f}};
        const Corners inner = landed(turn, where, -half);
        const SDL_FColor full = colorOf(tint);
        Mesh mesh;
        mesh.quad(inner, full, inside);
        mesh.band(landed(turn, where, half), colorOf(tint, true), inner, full,
                  edges, inside);
        mesh.draw(renderer_, texture);
        return;
    }

    // Every turn is about a point, so the rectangle turned is the same
    // rectangle, turned by them all about where its middle lands
    const float middleX = where.x + where.w / 2.0f;
    const float middleY = where.y + where.h / 2.0f;
    const SDL_FRect moved = {
        turn.a * middleX + turn.b * middleY + turn.x0 - where.w / 2.0f,
        turn.c * middleX + turn.d * middleY + turn.y0 - where.h / 2.0f,
        where.w, where.h};

    // From Chapter 29, a picture too thin to smooth takes its tint through
    // its texture's mods, which a rotated texture keeps, as an upright
    // picture does; text's own color is in them already
    if (smoothed)
    {
        SDL_SetTextureColorMod(texture, tint.r, tint.g, tint.b);
        SDL_SetTextureAlphaMod(texture, tint.a);
    }
    SDL_RenderTextureRotated(renderer_, texture, nullptr, &moved,
                             static_cast<double>(turn.degrees), nullptr,
                             SDL_FLIP_NONE);
}

}
