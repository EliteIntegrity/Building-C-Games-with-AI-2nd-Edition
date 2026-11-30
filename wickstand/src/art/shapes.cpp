// The art's shapes, in white for the look to tint: the disc, the ring, the
// two soft glows and the vignette, each filling an image of any size. And
// its two tiles, the floor and the rock, painted from noise and cracks so
// that each repeats without a seam at any size.
#include "art/brush.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "base/easing.h"
#include "base/noise.h"

namespace brush {

namespace {

// Returns how far a pixel's middle is from an image's middle, as a share
// of the way to its edge, so that the edge of the largest ellipse that
// fits the image is 1.
float spread(int32_t x, int32_t y, int32_t w, int32_t h) {
    const float u = (static_cast<float>(x) + 0.5f) /
                        static_cast<float>(w) * 2.0f - 1.0f;
    const float v = (static_cast<float>(y) + 0.5f) /
                        static_cast<float>(h) * 2.0f - 1.0f;
    return std::sqrt(u * u + v * v);
}

// Says whether a pixel's middle is inside the disc that fills an image,
// shrunk a touch so that the corners of small ones round off.
bool inDisc(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (x < 0 || y < 0 || x >= w || y >= h) {
        return false;
    }
    const float rx = static_cast<float>(w) * 0.5f;
    const float ry = static_cast<float>(h) * 0.5f;
    const float dx = (static_cast<float>(x) + 0.5f - rx) / rx;
    const float dy = (static_cast<float>(y) + 0.5f - ry) / ry;
    const float limit = std::max(1.0f - 0.3f / (rx * ry), 0.0f);
    return dx * dx + dy * dy <= limit;
}

// Returns white of a share of full strength, from 0 to 1, with a whisper
// of grain that stops a fade from showing bands.
uint32_t whiteOf(float share, int32_t x, int32_t y) {
    if (share > 0.0f) {
        const float grain = hashUnit(static_cast<uint32_t>(x),
                                     static_cast<uint32_t>(y), 5u) - 0.5f;
        share = clampf(share + grain * (1.5f / 255.0f), 0.0f, 1.0f);
    }
    return rgba(255, 255, 255, static_cast<int32_t>(share * 255.0f + 0.5f));
}

// The 4 by 4 pattern used to dither between shades, as fractions.
constexpr float kBayer[4][4] = {
    {-0.469f, 0.031f, -0.344f, 0.156f},
    {0.281f, -0.219f, 0.406f, -0.094f},
    {-0.281f, 0.219f, -0.406f, 0.094f},
    {0.469f, -0.031f, 0.344f, -0.156f},
};

// The shades a tile is painted in, darkest first.
using Shades = std::array<std::array<int32_t, 3>, 7>;

// The cave floor's shades: a warm, dusty brown.
constexpr Shades kFloorShades = {{
    {30, 23, 20}, {39, 30, 26}, {49, 38, 32}, {60, 47, 39},
    {72, 57, 46}, {86, 68, 54}, {102, 81, 64},
}};

// The chamber's rock's shades, darker and colder than the floor.
constexpr Shades kRockShades = {{
    {14, 12, 12}, {21, 19, 18}, {29, 26, 25}, {38, 34, 32},
    {48, 43, 40}, {60, 54, 50}, {74, 66, 61},
}};

// Returns a number of noise cells that a span of pixels holds, at so many
// cells to 256 pixels, and at least one.
int32_t cellsAcross(int32_t pixels, int32_t per256) {
    return std::max(1, (pixels * per256 + 128) / 256);
}

// Returns layered noise from 0 to 1 that repeats across a tile.
float layered(float x, float y, int32_t w, int32_t h, uint32_t seed) {
    float sum = 0.0f;
    float weight = 0.5f;
    float total = 0.0f;
    int32_t px = cellsAcross(w, 4);
    int32_t py = cellsAcross(h, 4);
    for (uint32_t layer = 0; layer < 4; ++layer) {
        sum += weight * tileNoise(x * static_cast<float>(px) /
                                      static_cast<float>(w),
                                  y * static_cast<float>(py) /
                                      static_cast<float>(h),
                                  px, py, seed + 101u * layer);
        total += weight;
        weight *= 0.5f;
        px *= 2;
        py *= 2;
    }
    return sum / total;
}

// Paints rock into a tile of a size: broad noise, cracks along the borders
// between scattered points, and grit, each shade picked from a list, and
// every part of it repeating across the tile's edges.
Image paintRock(int32_t w, int32_t h, uint32_t seed, const Shades& shades,
                float crackDepth, float grit) {
    Image image;
    image.w = w;
    image.h = h;
    image.px.assign(static_cast<size_t>(w) * static_cast<size_t>(h), 0u);
    const auto fw = static_cast<float>(w);
    const auto fh = static_cast<float>(h);

    // The points whose borders make the cracks, more of them in a bigger
    // tile.
    const int32_t count = std::clamp(
        static_cast<int32_t>(22.0f * fw * fh / 65536.0f + 0.5f), 2, 48);
    std::vector<Vec2> points;
    for (int32_t i = 0; i < count; ++i) {
        const auto at = static_cast<uint32_t>(i);
        const float x = hashUnit(at, 1u, seed) * fw;
        points.push_back(Vec2{x, hashUnit(at, 2u, seed) * fh});
    }
    const int32_t fineX = cellsAcross(w, 32);
    const int32_t fineY = cellsAcross(h, 32);
    const int32_t patchX = cellsAcross(w, 8);
    const int32_t patchY = cellsAcross(h, 8);
    const auto steps = static_cast<int32_t>(shades.size());

    for (int32_t y = 0; y < h; ++y) {
        for (int32_t x = 0; x < w; ++x) {
            const auto fx = static_cast<float>(x);
            const auto fy = static_cast<float>(y);
            const float broad = layered(fx, fy, w, h, seed);
            const float fine =
                tileNoise(fx * static_cast<float>(fineX) / fw,
                          fy * static_cast<float>(fineY) / fh, fineX, fineY,
                          seed + 9u);
            float v = 0.2f + 0.65f * broad + grit * (fine - 0.5f);

            // How near this pixel is to a border between two points, the
            // tile's edges wrapping round.
            float d1 = 1e9f;
            float d2 = 1e9f;
            for (const Vec2& point : points) {
                float dx = std::fabs(fx + 0.5f - point.x);
                float dy = std::fabs(fy + 0.5f - point.y);
                dx = std::min(dx, fw - dx);
                dy = std::min(dy, fh - dy);
                const float d = dx * dx + dy * dy;
                if (d < d1) {
                    d2 = d1;
                    d1 = d;
                } else if (d < d2) {
                    d2 = d;
                }
            }
            const float edge = std::sqrt(d2) - std::sqrt(d1);
            const float patchy =
                tileNoise(fx * static_cast<float>(patchX) / fw,
                          fy * static_cast<float>(patchY) / fh, patchX,
                          patchY, seed + 5u);
            if (patchy > 0.4f) {
                if (edge < 1.3f) {
                    v -= crackDepth * (1.3f - edge) / 1.3f;
                } else if (edge < 2.6f) {
                    v += 0.05f;
                }
            }

            // Grit: a scatter of light and dark specks.
            const float speck = hashUnit(static_cast<uint32_t>(x),
                                         static_cast<uint32_t>(y),
                                         seed + 77u);
            if (speck < 0.012f) {
                v += 0.16f;
            } else if (speck > 0.992f) {
                v -= 0.14f;
            }

            // Dithered only near the edge between two shades.
            const float dither = kBayer[y & 3][x & 3] * 0.55f;
            const auto shade = std::clamp(
                static_cast<int32_t>(std::floor(
                    v * static_cast<float>(steps) + dither)),
                0, steps - 1);
            const auto& c = shades[static_cast<size_t>(shade)];
            image.px[static_cast<size_t>(y * w + x)] = rgba(c[0], c[1], c[2]);
        }
    }
    return image;
}

} // namespace

// Draws one of the shapes, in white, filling an image of a size.
Image drawShape(Picture picture, int32_t w, int32_t h) {
    Image image;
    image.w = w;
    image.h = h;
    image.px.assign(static_cast<size_t>(w) * static_cast<size_t>(h), 0u);
    const uint32_t white = rgba(255, 255, 255);
    for (int32_t y = 0; y < h; ++y) {
        for (int32_t x = 0; x < w; ++x) {
            uint32_t& pixel = image.px[static_cast<size_t>(y * w + x)];
            const float d = spread(x, y, w, h);
            switch (picture) {
            case Picture::Disc:
                pixel = inDisc(x, y, w, h) ? white : 0u;
                break;
            case Picture::Ring:
                // A pixel of the disc beside one that isn't.
                pixel = inDisc(x, y, w, h) &&
                                (!inDisc(x - 1, y, w, h) ||
                                 !inDisc(x + 1, y, w, h) ||
                                 !inDisc(x, y - 1, w, h) ||
                                 !inDisc(x, y + 1, w, h))
                            ? white
                            : 0u;
                break;
            case Picture::Glow: {
                const float edge = std::max(0.0f, 1.0f - d * d);
                pixel = whiteOf(edge * edge, x, y);
                break;
            }
            case Picture::Pool:
                pixel = whiteOf(1.0f - smoothstep(0.5f, 1.0f, d), x, y);
                break;
            default:
                // The vignette: clear in the middle, solid at the corners.
                pixel = whiteOf(smoothstep(0.35f, 1.0f, d / 1.4142f), x, y);
                break;
            }
        }
    }
    return image;
}

// Draws one of the tiles, which repeat without a seam.
Image drawTile(Picture picture, int32_t w, int32_t h) {
    if (picture == Picture::Floor) {
        return paintRock(w, h, 0x5eedu, kFloorShades, 0.28f, 0.25f);
    }
    return paintRock(w, h, 0xb0cau, kRockShades, 0.4f, 0.45f);
}

} // namespace brush
