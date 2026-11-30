#pragma once

#include <SDL3/SDL.h>

#include <vector>

// One letter of the line-drawn font: its width and the strokes that draw
// it, in glyph units, where a capital letter is glyphHeight tall.
struct Glyph {
    float width = 0.0f;
    std::vector<std::vector<SDL_FPoint>> strokes;
};

// The height of a capital letter, in glyph units.
inline constexpr float glyphHeight = 10.0f;

// The space left between letters, in glyph units.
inline constexpr float glyphGap = 2.6f;

// Returns the glyph that draws a character (lower case is drawn as
// capitals), or nullptr when the font has no such character.
const Glyph* findGlyph(char c);
