// The look's batch and brush: the art's pictures packed into the look's
// textures as it starts, and the ways of drawing from them.
#include "look/paint.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <utility>

namespace paint {

namespace {

// The sizes the look asks the art for its small pictures at, by name.
struct SmallPicture {
    Picture picture;
    int32_t w;
    int32_t h;
};

// The small pictures packed into the atlas, and their sizes: the things on
// the floor and the HUD's at the prototype's sizes, and the icons at 16.
constexpr SmallPicture kSmallPictures[] = {
    {Picture::Remains, 24, 15}, {Picture::Bone, 13, 9},
    {Picture::SnappedBone, 13, 9}, {Picture::Glowcap, 11, 10},
    {Picture::Heart, 11, 10},   {Picture::Spark, 9, 9},
    {Picture::Skull, 11, 11},
};

// How wide the atlas is, and the size of each soft glow and of the tiles.
constexpr int32_t kAtlasWidth = 1024;
constexpr int32_t kGlowSize = 128;
constexpr int32_t kTileSize = 256;

// Places small pictures in one big one, a row at a time.
class Packer {
public:
    // Finds room for a picture, keeps it, and returns where it goes.
    Cell add(Image image) {
        if (x_ + image.w + 1 > kAtlasWidth) {
            x_ = 1;
            y_ += rowH_ + 1;
            rowH_ = 0;
        }
        Cell cell{x_, y_, image.w, image.h};
        x_ += image.w + 1;
        rowH_ = std::max(rowH_, image.h);
        cells_.push_back(cell);
        images_.push_back(std::move(image));
        return cell;
    }

    // Copies every picture into one image just tall enough to hold them.
    Image finish() const {
        Image out;
        out.w = kAtlasWidth;
        out.h = y_ + rowH_ + 1;
        out.px.assign(static_cast<size_t>(out.w) * static_cast<size_t>(out.h),
                      0u);
        for (size_t i = 0; i < images_.size(); ++i) {
            const Image& image = images_[i];
            const Cell& cell = cells_[i];
            for (int32_t row = 0; row < image.h; ++row) {
                std::copy_n(image.px.begin() + row * image.w, image.w,
                            out.px.begin() + (cell.y + row) * out.w + cell.x);
            }
        }
        return out;
    }

private:
    int32_t x_ = 1;
    int32_t y_ = 1;
    int32_t rowH_ = 0;
    std::vector<Cell> cells_;
    std::vector<Image> images_;
};

// Returns an image of a size with every pixel one color.
Image filled(int32_t w, int32_t h, uint32_t color) {
    Image image;
    image.w = w;
    image.h = h;
    image.px.assign(static_cast<size_t>(w) * static_cast<size_t>(h), color);
    return image;
}

// Makes a texture of one of the art's images, whose bytes go red, green,
// blue and alpha, as SDL's RGBA32 does on every machine, or gives nothing.
SDL_Texture* textureOf(SDL_Renderer* renderer, const Image& image,
                       SDL_ScaleMode mode) {
    SDL_Texture* texture =
        SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                          SDL_TEXTUREACCESS_STATIC, image.w, image.h);
    if (!texture) {
        SDL_Log("Couldn't make a texture: %s", SDL_GetError());
        return nullptr;
    }
    const int pitch = image.w * static_cast<int>(sizeof(uint32_t));
    SDL_UpdateTexture(texture, nullptr, image.px.data(), pitch);
    SDL_SetTextureScaleMode(texture, mode);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    return texture;
}

// Returns the character whose letter the font draws for one.
char letterFor(char c) {
    if (c >= 'a' && c <= 'z') {
        c = static_cast<char>(c - 'a' + 'A');
    }
    return hasLetter(c) ? c : '?';
}

} // namespace

// Sets the texture to draw from, its size, and a plain white cell of it.
void Batch::setTexture(SDL_Texture* texture, int32_t w, int32_t h,
                       Cell white) {
    texture_ = texture;
    texW_ = static_cast<float>(w);
    texH_ = static_cast<float>(h);
    white_ = SDL_FPoint{(static_cast<float>(white.x) +
                         static_cast<float>(white.w) * 0.5f) / texW_,
                        (static_cast<float>(white.y) +
                         static_cast<float>(white.h) * 0.5f) / texH_};
}

// Adds part of the texture, stretched over a rectangle of the view.
void Batch::quad(const Cell& from, float x, float y, float w, float h,
                 SDL_FColor color) {
    const auto first = static_cast<int>(corners_.size());
    const float u0 = static_cast<float>(from.x) / texW_;
    const float v0 = static_cast<float>(from.y) / texH_;
    const float u1 = static_cast<float>(from.x + from.w) / texW_;
    const float v1 = static_cast<float>(from.y + from.h) / texH_;
    corners_.push_back(SDL_Vertex{{x, y}, color, {u0, v0}});
    corners_.push_back(SDL_Vertex{{x + w, y}, color, {u1, v0}});
    corners_.push_back(SDL_Vertex{{x + w, y + h}, color, {u1, v1}});
    corners_.push_back(SDL_Vertex{{x, y + h}, color, {u0, v1}});
    for (int at : {0, 1, 2, 0, 2, 3}) {
        order_.push_back(first + at);
    }
}

// Adds a flat triangle, with its own color at each corner.
void Batch::tri(Vec2 a, Vec2 b, Vec2 c, SDL_FColor ca, SDL_FColor cb,
                SDL_FColor cc) {
    const auto first = static_cast<int>(corners_.size());
    corners_.push_back(SDL_Vertex{{a.x, a.y}, ca, white_});
    corners_.push_back(SDL_Vertex{{b.x, b.y}, cb, white_});
    corners_.push_back(SDL_Vertex{{c.x, c.y}, cc, white_});
    for (int at : {0, 1, 2}) {
        order_.push_back(first + at);
    }
}

// Draws everything gathered in a blend mode, and empties the batch.
void Batch::flush(SDL_Renderer* renderer, SDL_BlendMode mode) {
    if (!order_.empty() && texture_) {
        SDL_SetTextureBlendMode(texture_, mode);
        SDL_RenderGeometry(renderer, texture_, corners_.data(),
                           static_cast<int>(corners_.size()), order_.data(),
                           static_cast<int>(order_.size()));
    }
    corners_.clear();
    order_.clear();
}

// Asks the art for every picture at its size, and makes the textures.
Brush::Brush(SDL_Renderer* renderer) : renderer_(renderer) {
    Packer pack;
    white_ = pack.add(filled(4, 4, rgba(255, 255, 255)));
    for (int32_t d = 1; d <= kMostDisc; ++d) {
        discs_[static_cast<size_t>(d)] =
            pack.add(drawPicture(Picture::Disc, d, d));
    }
    for (int32_t d = 3; d <= kMostRing; ++d) {
        rings_[static_cast<size_t>(d)] =
            pack.add(drawPicture(Picture::Ring, d, d));
    }
    for (char c : std::string_view(kLetters)) {
        Letter drawn = drawLetter(c);
        const auto at = static_cast<size_t>(c);
        inks_[at] = pack.add(std::move(drawn.ink));
        edges_[at] = pack.add(std::move(drawn.edge));
    }
    for (const SmallPicture& small : kSmallPictures) {
        pictures_[static_cast<size_t>(small.picture)] =
            pack.add(drawPicture(small.picture, small.w, small.h));
    }
    for (int32_t at = kPictures - kIcons; at < kPictures; ++at) {
        pictures_[static_cast<size_t>(at)] =
            pack.add(drawPicture(static_cast<Picture>(at), 16, 16));
    }
    const Image atlas = pack.finish();
    atlas_ = textureOf(renderer, atlas, SDL_SCALEMODE_NEAREST);
    sprites_.setTexture(atlas_, atlas.w, atlas.h, white_);

    // The soft glow and the pool, side by side, smoothed as they're scaled.
    Image glows = filled(kGlowSize * 2, kGlowSize, 0u);
    const Image soft = drawPicture(Picture::Glow, kGlowSize, kGlowSize);
    const Image pool = drawPicture(Picture::Pool, kGlowSize, kGlowSize);
    for (int32_t row = 0; row < kGlowSize; ++row) {
        const auto from = soft.px.begin() + row * kGlowSize;
        const auto to = glows.px.begin() + row * kGlowSize * 2;
        std::copy_n(from, kGlowSize, to);
        std::copy_n(pool.px.begin() + row * kGlowSize, kGlowSize,
                    to + kGlowSize);
    }
    softGlow_ = Cell{0, 0, kGlowSize, kGlowSize};
    pool_ = Cell{kGlowSize, 0, kGlowSize, kGlowSize};
    glows_ = textureOf(renderer, glows, SDL_SCALEMODE_LINEAR);
    // The pool's middle is solid, so flat shadows are drawn from it.
    const Cell solid{kGlowSize + kGlowSize / 2 - 8, kGlowSize / 2 - 8, 16,
                     16};
    glowBatch_.setTexture(glows_, glows.w, glows.h, solid);

    floor_ = textureOf(renderer,
                       drawPicture(Picture::Floor, kTileSize, kTileSize),
                       SDL_SCALEMODE_NEAREST);
    rock_ = textureOf(renderer,
                      drawPicture(Picture::Rock, kTileSize, kTileSize),
                      SDL_SCALEMODE_NEAREST);
    vignette_ = textureOf(renderer, drawPicture(Picture::Vignette, 160, 90),
                          SDL_SCALEMODE_LINEAR);
}

// Frees the textures.
Brush::~Brush() {
    for (SDL_Texture* texture : {atlas_, glows_, floor_, rock_, vignette_}) {
        if (texture) {
            SDL_DestroyTexture(texture);
        }
    }
}

// Says whether every texture was made.
bool Brush::ready() const {
    return atlas_ && glows_ && floor_ && rock_ && vignette_;
}

// Adds a filled circle, a whole number of pixels across.
void Brush::disc(Vec2 at, float across, SDL_FColor color) {
    const int32_t d =
        std::clamp(static_cast<int32_t>(std::lround(across)), 1, kMostDisc);
    const auto size = static_cast<float>(d);
    sprites_.quad(discs_[static_cast<size_t>(d)],
                  std::floor(at.x - size * 0.5f + 0.5f),
                  std::floor(at.y - size * 0.5f + 0.5f), size, size, color);
}

// Adds a circle's outline, a pixel wide.
void Brush::ring(Vec2 at, float across, SDL_FColor color) {
    const int32_t d =
        std::clamp(static_cast<int32_t>(std::lround(across)), 3, kMostRing);
    const auto size = static_cast<float>(d);
    sprites_.quad(rings_[static_cast<size_t>(d)],
                  std::floor(at.x - size * 0.5f + 0.5f),
                  std::floor(at.y - size * 0.5f + 0.5f), size, size, color);
}

// Adds one pixel.
void Brush::pixel(Vec2 at, SDL_FColor color) {
    rect(std::floor(at.x), std::floor(at.y), 1.0f, 1.0f, color);
}

// Adds a rectangle, from the plain white middle of the atlas's white cell.
void Brush::rect(float x, float y, float w, float h, SDL_FColor color) {
    const Cell middle{white_.x + 1, white_.y + 1, 2, 2};
    sprites_.quad(middle, x, y, w, h, color);
}

// Adds a straight line of a width.
void Brush::line(Vec2 a, Vec2 b, float width, SDL_FColor color) {
    const Vec2 d = b - a;
    const float run = length(d);
    if (run < 0.01f) {
        pixel(a, color);
        return;
    }
    const Vec2 across = perp(d * (1.0f / run)) * (width * 0.5f);
    sprites_.tri(a + across, b + across, b - across, color, color, color);
    sprites_.tri(a + across, b - across, a - across, color, color, color);
}

// Adds a flat triangle, with its own color at each corner.
void Brush::tri(Vec2 a, Vec2 b, Vec2 c, SDL_FColor ca, SDL_FColor cb,
                SDL_FColor cc) {
    sprites_.tri(a, b, c, ca, cb, cc);
}

// Adds one of the small pictures with its top left at a point.
void Brush::picture(Picture picture, float x, float y, SDL_FColor color,
                    float scale) {
    const Cell& cell = pictures_[static_cast<size_t>(picture)];
    sprites_.quad(cell, std::floor(x), std::floor(y),
                  static_cast<float>(cell.w) * scale,
                  static_cast<float>(cell.h) * scale, color);
}

// Adds one of the small pictures with its middle at a point.
void Brush::pictureAt(Picture picture, Vec2 at, SDL_FColor color) {
    const Cell& cell = pictures_[static_cast<size_t>(picture)];
    this->picture(picture, at.x - static_cast<float>(cell.w) * 0.5f,
                  at.y - static_cast<float>(cell.h) * 0.5f, color);
}

// Adds a soft glow, or the lamplight's pool, round a point.
void Brush::glow(Vec2 at, float radius, SDL_FColor color, bool pooled) {
    glowBatch_.quad(pooled ? pool_ : softGlow_, at.x - radius, at.y - radius,
                    radius * 2.0f, radius * 2.0f, color);
}

// Adds a flat triangle to the glows.
void Brush::glowTri(Vec2 a, Vec2 b, Vec2 c, SDL_FColor ca, SDL_FColor cb,
                    SDL_FColor cc) {
    glowBatch_.tri(a, b, c, ca, cb, cc);
}

// Returns the cell of the font's letter for a character.
const Cell& Brush::letter(char c) const {
    return inks_[static_cast<size_t>(letterFor(c))];
}

// Adds a line of words in the game's font, with its dark edge.
float Brush::text(std::string_view words, float x, float y, SDL_FColor color,
                  float scale, Align align, bool edged) {
    const float width = static_cast<float>(textWidth(words)) * scale;
    if (align == Align::Center) {
        x -= std::floor(width * 0.5f);
    } else if (align == Align::Right) {
        x -= width;
    }
    x = std::floor(x);
    y = std::floor(y);
    const float gap = static_cast<float>(kLetterGap) * scale;
    if (edged) {
        const SDL_FColor ink{0.05f, 0.035f, 0.04f, color.a * 0.85f};
        float at = x;
        for (char c : words) {
            const char shown = letterFor(c);
            const Cell& edge = edges_[static_cast<size_t>(shown)];
            if (shown != ' ') {
                sprites_.quad(edge, at - scale, y - scale,
                              static_cast<float>(edge.w) * scale,
                              static_cast<float>(edge.h) * scale, ink);
            }
            at += static_cast<float>(letter(c).w) * scale + gap;
        }
    }
    float at = x;
    for (char c : words) {
        const Cell& ink = letter(c);
        sprites_.quad(ink, at, y, static_cast<float>(ink.w) * scale,
                      static_cast<float>(ink.h) * scale, color);
        at += static_cast<float>(ink.w) * scale + gap;
    }
    return width;
}

// Draws the shapes, pictures and words gathered, in a blend mode.
void Brush::flush(SDL_BlendMode mode) { sprites_.flush(renderer_, mode); }

// Draws the glows gathered, in a blend mode.
void Brush::flushGlows(SDL_BlendMode mode) {
    glowBatch_.flush(renderer_, mode);
}

} // namespace paint
