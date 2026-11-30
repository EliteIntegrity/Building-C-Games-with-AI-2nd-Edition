// The look's own colors and ways of drawing, which its files share: a
// batch of triangles drawn at once, and the brush, which keeps the art's
// pictures as the look's textures and draws discs, rings, lines, glows,
// pictures and words from them, snapped to the view's pixels.
#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

#include "art/art.h"
#include "base/rng.h"
#include "base/vec2.h"
#include "flow/layout.h"
#include "flow/shown.h"
#include "rules/world.h"

// The look's own names, kept apart from every other part's, since the
// look's files share them but they're in no part's front.
namespace paint {

// Returns a color written as 0xRRGGBB, with an opacity, as SDL takes it.
inline SDL_FColor hex(uint32_t rgb, float a = 1.0f) {
    return SDL_FColor{static_cast<float>((rgb >> 16) & 255u) / 255.0f,
                      static_cast<float>((rgb >> 8) & 255u) / 255.0f,
                      static_cast<float>(rgb & 255u) / 255.0f, a};
}

// Returns a color with its brightness scaled, its opacity left alone.
inline SDL_FColor scaled(SDL_FColor c, float k) {
    return SDL_FColor{c.r * k, c.g * k, c.b * k, c.a};
}

// Returns a color with its opacity scaled.
inline SDL_FColor faded(SDL_FColor c, float k) {
    return SDL_FColor{c.r, c.g, c.b, c.a * k};
}

// How bright the dark is where no light reaches: nearly black, and cold.
inline constexpr SDL_FColor kAmbient{7.0f / 255.0f, 8.0f / 255.0f,
                                     13.0f / 255.0f, 1.0f};

// The middle of the view, across and down.
inline constexpr float kMiddleX = kViewWidth / 2.0f;
inline constexpr float kMiddleY = kViewHeight / 2.0f;

// The widest disc and ring the brush keeps, in pixels across.
inline constexpr int32_t kMostDisc = 64;
inline constexpr int32_t kMostRing = 64;

// Returns how high a bat flies above its shadow, bobbing as it flies, by
// how far it has flown, and how low it flutters while it's spent.
inline float batHeight(const Bat& bat, float stride) {
    if (bat.move == BatMove::Spent) {
        return 2.0f;
    }
    if (bat.move == BatMove::Tell) {
        return kHangHeight;
    }
    return 7.0f + SDL_sinf(stride * 0.4f) * 1.5f;
}

// Works out where a patch of fungus's glowing dots are, from its seed,
// round a point, and how big each is, and returns how many there are, up
// to 8.
inline int32_t fungusDots(uint32_t seed, Vec2 at, Vec2* dots,
                          float* sizes) {
    Rng pick(seed);
    const int32_t count = pick.between(4, 7);
    for (int32_t i = 0; i < count; ++i) {
        const Vec2 way = pick.direction();
        dots[i] = at + way * pick.range(0.0f, 5.0f);
        sizes[i] = static_cast<float>(pick.between(1, 2));
    }
    return count;
}

// Where a picture sits in one of the brush's textures, in its pixels.
struct Cell {
    int32_t x = 0;
    int32_t y = 0;
    int32_t w = 0;
    int32_t h = 0;
};

// Which way a line of words lines up with the point it's drawn at.
enum class Align : uint8_t { Left, Center, Right };

// Textured, colored triangles gathered so that they're drawn at once.
class Batch {
public:
    // Sets the texture to draw from, its size, and a cell of it that's
    // plain white, for flat shapes.
    void setTexture(SDL_Texture* texture, int32_t w, int32_t h, Cell white);

    // Adds part of the texture, stretched over a rectangle of the view.
    void quad(const Cell& from, float x, float y, float w, float h,
              SDL_FColor color);

    // Adds a flat triangle, with its own color at each corner.
    void tri(Vec2 a, Vec2 b, Vec2 c, SDL_FColor ca, SDL_FColor cb,
             SDL_FColor cc);

    // Draws everything gathered in a blend mode, and empties the batch.
    void flush(SDL_Renderer* renderer, SDL_BlendMode mode);

private:
    SDL_Texture* texture_ = nullptr;
    float texW_ = 1.0f;
    float texH_ = 1.0f;
    SDL_FPoint white_{0.0f, 0.0f};
    std::vector<SDL_Vertex> corners_;
    std::vector<int> order_;
};

// The art's pictures as textures, and the ways of drawing from them. The
// small pictures, the discs, the rings and the font's letters are packed
// into one texture, so that a frame's shapes are drawn together.
class Brush {
public:
    // Asks the art for every picture at the sizes the look draws it at,
    // and makes the textures, with the window's renderer.
    explicit Brush(SDL_Renderer* renderer);

    // Frees the textures.
    ~Brush();

    // Can't be copied, since it owns its textures.
    Brush(const Brush&) = delete;
    // Can't be copied, since it owns its textures.
    Brush& operator=(const Brush&) = delete;

    // Says whether every texture was made.
    bool ready() const;

    // Adds a filled circle, a whole number of pixels across.
    void disc(Vec2 at, float across, SDL_FColor color);
    // Adds a circle's outline, a pixel wide.
    void ring(Vec2 at, float across, SDL_FColor color);
    // Adds one pixel.
    void pixel(Vec2 at, SDL_FColor color);
    // Adds a rectangle.
    void rect(float x, float y, float w, float h, SDL_FColor color);
    // Adds a straight line of a width.
    void line(Vec2 a, Vec2 b, float width, SDL_FColor color);
    // Adds a flat triangle, with its own color at each corner.
    void tri(Vec2 a, Vec2 b, Vec2 c, SDL_FColor ca, SDL_FColor cb,
             SDL_FColor cc);
    // Adds one of the small pictures with its top left at a point, scaled
    // up by a whole number.
    void picture(Picture picture, float x, float y, SDL_FColor color,
                 float scale = 1.0f);
    // Adds one of the small pictures with its middle at a point.
    void pictureAt(Picture picture, Vec2 at, SDL_FColor color);
    // Adds a soft glow, or the lamplight's pool, round a point.
    void glow(Vec2 at, float radius, SDL_FColor color, bool pooled = false);
    // Adds a flat triangle to the glows, for the light's shadows.
    void glowTri(Vec2 a, Vec2 b, Vec2 c, SDL_FColor ca, SDL_FColor cb,
                 SDL_FColor cc);

    // Adds a line of words in the game's font, with its dark edge so that
    // it reads over anything, and returns how wide it is.
    float text(std::string_view words, float x, float y, SDL_FColor color,
               float scale = 1.0f, Align align = Align::Left,
               bool edged = true);

    // Draws the shapes, pictures and words gathered, in a blend mode.
    void flush(SDL_BlendMode mode);
    // Draws the glows gathered, in a blend mode.
    void flushGlows(SDL_BlendMode mode);

    // Returns the renderer it draws with.
    SDL_Renderer* renderer() const { return renderer_; }
    // Returns the cave floor's tile.
    SDL_Texture* floorTile() const { return floor_; }
    // Returns the chamber's rock's tile.
    SDL_Texture* rockTile() const { return rock_; }
    // Returns the vignette, for the red at the view's edges.
    SDL_Texture* vignette() const { return vignette_; }

private:
    // Returns the cell of the font's letter for a character.
    const Cell& letter(char c) const;

    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* atlas_ = nullptr;     // the small pictures, packed
    SDL_Texture* glows_ = nullptr;     // the soft glow and the pool
    SDL_Texture* floor_ = nullptr;
    SDL_Texture* rock_ = nullptr;
    SDL_Texture* vignette_ = nullptr;
    Batch sprites_;
    Batch glowBatch_;
    Cell white_;
    Cell softGlow_;
    Cell pool_;
    std::array<Cell, kMostDisc + 1> discs_{};
    std::array<Cell, kMostRing + 1> rings_{};
    std::array<Cell, 128> inks_{};    // each letter, by its character
    std::array<Cell, 128> edges_{};   // each letter's edge
    std::array<Cell, kPictures> pictures_{};
};

} // namespace paint
