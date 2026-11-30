// How Fonts opens Roboto Mono with SDL_ttf, and measures text with it, as
// Fonts.h says
#include "Fonts.h"
#include <algorithm>   // std::max, for the taller weight's line
#include <cmath>       // std::fabs, for whether the drawing scale changed
#include <utility>     // std::exchange and std::swap, for handing fonts on
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace screen::draw
{

namespace
{

// Every size, from the smallest, in the order of fonts_
constexpr TextSize ALL_SIZES[] = {TextSize::Tiny, TextSize::Small,
                                  TextSize::Medium, TextSize::Large,
                                  TextSize::Huge};

// The most widths remembered for one font before they're all forgotten
constexpr std::size_t MOST_WIDTHS = 4096;

// The fewest pixels a game unit is drawn at, for a window too small to read
constexpr float LEAST_SCALE = 0.25f;

}

Fonts::~Fonts()
{
    close();
}

Fonts::Fonts(Fonts&& other) noexcept
    : fonts_(std::exchange(other.fonts_, {})),
      drawing_(std::exchange(other.drawing_, {})),
      scale_(std::exchange(other.scale_, 1.0f)),
      started_(std::exchange(other.started_, false)),
      widths_(std::move(other.widths_))
{
}

Fonts& Fonts::operator=(Fonts&& other) noexcept
{
    if (this != &other)
    {
        close();
        fonts_ = std::exchange(other.fonts_, {});
        drawing_ = std::exchange(other.drawing_, {});
        scale_ = std::exchange(other.scale_, 1.0f);
        started_ = std::exchange(other.started_, false);
        widths_ = std::move(other.widths_);
    }
    return *this;
}

std::string Fonts::open(const std::string& folder)
{
    close();
    if (!TTF_Init())
    {
        return std::string("Couldn't start SDL_ttf: ") + SDL_GetError();
    }
    started_ = true;

    const Weight weights[] = {Weight::Light, Weight::SemiBold};
    for (const Weight weight : weights)
    {
        const std::string path =
            folder + "/" +
            (weight == Weight::Light ? LIGHT_FILE : SEMIBOLD_FILE);
        for (const TextSize size : ALL_SIZES)
        {
            const float points = static_cast<float>(fontSize(size));
            TTF_Font* font = TTF_OpenFont(path.c_str(), points);
            TTF_Font* drawing = TTF_OpenFont(path.c_str(), points);
            if (font == nullptr || drawing == nullptr)
            {
                const std::string problem = "Couldn't open the font " + path +
                                            ": " + SDL_GetError();
                if (font != nullptr)
                {
                    TTF_CloseFont(font);
                }
                if (drawing != nullptr)
                {
                    TTF_CloseFont(drawing);
                }
                close();
                return problem;
            }
            // From Chapter 25, the fonts text is measured with are lightly
            // hinted too, so they measure every line exactly as the
            // recording canvas does, on Windows and in a browser alike, as
            // "The Text" in docs/SAME.md says, where SDL_ttf's own hinting
            // moves some lines a unit or more, differently in each
            TTF_SetFontHinting(font, TTF_HINTING_LIGHT);
            TTF_SetFontHinting(drawing, TTF_HINTING_LIGHT);
            fonts_[placeOf(size, weight)] = font;
            drawing_[placeOf(size, weight)] = drawing;
        }
    }
    scale_ = 1.0f;
    return "";
}

bool Fonts::scaleDrawing(float pixelsPerUnit)
{
    // A scale within a thousandth of the one before is the same, and one
    // too small to read is drawn at the smallest that is
    const float scale = std::max(pixelsPerUnit, LEAST_SCALE);
    if (std::fabs(scale - scale_) < 0.001f)
    {
        return false;
    }
    scale_ = scale;
    for (const TextSize size : ALL_SIZES)
    {
        for (const Weight weight : {Weight::Light, Weight::SemiBold})
        {
            TTF_Font* drawing = drawing_[placeOf(size, weight)];
            if (drawing != nullptr)
            {
                TTF_SetFontSize(drawing,
                                static_cast<float>(fontSize(size)) * scale);
            }
        }
    }
    return true;
}

float Fonts::drawingScale() const
{
    return scale_;
}

TTF_Font* Fonts::drawingFont(TextSize size, Weight weight) const
{
    // At a pixel a unit, text is drawn with the fonts it's measured with
    if (std::fabs(scale_ - 1.0f) < 0.001f)
    {
        return font(size, weight);
    }
    return drawing_[placeOf(size, weight)];
}

bool Fonts::isOpen() const
{
    return std::all_of(fonts_.begin(), fonts_.end(),
                       [](const TTF_Font* font) { return font != nullptr; });
}

TTF_Font* Fonts::font(TextSize size, Weight weight) const
{
    return fonts_[placeOf(size, weight)];
}

int Fonts::lineWidth(const std::string& text, TextSize size,
                     Weight weight) const
{
    TTF_Font* measuring = font(size, weight);
    if (text.empty() || measuring == nullptr)
    {
        return 0;
    }
    std::unordered_map<std::string, int>& known =
        widths_[placeOf(size, weight)];
    const auto found = known.find(text);
    if (found != known.end())
    {
        return found->second;
    }

    // SDL_ttf would measure up to a "\0" if it were given no length
    int width = 0;
    int height = 0;
    if (!TTF_GetStringSize(measuring, text.data(), text.size(), &width,
                           &height))
    {
        width = 0;
    }
    if (known.size() >= MOST_WIDTHS)
    {
        known.clear();
    }
    known.emplace(text, width);
    return width;
}

int Fonts::lineHeight(TextSize size) const
{
    const TTF_Font* light = font(size, Weight::Light);
    const TTF_Font* semiBold = font(size, Weight::SemiBold);
    if (light == nullptr || semiBold == nullptr)
    {
        return 0;
    }
    return std::max(TTF_GetFontLineSkip(light),
                    TTF_GetFontLineSkip(semiBold));
}

std::size_t Fonts::placeOf(TextSize size, Weight weight)
{
    return static_cast<std::size_t>(size) * 2 +
           (weight == Weight::SemiBold ? 1 : 0);
}

void Fonts::close()
{
    for (auto* set : {&fonts_, &drawing_})
    {
        for (TTF_Font*& font : *set)
        {
            if (font != nullptr)
            {
                TTF_CloseFont(font);
                font = nullptr;
            }
        }
    }
    scale_ = 1.0f;
    for (std::unordered_map<std::string, int>& known : widths_)
    {
        known.clear();
    }
    if (started_)
    {
        TTF_Quit();
        started_ = false;
    }
}

}
