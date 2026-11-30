// The art's canvas, which draws simple shapes of a design into an image of
// any size, and its noise that repeats across a tile.
#include "art/brush.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "base/angles.h"
#include "base/easing.h"
#include "base/noise.h"

namespace brush {

namespace {

// Returns the cross product of two vectors, whose sign says which way the
// second turns from the first.
float cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }

// Returns the random value at one corner of a grid of noise that repeats.
float lattice(int32_t x, int32_t y, int32_t periodX, int32_t periodY,
              uint32_t seed) {
    x = ((x % periodX) + periodX) % periodX;
    y = ((y % periodY) + periodY) % periodY;
    return hashUnit(static_cast<uint32_t>(x), static_cast<uint32_t>(y), seed);
}

} // namespace

// Makes a clear canvas of a size in pixels, for a design of a size.
Canvas::Canvas(int32_t width, int32_t height, float designW, float designH) {
    image_.w = width;
    image_.h = height;
    image_.px.assign(static_cast<size_t>(width) * static_cast<size_t>(height),
                     0u);
    sx_ = static_cast<float>(width) / designW;
    sy_ = static_cast<float>(height) / designH;
    thin_ = 0.5f / std::min(sx_, sy_);
}

// Colors every pixel in a box of the design whose middle passes a test.
template <typename Inside>
void Canvas::fill(Vec2 least, Vec2 most, uint32_t color, Inside inside) {
    const int32_t x0 =
        std::max(0, static_cast<int32_t>(std::floor(least.x * sx_)) - 1);
    const int32_t y0 =
        std::max(0, static_cast<int32_t>(std::floor(least.y * sy_)) - 1);
    const int32_t x1 = std::min(
        image_.w - 1, static_cast<int32_t>(std::ceil(most.x * sx_)) + 1);
    const int32_t y1 = std::min(
        image_.h - 1, static_cast<int32_t>(std::ceil(most.y * sy_)) + 1);
    for (int32_t y = y0; y <= y1; ++y) {
        for (int32_t x = x0; x <= x1; ++x) {
            const Vec2 at{(static_cast<float>(x) + 0.5f) / sx_,
                          (static_cast<float>(y) + 0.5f) / sy_};
            if (inside(at)) {
                image_.px[static_cast<size_t>(y * image_.w + x)] = color;
            }
        }
    }
}

// Colors one square of the design, from its top left corner.
void Canvas::plot(int32_t x, int32_t y, uint32_t color) {
    box(x, y, x, y, color);
}

// Fills a disc of the design, never thinner than a pixel.
void Canvas::disc(float cx, float cy, float r, uint32_t color) {
    const float reach = std::max(r, thin_);
    const Vec2 middle{cx, cy};
    fill(middle - Vec2{reach, reach}, middle + Vec2{reach, reach}, color,
         [&](Vec2 at) { return distanceSq(at, middle) <= reach * reach; });
}

// Fills a line of the design, of a width, never thinner than a pixel.
void Canvas::line(float x0, float y0, float x1, float y1, float width,
                  uint32_t color) {
    const Vec2 a{x0, y0};
    const Vec2 ab = Vec2{x1, y1} - a;
    const float lengthSquared = lengthSq(ab);
    const float half = std::max(width * 0.5f, thin_);
    const Vec2 least{std::min(x0, x1) - half, std::min(y0, y1) - half};
    const Vec2 most{std::max(x0, x1) + half, std::max(y0, y1) + half};
    fill(least, most, color, [&](Vec2 at) {
        const float t =
            lengthSquared > 0.0f ? dot(at - a, ab) / lengthSquared : 0.0f;
        const Vec2 nearest = a + ab * clampf(t, 0.0f, 1.0f);
        return distanceSq(at, nearest) <= half * half;
    });
}

// Fills the squares of the design from one corner to another, at least a
// pixel each way.
void Canvas::box(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                 uint32_t color) {
    Vec2 least{static_cast<float>(x0), static_cast<float>(y0)};
    Vec2 most{static_cast<float>(x1 + 1), static_cast<float>(y1 + 1)};
    // A box thinner than a pixel grows about its middle to a pixel.
    const Vec2 middle = (least + most) * 0.5f;
    least.x = std::min(least.x, middle.x - thin_);
    least.y = std::min(least.y, middle.y - thin_);
    most.x = std::max(most.x, middle.x + thin_);
    most.y = std::max(most.y, middle.y + thin_);
    fill(least, most, color, [&](Vec2 at) {
        return at.x >= least.x && at.x < most.x && at.y >= least.y &&
               at.y < most.y;
    });
}

// Fills a triangle of the design.
void Canvas::tri(Vec2 a, Vec2 b, Vec2 c, uint32_t color) {
    const Vec2 least{std::min({a.x, b.x, c.x}), std::min({a.y, b.y, c.y})};
    const Vec2 most{std::max({a.x, b.x, c.x}), std::max({a.y, b.y, c.y})};
    fill(least, most, color, [&](Vec2 at) {
        const float e0 = cross(b - a, at - a);
        const float e1 = cross(c - b, at - b);
        const float e2 = cross(a - c, at - c);
        return (e0 >= 0.0f && e1 >= 0.0f && e2 >= 0.0f) ||
               (e0 <= 0.0f && e1 <= 0.0f && e2 <= 0.0f);
    });
}

// Fills the part of a ring between two radii and two angles.
void Canvas::arc(float cx, float cy, float r0, float r1, float from,
                 float to, uint32_t color) {
    const Vec2 middle{cx, cy};
    const float outer = std::max(r1, r0 + 2.0f * thin_);
    fill(middle - Vec2{outer, outer}, middle + Vec2{outer, outer}, color,
         [&](Vec2 at) {
             const Vec2 d = at - middle;
             const float away = length(d);
             if (away < r0 || away > outer) {
                 return false;
             }
             float angle = std::atan2(d.y, d.x) * 180.0f / kPi;
             if (angle < 0.0f) {
                 angle += 360.0f;
             }
             return angle >= from && angle <= to;
         });
}

// Fills a ring for a number of degrees either side of a middle angle.
void Canvas::arcAround(float cx, float cy, float r0, float r1, float middle,
                       float half, uint32_t color) {
    const float from = std::fmod(middle - half + 720.0f, 360.0f);
    const float to = from + 2.0f * half;
    if (to <= 360.0f) {
        arc(cx, cy, r0, r1, from, to, color);
    } else {
        arc(cx, cy, r0, r1, from, 360.0f, color);
        arc(cx, cy, r0, r1, 0.0f, to - 360.0f, color);
    }
}

// Draws an arrowhead on an arc's end, pointing on round the circle.
void Canvas::arrowhead(float cx, float cy, float r, float angle, float turn,
                       uint32_t color) {
    const float a = angle * kPi / 180.0f;
    const Vec2 out{std::cos(a), std::sin(a)};
    const Vec2 at = Vec2{cx, cy} + out * r;
    const Vec2 tip = at + perp(out) * (turn * 2.6f);
    tri(at + out * 2.4f, at - out * 2.4f, tip, color);
}

// Puts an edge a pixel wide round everything drawn so far, corners too.
void Canvas::outline(uint32_t color) {
    const std::vector<uint32_t> was = image_.px;
    for (int32_t y = 0; y < image_.h; ++y) {
        for (int32_t x = 0; x < image_.w; ++x) {
            if (was[static_cast<size_t>(y * image_.w + x)] != 0u) {
                continue;
            }
            bool touches = false;
            for (int32_t dy = -1; dy <= 1 && !touches; ++dy) {
                for (int32_t dx = -1; dx <= 1 && !touches; ++dx) {
                    const int32_t nx = x + dx;
                    const int32_t ny = y + dy;
                    if (nx >= 0 && ny >= 0 && nx < image_.w &&
                        ny < image_.h) {
                        const int32_t at = ny * image_.w + nx;
                        touches = was[static_cast<size_t>(at)] != 0u;
                    }
                }
            }
            if (touches) {
                image_.px[static_cast<size_t>(y * image_.w + x)] = color;
            }
        }
    }
}

// Returns smooth noise from 0 to 1 that repeats every period cells.
float tileNoise(float x, float y, int32_t periodX, int32_t periodY,
                uint32_t seed) {
    const float fx = std::floor(x);
    const float fy = std::floor(y);
    const auto xi = static_cast<int32_t>(fx);
    const auto yi = static_cast<int32_t>(fy);
    const float tx = x - fx;
    const float ty = y - fy;
    const float sx = tx * tx * (3.0f - 2.0f * tx);
    const float sy = ty * ty * (3.0f - 2.0f * ty);
    const float a = lattice(xi, yi, periodX, periodY, seed);
    const float b = lattice(xi + 1, yi, periodX, periodY, seed);
    const float c = lattice(xi, yi + 1, periodX, periodY, seed);
    const float d = lattice(xi + 1, yi + 1, periodX, periodY, seed);
    return lerpf(lerpf(a, b, sx), lerpf(c, d, sx), sy);
}

} // namespace brush
