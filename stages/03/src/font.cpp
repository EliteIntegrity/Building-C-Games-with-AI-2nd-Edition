#include "font.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>

namespace {

constexpr float pi = 3.14159265f;

// A letter's width and its strokes in a small path language: "M x y"
// starts a stroke, "L x y" draws a line on to a point, and
// "A cx cy rx ry from to" follows an ellipse between two angles in degrees,
// where 0 points right and 90 points down.
struct GlyphPath {
    char letter;
    float width;
    const char* path;
};

// Every character of the font, drawn on a grid where capitals are 10 tall.
constexpr GlyphPath glyphPaths[] = {
    {' ', 3.2f, ""},
    {'A', 6.4f, "M0 10 L3.2 0 L6.4 10 M1.2 6.6 L5.2 6.6"},
    {'B', 5.8f, "M0 5 L3.2 5 A3.2 7.5 2.6 2.5 -90 90 L0 10 L0 0 L2.8 0 "
                "A2.8 2.5 2.5 2.5 -90 90"},
    {'C', 6.0f, "A3 3 3 3 -25 -180 L0 7 A3 7 3 3 180 25"},
    {'D', 6.0f, "M0 0 L0 10 L2.6 10 A2.6 6.6 3.4 3.4 90 0 L6 3.4 "
                "A2.6 3.4 3.4 3.4 0 -90 L0 0"},
    {'E', 5.2f, "M5.2 0 L0 0 L0 10 L5.2 10 M0 5 L4.4 5"},
    {'F', 5.0f, "M5 0 L0 0 L0 10 M0 5 L4.2 5"},
    {'G', 6.0f, "A3 3 3 3 -25 -180 L0 7 A3 7 3 3 180 0 L6 5.2 L3.4 5.2"},
    {'H', 6.0f, "M0 0 L0 10 M6 0 L6 10 M0 5 L6 5"},
    {'I', 0.0f, "M0 0 L0 10"},
    {'J', 5.0f, "M5 0 L5 7.5 A2.5 7.5 2.5 2.5 0 180"},
    {'K', 5.8f, "M0 0 L0 10 M5.8 0 L0 6.4 M2.1 4.1 L5.8 10"},
    {'L', 5.0f, "M0 0 L0 10 L5 10"},
    {'M', 7.2f, "M0 10 L0 0 L3.6 7 L7.2 0 L7.2 10"},
    {'N', 6.0f, "M0 10 L0 0 L6 10 L6 0"},
    {'O', 6.2f, "M0 3.1 L0 6.9 A3.1 6.9 3.1 3.1 180 0 L6.2 3.1 "
                "A3.1 3.1 3.1 3.1 0 -180"},
    {'P', 5.8f, "M0 10 L0 0 L3 0 A3 2.8 2.8 2.8 -90 90 L0 5.6"},
    {'Q', 6.2f, "M0 3.1 L0 6.9 A3.1 6.9 3.1 3.1 180 0 L6.2 3.1 "
                "A3.1 3.1 3.1 3.1 0 -180 M3.9 7.4 L6.4 10.4"},
    {'R', 5.8f, "M0 10 L0 0 L3 0 A3 2.8 2.8 2.8 -90 90 L0 5.6 "
                "M3.2 5.6 L5.8 10"},
    {'S', 6.0f, "A3 2.6 2.9 2.6 -25 -270 A3 7.5 3 2.5 -90 155"},
    {'T', 6.0f, "M0 0 L6 0 M3 0 L3 10"},
    {'U', 6.0f, "M0 0 L0 7 A3 7 3 3 180 0 L6 0"},
    {'V', 6.4f, "M0 0 L3.2 10 L6.4 0"},
    {'W', 8.6f, "M0 0 L2.1 10 L4.3 2.6 L6.5 10 L8.6 0"},
    {'X', 6.0f, "M0 0 L6 10 M6 0 L0 10"},
    {'Y', 6.2f, "M0 0 L3.1 5.4 L6.2 0 M3.1 5.4 L3.1 10"},
    {'Z', 6.0f, "M0.2 0 L6 0 L0 10 L6 10"},
    {'0', 5.6f, "M0 2.8 L0 7.2 A2.8 7.2 2.8 2.8 180 0 L5.6 2.8 "
                "A2.8 2.8 2.8 2.8 0 -180"},
    {'1', 2.6f, "M0 2.2 L2.6 0 L2.6 10"},
    {'2', 5.6f, "A2.8 2.8 2.8 2.8 -165 25 L0 10 L5.6 10"},
    {'3', 5.6f, "A2.8 2.5 2.5 2.5 -155 90 M1.6 5 L2.8 5 "
                "A2.8 7.5 2.8 2.5 -90 155"},
    {'4', 6.0f, "M4.6 10 L4.6 0 L0 7 L6 7"},
    {'5', 5.6f, "M5.2 0 L0.6 0 L0.3 4.6 A2.8 7.1 2.8 2.9 -115 155"},
    {'6', 5.6f, "M4.4 0 L0.7 5.4 M0 7.2 A2.8 7.2 2.8 2.8 180 540"},
    {'7', 5.6f, "M0 0 L5.6 0 L1.8 10"},
    {'8', 5.6f, "M2.8 4.9 A2.8 2.45 2.45 2.45 90 450 M2.8 4.9 "
                "A2.8 7.45 2.8 2.55 -90 270"},
    {'9', 5.6f, "M5.6 2.8 A2.8 2.8 2.8 2.8 0 360 M4.9 4.6 L1.2 10"},
    {'.', 0.0f, "M0 10"},
    {',', 1.0f, "M1 9.6 L0 11.8"},
    {'!', 0.0f, "M0 0 L0 7 M0 10"},
    {'?', 5.0f, "A2.5 2.5 2.5 2.5 -160 50 L2.5 6.6 L2.5 7.2 M2.5 10"},
    {'+', 5.0f, "M0 5 L5 5 M2.5 2.5 L2.5 7.5"},
    {'-', 3.6f, "M0 5.6 L3.6 5.6"},
    {':', 0.0f, "M0 3.6 M0 10"},
    {'\'', 0.0f, "M0 0 L0 3.2"},
    {'/', 4.0f, "M4 0 L0 10"},
    {'(', 2.8f, "A6.6 5 6.6 6.2 -126 -234"},
    {')', 2.8f, "A-3.8 5 6.6 6.2 -54 54"},
    {'=', 5.0f, "M0 3.8 L5 3.8 M0 6.6 L5 6.6"},
    {'<', 4.0f, "M4 2 L0 5 L4 8"},
    {'>', 4.0f, "M0 2 L4 5 L0 8"},
};

// The whole font, parsed and indexed by character code.
struct Font {
    std::array<Glyph, 128> glyphs;
    std::array<bool, 128> present{};
};

// Reads the next number in a path and moves past it.
float readNumber(const char*& p)
{
    char* end = nullptr;
    const float value = std::strtof(p, &end);
    p = end;
    return value;
}

// Adds the points of part of an ellipse to a stroke.
void addArc(std::vector<SDL_FPoint>& stroke, const float (&v)[6])
{
    const float from = v[4];
    const float to = v[5];
    const int steps =
        std::max(2, static_cast<int>(std::ceil(std::fabs(to - from) / 15)));
    for (int i = 0; i <= steps; ++i) {
        const float degrees = from + (to - from) * i / steps;
        const float a = degrees * pi / 180.0f;
        stroke.push_back(
            {v[0] + v[2] * std::cos(a), v[1] + v[3] * std::sin(a)});
    }
}

// Turns one glyph's path into its strokes.
Glyph parseGlyph(const GlyphPath& source)
{
    Glyph glyph;
    glyph.width = source.width;
    const char* p = source.path;
    while (*p != '\0') {
        const char command = *p++;
        if (command == 'M' || command == 'L') {
            const float x = readNumber(p);
            const float y = readNumber(p);
            if (command == 'M' || glyph.strokes.empty()) {
                glyph.strokes.emplace_back();
            }
            glyph.strokes.back().push_back({x, y});
        } else if (command == 'A') {
            float values[6];
            for (float& value : values) {
                value = readNumber(p);
            }
            if (glyph.strokes.empty()) {
                glyph.strokes.emplace_back();
            }
            addArc(glyph.strokes.back(), values);
        }
    }
    return glyph;
}

// Parses every glyph path into a font.
Font buildFont()
{
    Font font;
    for (const GlyphPath& source : glyphPaths) {
        const auto code = static_cast<unsigned char>(source.letter);
        font.glyphs[code] = parseGlyph(source);
        font.present[code] = true;
    }
    return font;
}

} // namespace

const Glyph* findGlyph(char c)
{
    static const Font font = buildFont();
    const int code = std::toupper(static_cast<unsigned char>(c));
    if (code < 0 || code >= 128 || !font.present[code]) {
        return nullptr;
    }
    return &font.glyphs[code];
}
