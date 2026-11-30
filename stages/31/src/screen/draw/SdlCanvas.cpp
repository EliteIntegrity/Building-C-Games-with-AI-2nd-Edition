// How the real canvas draws boxes, lines and text with SDL and SDL_ttf, and
// measures and wraps text, as SdlCanvas.h says. Its pictures are in
// SdlPictures.cpp and its lamplight in SdlLight.cpp
#include "SdlCanvas.h"
#include <algorithm>   // std::min and std::max, for a line's ends
#include <cmath>       // std::sqrt and std::round, for lines and pixels
#include <utility>     // std::move, for the fonts and the folder
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "TextWrap.h"

namespace screen::draw
{

namespace
{

// How often the text ready to draw is looked through, in frames, and how
// many frames text can go undrawn before it's let go of
constexpr std::uint64_t SWEEP_EVERY = 60;
constexpr std::uint64_t KEPT_FOR = 120;

// A box as SDL's rectangle
SDL_FRect rectOf(const Box& box)
{
    return SDL_FRect{static_cast<float>(box.x), static_cast<float>(box.y),
                     static_cast<float>(box.width),
                     static_cast<float>(box.height)};
}

// A part of a color, from 0 to 255, as SDL's part of one, from 0 to 1
float partOf(std::uint8_t part)
{
    return static_cast<float>(part) / 255.0f;
}

// A color as SDL's, with each part from 0 to 1, for a corner of a triangle
SDL_FColor colorOf(Color color)
{
    return SDL_FColor{partOf(color.r), partOf(color.g), partOf(color.b),
                      partOf(color.a)};
}

// The middle of the unit at this point, in SDL's units
SDL_FPoint middleOf(Point point)
{
    return SDL_FPoint{static_cast<float>(point.x) + 0.5f,
                      static_cast<float>(point.y) + 0.5f};
}

// The key that a line of text drawn lately is kept under: its size, its
// weight and its text
std::string keyOf(const std::string& text, TextSize size, Weight weight)
{
    return std::string(1, static_cast<char>('0' + static_cast<int>(size))) +
           (weight == Weight::SemiBold ? 'S' : 'L') + text;
}

}

SdlCanvas::SdlCanvas(Fonts fonts, std::string pictureFolder)
    : fonts_(std::move(fonts)), pictureFolder_(std::move(pictureFolder))
{
}

SdlCanvas::~SdlCanvas()
{
    forgetAll();
}

void SdlCanvas::attach(SDL_Renderer* renderer)
{
    if (renderer != renderer_)
    {
        forgetAll();
        renderer_ = renderer;
    }
}

void SdlCanvas::startFrame()
{
    ++frame_;
    if (renderer_ != nullptr)
    {
        // Every color with less than 255 alpha blends with what's under it
        SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
        followScale();
    }

    // From Chapter 24, the pictures are looked through every frame, so one
    // is let go as soon as it has gone PICTURE_FRAMES frames undrawn
    letGoOfPictures();
    if (frame_ % SWEEP_EVERY != 0)
    {
        return;
    }
    for (auto ready = texts_.begin(); ready != texts_.end();)
    {
        if (ready->second.lastFrame + KEPT_FOR < frame_)
        {
            SDL_DestroyTexture(ready->second.texture);
            ready = texts_.erase(ready);
        }
        else
        {
            ++ready;
        }
    }
}

void SdlCanvas::fillBox(const Box& box, Color color)
{
    if (renderer_ == nullptr || box.width <= 0 || box.height <= 0)
    {
        return;
    }
    if (turned() != nullptr)
    {
        fillTurned(box, color);
        return;
    }
    SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
    const SDL_FRect rect = rectOf(box);
    SDL_RenderFillRect(renderer_, &rect);
}

void SdlCanvas::outlineBox(const Box& box, Color color, int thickness)
{
    if (renderer_ == nullptr || thickness <= 0 || box.width <= 0 ||
        box.height <= 0)
    {
        return;
    }

    // Edges that would meet in the middle fill the whole box, and from
    // Chapter 28, a turned box's edges are a band of their own
    if (2 * thickness >= box.width || 2 * thickness >= box.height)
    {
        fillBox(box, color);
        return;
    }
    if (turned() != nullptr)
    {
        outlineTurned(box, color, thickness);
        return;
    }

    // The top and the bottom run the whole width, and the sides between
    // them, so no corner is drawn twice, which would blend it twice
    const int inside = box.height - 2 * thickness;
    const SDL_FRect bars[] = {
        rectOf({box.x, box.y, box.width, thickness}),
        rectOf({box.x, box.y + box.height - thickness, box.width, thickness}),
        rectOf({box.x, box.y + thickness, thickness, inside}),
        rectOf({box.x + box.width - thickness, box.y + thickness, thickness,
                inside})};
    SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
    SDL_RenderFillRects(renderer_, bars, 4);
}

void SdlCanvas::drawLine(Point from, Point to, Color color, int thickness)
{
    if (renderer_ == nullptr || thickness <= 0 || from == to)
    {
        return;
    }

    // A line across or down is a box, a unit for each unit along it, its
    // first end's unit included and its last's not, as a box's far edge
    // isn't, centered on the points
    const int half = thickness / 2;
    if (from.y == to.y)
    {
        fillBox({std::min(from.x, to.x), from.y - half,
                 std::max(from.x, to.x) - std::min(from.x, to.x), thickness},
                color);
        return;
    }
    if (from.x == to.x)
    {
        fillBox({from.x - half, std::min(from.y, to.y), thickness,
                 std::max(from.y, to.y) - std::min(from.y, to.y)},
                color);
        return;
    }

    // Any other line is a bar of two triangles, through the middles of the
    // units the points name, each side half its thickness from the points
    const float dx = static_cast<float>(to.x - from.x);
    const float dy = static_cast<float>(to.y - from.y);
    const float length = std::sqrt(dx * dx + dy * dy);
    const float across = static_cast<float>(thickness) / 2.0f / length;
    SDL_FPoint side = {-dy * across, dx * across};
    SDL_FPoint start = middleOf(from);
    SDL_FPoint end = middleOf(to);

    // From Chapter 28, a turned line's ends land where the turn takes
    // them, and its sides turn with it
    if (const Turned* turn = turned())
    {
        start = {turn->a * start.x + turn->b * start.y + turn->x0,
                 turn->c * start.x + turn->d * start.y + turn->y0};
        end = {turn->a * end.x + turn->b * end.y + turn->x0,
               turn->c * end.x + turn->d * end.y + turn->y0};
        side = {turn->a * side.x + turn->b * side.y,
                turn->c * side.x + turn->d * side.y};
    }
    const SDL_FColor shade = colorOf(color);
    const SDL_Vertex corners[] = {
        {{start.x + side.x, start.y + side.y}, shade, {0.0f, 0.0f}},
        {{start.x - side.x, start.y - side.y}, shade, {0.0f, 0.0f}},
        {{end.x + side.x, end.y + side.y}, shade, {0.0f, 0.0f}},
        {{end.x - side.x, end.y - side.y}, shade, {0.0f, 0.0f}}};
    const int triangles[] = {0, 1, 2, 1, 3, 2};
    SDL_RenderGeometry(renderer_, nullptr, corners, 4, triangles, 6);
}

void SdlCanvas::drawText(const std::string& text, const Box& box,
                         TextSize size, Align align, Color color,
                         Weight weight)
{
    const int width = lineWidth(text, size, weight);
    drawLineOfText(text, leftOf(box, width, align), topOf(box, size), size,
                   color, weight);
}

void SdlCanvas::drawSpans(const std::vector<Span>& spans, const Box& box,
                          TextSize size, Align align)
{
    int x = leftOf(box, lineWidth(spans, size), align);
    const int y = topOf(box, size);
    for (const Span& span : spans)
    {
        drawLineOfText(span.text, x, y, size, span.color, span.weight);
        x += lineWidth(span.text, size, span.weight);
    }
}

int SdlCanvas::lineWidth(const std::string& text, TextSize size,
                         Weight weight) const
{
    return fonts_.lineWidth(text, size, weight);
}

int SdlCanvas::lineWidth(const std::vector<Span>& spans, TextSize size) const
{
    int width = 0;
    for (const Span& span : spans)
    {
        width += lineWidth(span.text, size, span.weight);
    }
    return width;
}

int SdlCanvas::lineHeight(TextSize size) const
{
    return fonts_.lineHeight(size);
}

std::vector<std::string> SdlCanvas::wrapText(const std::string& text,
                                             int width, TextSize size,
                                             Weight weight) const
{
    std::vector<std::string> lines;
    for (const std::vector<Span>& line :
         wrapSpans({Span{text, Color{}, weight}}, width, size))
    {
        std::string joined;
        for (const Span& piece : line)
        {
            joined += piece.text;
        }
        lines.push_back(joined);
    }
    return lines;
}

std::vector<std::vector<Span>> SdlCanvas::wrapSpans(
    const std::vector<Span>& spans, int width, TextSize size) const
{
    const PieceWidth pieceWidth = [this, size](const std::string& text,
                                               Weight weight)
    {
        return lineWidth(text, size, weight);
    };
    return wrapWithWidths(spans, width, pieceWidth);
}

const SdlCanvas::ReadyText* SdlCanvas::readyText(const std::string& text,
                                                 TextSize size, Weight weight)
{
    const std::string key = keyOf(text, size, weight);
    const auto found = texts_.find(key);
    if (found != texts_.end())
    {
        found->second.lastFrame = frame_;
        return &found->second;
    }

    // From playtest 4, drawn from the font at the size it takes in the
    // window's pixels, so it's never scaled up
    TTF_Font* font = fonts_.drawingFont(size, weight);
    if (renderer_ == nullptr || font == nullptr)
    {
        return nullptr;
    }
    SDL_Surface* surface = TTF_RenderText_Blended(
        font, text.data(), text.size(), SDL_Color{255, 255, 255, 255});
    if (surface == nullptr)
    {
        return nullptr;
    }
    ReadyText ready;
    ready.texture = SDL_CreateTextureFromSurface(renderer_, surface);
    ready.width = surface->w;
    ready.height = surface->h;
    ready.lastFrame = frame_;
    SDL_DestroySurface(surface);
    if (ready.texture == nullptr)
    {
        return nullptr;
    }
    SDL_SetTextureBlendMode(ready.texture, SDL_BLENDMODE_BLEND);
    return &texts_.emplace(key, ready).first->second;
}

void SdlCanvas::drawLineOfText(const std::string& text, int x, int y,
                               TextSize size, Color color, Weight weight)
{
    if (text.empty())
    {
        return;
    }
    const ReadyText* ready = readyText(text, size, weight);
    if (ready == nullptr)
    {
        return;
    }
    SDL_SetTextureColorMod(ready->texture, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(ready->texture, color.a);

    // From playtest 4: its pixels are the window's, so it goes where the
    // nearest whole pixel to its corner is, at its own size in pixels; and
    // from Chapter 28, turned text goes where its turn takes it
    const float scale = fonts_.drawingScale();
    if (turned() != nullptr)
    {
        drawTurned(ready->texture,
                   SDL_FRect{static_cast<float>(x), static_cast<float>(y),
                             static_cast<float>(ready->width) / scale,
                             static_cast<float>(ready->height) / scale},
                   false);
        return;
    }
    const auto pixel = [scale](int unit, float offset)
    {
        return (std::round(static_cast<float>(unit) * scale + offset) -
                offset) /
               scale;
    };
    const SDL_FRect where = {pixel(x, offsetX_), pixel(y, offsetY_),
                             static_cast<float>(ready->width) / scale,
                             static_cast<float>(ready->height) / scale};
    SDL_RenderTexture(renderer_, ready->texture, nullptr, &where);
}

void SdlCanvas::followScale()
{
    // The window's letterbox: how many pixels a game unit is, and where the
    // game's corner is among the window's pixels
    SDL_FRect shown = {0.0f, 0.0f, 0.0f, 0.0f};
    if (!SDL_GetRenderLogicalPresentationRect(renderer_, &shown) ||
        shown.w <= 0.0f || shown.h <= 0.0f)
    {
        return;
    }
    const float scale =
        std::min(shown.w / static_cast<float>(SCREEN_WIDTH),
                 shown.h / static_cast<float>(SCREEN_HEIGHT));
    offsetX_ = shown.x;
    offsetY_ = shown.y;
    if (fonts_.scaleDrawing(scale))
    {
        // Text drawn at the old scale is let go of, to be drawn again
        for (const auto& ready : texts_)
        {
            SDL_DestroyTexture(ready.second.texture);
        }
        texts_.clear();
    }
}

int SdlCanvas::leftOf(const Box& box, int width, Align align) const
{
    switch (align)
    {
    case Align::Left:
        return box.x;
    case Align::Center:
        return box.x + (box.width - width) / 2;
    case Align::Right:
        return box.x + box.width - width;
    }
    return box.x;
}

int SdlCanvas::topOf(const Box& box, TextSize size) const
{
    return box.y + (box.height - lineHeight(size)) / 2;
}

void SdlCanvas::forgetAll()
{
    for (const auto& ready : texts_)
    {
        SDL_DestroyTexture(ready.second.texture);
    }
    texts_.clear();
    for (const auto& picture : pictures_)
    {
        for (SDL_Texture* halving : picture.second.halvings)
        {
            SDL_DestroyTexture(halving);
        }
    }
    pictures_.clear();
    if (glow_ != nullptr)
    {
        SDL_DestroyTexture(glow_);
        glow_ = nullptr;
    }
}

}
