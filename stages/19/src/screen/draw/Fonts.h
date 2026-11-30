#pragma once
#include <array>          // std::array, for a font at each size and weight
#include <cstddef>        // std::size_t, for how many fonts there are
#include <string>         // std::string, for the folder, text and problems
#include <unordered_map>  // std::unordered_map, for widths measured before
#include "Canvas.h"

// SDL_ttf's font, which only Fonts.cpp needs to see whole
struct TTF_Font;

namespace screen::draw
{

// The names of the files of Roboto Mono's two weights, in the fonts' folder
constexpr const char* LIGHT_FILE = "RobotoMono-Light.ttf";
constexpr const char* SEMIBOLD_FILE = "RobotoMono-SemiBold.ttf";

// Roboto Mono, opened with SDL_ttf in both weights at every text size, as
// fontSize() gives them, which the real canvas measures and draws text
// with. It needs no window, so the game opens it before there is one, and
// the canvas's harness opens it with none at all
class Fonts
{
public:
    // Fonts that aren't open yet, which measure every text as 0 wide
    Fonts() = default;

    // Closes the fonts, if they're open
    ~Fonts();

    // Fonts own SDL_ttf's, so they can be handed on but not copied
    Fonts(Fonts&& other) noexcept;
    Fonts& operator=(Fonts&& other) noexcept;
    Fonts(const Fonts&) = delete;
    Fonts& operator=(const Fonts&) = delete;

    // Opens both weights at every size, from LIGHT_FILE and SEMIBOLD_FILE in
    // this folder, starting SDL_ttf first. Returns "" if that worked, or
    // what went wrong, and then none of them is open
    std::string open(const std::string& folder);

    // Whether every font is open
    bool isOpen() const;

    // The font for text of this size and weight, or nullptr when the fonts
    // aren't open
    TTF_Font* font(TextSize size, Weight weight) const;

    // How wide a line of text is at this size and in this weight, as SDL_ttf
    // measures the text it would draw: 0 for no text, and for any text when
    // the fonts aren't open. A text measured once is remembered, since
    // wrapping measures the same pieces of text again and again
    int lineWidth(const std::string& text, TextSize size, Weight weight) const;

    // How tall a line is at this size: the font's line skip, the taller of
    // the two weights', which is the same whatever the text, or 0 when the
    // fonts aren't open
    int lineHeight(TextSize size) const;

private:
    // How many sizes there are, from Tiny to Huge
    static constexpr std::size_t SIZES = 5;

    // The place of the font of this size and weight among fonts_
    static std::size_t placeOf(TextSize size, Weight weight);

    // Closes every font that's open, and SDL_ttf, if this started it
    void close();

    std::array<TTF_Font*, SIZES * 2> fonts_{};
    bool started_ = false;   // whether this started SDL_ttf, so must quit it

    // The widths measured so far, of each font's texts. They're forgotten
    // when there are too many, so they never grow without end
    mutable std::array<std::unordered_map<std::string, int>, SIZES * 2>
        widths_;
};

}
