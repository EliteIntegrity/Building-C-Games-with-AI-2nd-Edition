// How the real canvas draws rounded boxes and glows, from Chapter 29, as
// Canvas.h says: a rounded box as one mesh of triangles, its curves
// smoothed, and a glow as one picture of its fall, blended or from the look
// survey's seams adding its light, each in one of SDL's draws, as
// SdlCanvas.h says.
#include <algorithm>   // std::min, std::max and std::clamp, for the rings
#include <cmath>       // std::cos, std::sin, std::sqrt and std::ceil
#include <cstddef>     // std::size_t, for places among the corners
#include <cstdint>     // std::uint8_t, for the glow's pixels
#include <limits>      // std::numeric_limits, for smoothing with no limit
#include <vector>      // std::vector, for the mesh
#include <SDL3/SDL.h>
#include "SdlCanvas.h"

// A rounded box is drawn as rings of points round its outline, each ring a
// little further in than the one before, and the triangles between them,
// each ring in a color of its own: a curve is smoothed by a band a pixel of
// the window wide across it, from the color, half a pixel inside, to the
// color with no alpha, half a pixel outside, as a turned box's edges are in
// SdlTurn.cpp. Upright, the sides are left sharp, as fillBox() leaves a
// box's, since they lie along the units, so the band narrows to nothing
// where each curve meets a side, and the rings are kept inside the box.
// A glow is a picture of its fall, white, its alpha falling with the
// square of how far it is from its middle, made once for each renderer, and
// stretched over the square it reaches across, its color and alpha the
// texture's mods, so SDL's linear scaling draws its fall smoothly at any
// size

namespace screen::draw
{

namespace
{

constexpr float PI = 3.14159265f;

// How many pixels across the picture of a glow's fall is: odd, so one is at
// its very middle, at the full alpha
constexpr int GLOW_PIXELS = 255;

// The fewest and most straight pieces a rounded corner's quarter circle is
// drawn in
constexpr int FEWEST_PIECES = 2;
constexpr int MOST_PIECES = 48;

// Smoothing as wide as a pixel of the window, however wide that is
constexpr float ANY_WIDTH = std::numeric_limits<float>::max();

// A color as SDL's, with each part from 0 to 1, and with no alpha left, for
// the far side of a smoothed edge
SDL_FColor colorOf(Color color, bool clear = false)
{
    return SDL_FColor{static_cast<float>(color.r) / 255.0f,
                      static_cast<float>(color.g) / 255.0f,
                      static_cast<float>(color.b) / 255.0f,
                      clear ? 0.0f : static_cast<float>(color.a) / 255.0f};
}

// How a point is moved, as the turns now move it: to (a x + b y + x0,
// c x + d y + y0), and not at all with nothing turned
struct Move
{
    float a = 1.0f;
    float b = 0.0f;
    float c = 0.0f;
    float d = 1.0f;
    float x0 = 0.0f;
    float y0 = 0.0f;

    // Where the point lands
    SDL_FPoint operator()(float x, float y) const
    {
        return SDL_FPoint{a * x + b * y + x0, c * x + d * y + y0};
    }
};

// A rounded box's outline, from which its rings are made: each ring has the
// same number of points, the same piece of the same corner's curve, so the
// band between two rings is the quads between their points
class Outline
{
public:
    // The outline of the box, its corners of this radius, already no more
    // than half its width or height, smoothed over a band this many units
    // wide, a pixel of the window, upright, or turned as the move says
    Outline(const Box& box, float radius, float pixel, bool upright,
            const Move& move)
        : left_(static_cast<float>(box.x)), top_(static_cast<float>(box.y)),
          right_(static_cast<float>(box.x + box.width)),
          bottom_(static_cast<float>(box.y + box.height)),
          deepest_(static_cast<float>(std::min(box.width, box.height)) /
                   2.0f),
          radius_(radius), half_(pixel / 2.0f), upright_(upright),
          move_(move)
    {
        // Enough pieces that the straight ones are never a tenth of a pixel
        // from the curve
        const float across = radius / pixel;
        pieces_ = std::clamp(
            static_cast<int>(std::ceil(1.8f * std::sqrt(across))),
            FEWEST_PIECES, MOST_PIECES);
        for (int corner = 0; corner < 4; ++corner)
        {
            for (int piece = 0; piece <= pieces_; ++piece)
            {
                const float angle =
                    PI + PI / 2.0f *
                             (static_cast<float>(corner) +
                              static_cast<float>(piece) /
                                  static_cast<float>(pieces_));
                cosines_.push_back(std::cos(angle));
                sines_.push_back(std::sin(angle));
            }
        }
    }

    // How many points each ring has
    int points() const
    {
        return static_cast<int>(cosines_.size());
    }

    // The ring this many units inside the box's edge, moved in by half a
    // pixel at each point that's smoothed, or out, as side is 1 or -1, but
    // by no more than most, and never further in than the box's middle.
    // Upright, a point where a curve meets a side isn't smoothed, and none
    // is outside the box
    std::vector<SDL_FPoint> ring(float inside, float side, float most) const
    {
        std::vector<SDL_FPoint> made;
        made.reserve(cosines_.size());
        for (std::size_t at = 0; at < cosines_.size(); ++at)
        {
            const int corner = static_cast<int>(at) / (pieces_ + 1);
            const int piece = static_cast<int>(at) % (pieces_ + 1);
            const bool meetsSide = piece == 0 || piece == pieces_;
            const float smoothing =
                upright_ && meetsSide ? 0.0f : std::min(half_, most);
            const float in = std::min(inside + side * smoothing, deepest_);

            // The curve's middle is the radius in from each side, or as far
            // in as the ring, where the ring's corner is square
            const float middle = std::max(radius_, in);
            const float reach = std::max(radius_ - in, 0.0f);
            float x = corner == 0 || corner == 3 ? left_ + middle
                                                 : right_ - middle;
            float y = corner < 2 ? top_ + middle : bottom_ - middle;
            x += reach * cosines_[at];
            y += reach * sines_[at];
            if (upright_)
            {
                x = std::clamp(x, left_, right_);
                y = std::clamp(y, top_, bottom_);
            }
            made.push_back(move_(x, y));
        }
        return made;
    }

    // Where the box's middle lands
    SDL_FPoint middle() const
    {
        return move_((left_ + right_) / 2.0f, (top_ + bottom_) / 2.0f);
    }

private:
    float left_;
    float top_;
    float right_;
    float bottom_;
    float deepest_;   // half the box's width or height, the smaller
    float radius_;
    float half_;      // half a pixel of the window, in units
    bool upright_;
    Move move_;
    int pieces_ = FEWEST_PIECES;   // the straight pieces of each corner
    std::vector<float> cosines_;   // the way out from its curve's middle
    std::vector<float> sines_;     // of each point of a ring
};

// The triangles of a rounded box, built a ring at a time, and drawn at once,
// in the order they were added
struct Mesh
{
    std::vector<SDL_Vertex> corners;
    std::vector<int> triangles;

    // Adds a ring of points in one color, and gives back where its first is
    int add(const std::vector<SDL_FPoint>& ring, SDL_FColor color)
    {
        const int first = static_cast<int>(corners.size());
        for (const SDL_FPoint& point : ring)
        {
            corners.push_back(SDL_Vertex{point, color, {0.0f, 0.0f}});
        }
        return first;
    }

    // Adds the band between two rings of this many points, added before
    void band(int outer, int inner, int count)
    {
        for (int at = 0; at < count; ++at)
        {
            const int next = (at + 1) % count;
            triangles.insert(triangles.end(),
                             {outer + at, outer + next, inner + next,
                              outer + at, inner + next, inner + at});
        }
    }

    // Fills the ring of this many points, added before, from a middle
    // inside it, in this color
    void fan(int ring, int count, SDL_FPoint middle, SDL_FColor color)
    {
        const int hub = static_cast<int>(corners.size());
        corners.push_back(SDL_Vertex{middle, color, {0.0f, 0.0f}});
        for (int at = 0; at < count; ++at)
        {
            triangles.insert(triangles.end(),
                             {hub, ring + at, ring + (at + 1) % count});
        }
    }

    // Fills the whole of the outline in the color, its edge smoothed
    void solid(const Outline& outline, Color color)
    {
        const int count = outline.points();
        const int outside = add(outline.ring(0.0f, -1.0f, ANY_WIDTH),
                                colorOf(color, true));
        const int inside =
            add(outline.ring(0.0f, 1.0f, ANY_WIDTH), colorOf(color));
        band(outside, inside, count);
        fan(inside, count, outline.middle(), colorOf(color));
    }

    // Draws its triangles with the renderer, in one of SDL's draws
    void draw(SDL_Renderer* renderer) const
    {
        SDL_RenderGeometry(renderer, nullptr, corners.data(),
                           static_cast<int>(corners.size()),
                           triangles.data(),
                           static_cast<int>(triangles.size()));
    }
};

// The picture of a glow's fall, for this renderer: white, its alpha all of
// it at its middle and falling with the square of how near each pixel is to
// its edge, to nothing there, drawn with linear scaling; or nullptr if SDL
// can't make it
SDL_Texture* makeGlow(SDL_Renderer* renderer)
{
    SDL_Surface* fall =
        SDL_CreateSurface(GLOW_PIXELS, GLOW_PIXELS, SDL_PIXELFORMAT_RGBA32);
    if (fall == nullptr)
    {
        return nullptr;
    }
    for (int y = 0; y < GLOW_PIXELS; ++y)
    {
        auto* pixel = static_cast<std::uint8_t*>(fall->pixels) +
                      static_cast<std::ptrdiff_t>(y) * fall->pitch;
        for (int x = 0; x < GLOW_PIXELS; ++x, pixel += 4)
        {
            // How far the pixel's middle is from the picture's, where its
            // edge is 1
            const float across = (static_cast<float>(x) + 0.5f) * 2.0f /
                                     static_cast<float>(GLOW_PIXELS) -
                                 1.0f;
            const float down = (static_cast<float>(y) + 0.5f) * 2.0f /
                                   static_cast<float>(GLOW_PIXELS) -
                               1.0f;
            const float left = std::max(
                1.0f - std::sqrt(across * across + down * down), 0.0f);
            pixel[0] = 255;
            pixel[1] = 255;
            pixel[2] = 255;
            pixel[3] = static_cast<std::uint8_t>(
                std::lround(255.0f * left * left));
        }
    }
    SDL_Texture* glow = SDL_CreateTextureFromSurface(renderer, fall);
    SDL_DestroySurface(fall);
    if (glow != nullptr)
    {
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(glow, SDL_SCALEMODE_LINEAR);
    }
    return glow;
}

}

void SdlCanvas::drawRoundedBox(const Box& box, int radius, Color fill,
                               Color edge, int thickness)
{
    if (renderer_ == nullptr || box.width <= 0 || box.height <= 0)
    {
        return;
    }
    const bool filled = fill.a > 0;
    const bool edged = edge.a > 0 && thickness > 0;
    if (radius <= 0)
    {
        // Square corners, exactly as fillBox() and outlineBox() draw them
        if (filled)
        {
            fillBox(box, fill);
        }
        if (edged)
        {
            outlineBox(box, edge, thickness);
        }
        return;
    }

    // Its corners no rounder than half its width or height, and smoothed
    // over a pixel of the window, turned as the turns now are
    const float round = std::min(
        {static_cast<float>(radius), static_cast<float>(box.width) / 2.0f,
         static_cast<float>(box.height) / 2.0f});
    Move move;
    if (const Turned* turn = turned())
    {
        move = {turn->a, turn->b, turn->c, turn->d, turn->x0, turn->y0};
    }
    const Outline outline(box, round, 1.0f / fonts_.drawingScale(),
                          turned() == nullptr, move);
    const int count = outline.points();

    // Edges that would meet in the middle cover it all, as outlineBox()'s
    // do, and an edge with all its alpha hides what's under it, so the fill
    // goes only as far out as the edge's color is whole, and none of it
    // shows past the edge's smoothed rim
    const bool meet =
        2 * thickness >= box.width || 2 * thickness >= box.height;
    const bool hides = edged && edge.a == 255;
    const float thick = static_cast<float>(thickness);
    Mesh mesh;
    if (filled && hides && !meet)
    {
        const int under = mesh.add(outline.ring(0.0f, 1.0f, thick / 2.0f),
                                   colorOf(fill));
        mesh.fan(under, count, outline.middle(), colorOf(fill));
    }
    else if (filled && !(hides && meet))
    {
        mesh.solid(outline, fill);
    }

    // The edge: the band from the box's edge to the thickness inside it,
    // each side of it smoothed, but never so much that the two smoothings
    // cross in an edge thinner than a pixel
    if (edged && meet)
    {
        mesh.solid(outline, edge);
    }
    else if (edged)
    {
        const float most = thick / 2.0f;
        const SDL_FColor whole = colorOf(edge);
        const SDL_FColor clear = colorOf(edge, true);
        const int outside = mesh.add(outline.ring(0.0f, -1.0f, most), clear);
        const int outer = mesh.add(outline.ring(0.0f, 1.0f, most), whole);
        const int inner = mesh.add(outline.ring(thick, -1.0f, most), whole);
        const int inside = mesh.add(outline.ring(thick, 1.0f, most), clear);
        mesh.band(outside, outer, count);
        mesh.band(outer, inner, count);
        mesh.band(inner, inside, count);
    }
    mesh.draw(renderer_);
}

void SdlCanvas::drawGlow(Point middle, int radius, Color color)
{
    glow(middle, radius, color, false);
}

void SdlCanvas::addGlow(Point middle, int radius, Color color)
{
    glow(middle, radius, color, true);
}

void SdlCanvas::glow(Point middle, int radius, Color color, bool adds)
{
    if (renderer_ == nullptr || radius <= 0 || color.a == 0)
    {
        return;
    }
    if (glow_ == nullptr)
    {
        glow_ = makeGlow(renderer_);
        if (glow_ == nullptr)
        {
            return;
        }
    }

    // Round the middle of its unit, where the turns now take it, since a
    // round glow turned is the same glow there
    float x = static_cast<float>(middle.x) + 0.5f;
    float y = static_cast<float>(middle.y) + 0.5f;
    if (const Turned* turn = turned())
    {
        const float across = turn->a * x + turn->b * y + turn->x0;
        y = turn->c * x + turn->d * y + turn->y0;
        x = across;
    }
    const float reach = static_cast<float>(radius);
    const SDL_FRect where = {x - reach, y - reach, 2.0f * reach,
                             2.0f * reach};

    // From the look survey's seams, blended, as every color is, or adding
    // its light, its color times its fall's alpha added to what's under it
    SDL_SetTextureBlendMode(glow_,
                            adds ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(glow_, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(glow_, color.a);
    SDL_RenderTexture(renderer_, glow_, nullptr, &where);
}

}
