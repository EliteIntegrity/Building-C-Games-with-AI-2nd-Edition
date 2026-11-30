// The art's own ways of drawing, which its files share: a canvas that
// draws simple shapes at a size of its own design and fills an image of any
// size with them, the colors the pictures are painted in, and noise that
// repeats across a tile. They're in no part's front.
#pragma once

#include <cstdint>

#include "art/art.h"
#include "base/vec2.h"

// The art's own names, kept apart from every other part's.
namespace brush {

// The dark edge drawn round icons and the HUD's pictures.
inline constexpr uint32_t kInk = 0xff141016u;
// The dimmer edge drawn round things lying on the floor.
inline constexpr uint32_t kDim = 0xff1c1e24u;

// A picture being drawn from simple shapes, each placed in the picture's
// own design, such as 16 by 16 for an icon, and drawn into an image of the
// size asked for, so that the same shapes fill an image of any size. Each
// pixel takes a shape's color if its middle is inside the shape, and a
// shape is never thinner than a pixel.
class Canvas {
public:
    // Makes a clear canvas of a size in pixels, for a design of a size.
    Canvas(int32_t width, int32_t height, float designW, float designH);

    // Colors one square of the design, from its top left corner.
    void plot(int32_t x, int32_t y, uint32_t color);

    // Fills a disc of the design.
    void disc(float cx, float cy, float r, uint32_t color);

    // Fills a line of the design, of a width.
    void line(float x0, float y0, float x1, float y1, float width,
              uint32_t color);

    // Fills the squares of the design from one corner to another, both
    // included.
    void box(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);

    // Fills a triangle of the design.
    void tri(Vec2 a, Vec2 b, Vec2 c, uint32_t color);

    // Fills the part of a ring between two radii and two angles, in
    // degrees measured clockwise from the right, from 0 to 360.
    void arc(float cx, float cy, float r0, float r1, float from, float to,
             uint32_t color);

    // Fills a ring between two radii, for a number of degrees either side
    // of a middle angle, even where that crosses the rightward way.
    void arcAround(float cx, float cy, float r0, float r1, float middle,
                   float half, uint32_t color);

    // Draws an arrowhead on an arc's end, pointing on round the circle.
    void arrowhead(float cx, float cy, float r, float angle, float turn,
                   uint32_t color);

    // Puts an edge a pixel wide round everything drawn so far.
    void outline(uint32_t color);

    // Returns the image drawn.
    const Image& image() const { return image_; }

private:
    // Colors every pixel in a box of the design whose middle passes a
    // test, which is given the middle in the design's own units.
    template <typename Inside>
    void fill(Vec2 least, Vec2 most, uint32_t color, Inside inside);

    Image image_;
    float sx_ = 1.0f;     // pixels for each unit of the design, across
    float sy_ = 1.0f;     // and down
    float thin_ = 0.5f;   // half a pixel, in the design's units
};

// Returns smooth noise from 0 to 1 that repeats every period cells across
// and down, at a point measured in cells.
float tileNoise(float x, float y, int32_t periodX, int32_t periodY,
                uint32_t seed);

// Draws one of the shapes, in white, for the look to tint: Disc, Ring,
// Glow, Pool or Vignette.
Image drawShape(Picture picture, int32_t width, int32_t height);

// Draws one of the tiles, which repeat without a seam: Floor or Rock.
Image drawTile(Picture picture, int32_t width, int32_t height);

// Draws one of the things that lie on the floor, or one of the HUD's
// pictures: Remains, Bone, SnappedBone, Glowcap, Heart, Spark or Skull.
Image drawThing(Picture picture, int32_t width, int32_t height);

// Draws one of the upgrades' icons.
Image drawIcon(Picture picture, int32_t width, int32_t height);

// Returns the rows of a character's letter in the font, with # for ink and
// . for paper and a / between rows, or nullptr if the font has none.
const char* glyphRows(char c);

} // namespace brush
