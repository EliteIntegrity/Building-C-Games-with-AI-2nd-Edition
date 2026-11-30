// The art's front: each picture's label, drawing a picture by its name at
// the size the look asks for, and the font's letters, with their edges,
// and the width of a line of them. The pictures themselves are drawn in
// shapes.cpp and things.cpp, and the font's letters are in font.cpp.
#include "art/art.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <string_view>

#include "art/brush.h"

namespace {

// Each picture's name for a file of it, in the order of Picture.
constexpr std::array<const char*, kPictures> kLabels = {
    "disc",        "ring",        "glow",        "pool",
    "vignette",    "floor",       "rock",        "remains",
    "bone",        "snapped_bone", "glowcap",    "heart",
    "spark",       "skull",       "quick_hands", "heavy_pick",
    "bright_lamp", "wide_swing",  "long_haft",   "light_boots",
    "stout_heart", "lodestone",   "hot_wick",    "backswing",
    "second_wind", "field_dressing",
};

// Every name has its label, the last name is the count's, and the icons
// are the last of them.
static_assert(static_cast<int32_t>(Picture::FieldDressing) + 1 == kPictures);
static_assert(static_cast<int32_t>(Picture::QuickHands) + kIcons ==
              kPictures);

// Returns the character whose letter the font draws for a character: its
// capital for a small letter, and a question mark for one it lacks.
char letterFor(char c) {
    if (c >= 'a' && c <= 'z') {
        c = static_cast<char>(c - 'a' + 'A');
    }
    return c != '\0' && std::string_view(kLetters).find(c) !=
                            std::string_view::npos
               ? c
               : '?';
}

// Returns the rows of the letter the font draws for a character.
const char* rowsFor(char c) {
    const char* rows = brush::glyphRows(letterFor(c));
    return rows ? rows : brush::glyphRows('?');
}

// Returns how wide a letter is, from the length of its first row.
int32_t widthOf(const char* rows) {
    const char* slash = std::strchr(rows, '/');
    return static_cast<int32_t>(slash ? slash - rows : std::strlen(rows));
}

// Returns an image of a size with every pixel clear.
Image clear(int32_t w, int32_t h) {
    Image image;
    image.w = w;
    image.h = h;
    image.px.assign(static_cast<size_t>(w) * static_cast<size_t>(h), 0u);
    return image;
}

// Returns the edge that goes round a letter: the letter grown by a pixel
// each way, in white, 2 pixels wider and 2 taller.
Image edgeOf(const Image& ink) {
    Image edge = clear(ink.w + 2, ink.h + 2);
    for (int32_t y = 0; y < ink.h; ++y) {
        for (int32_t x = 0; x < ink.w; ++x) {
            if (ink.px[static_cast<size_t>(y * ink.w + x)] == 0u) {
                continue;
            }
            for (int32_t dy = 0; dy <= 2; ++dy) {
                for (int32_t dx = 0; dx <= 2; ++dx) {
                    const auto at = (y + dy) * edge.w + x + dx;
                    edge.px[static_cast<size_t>(at)] = rgba(255, 255, 255);
                }
            }
        }
    }
    return edge;
}

} // namespace

// Packs a color into one number, in the byte order the images use.
uint32_t rgba(int32_t r, int32_t g, int32_t b, int32_t a) {
    return static_cast<uint32_t>(r) | static_cast<uint32_t>(g) << 8 |
           static_cast<uint32_t>(b) << 16 | static_cast<uint32_t>(a) << 24;
}

// Returns a picture's name for a file of it.
const char* pictureLabel(Picture picture) {
    const auto at = static_cast<size_t>(picture);
    return at < kLabels.size() ? kLabels[at] : "";
}

// Draws a picture at a size, filling it, by the code for its kind.
Image drawPicture(Picture picture, int32_t width, int32_t height) {
    const auto at = static_cast<int32_t>(picture);
    if (at >= kPictures || width < 1 || height < 1 ||
        width > kMostPictureSide || height > kMostPictureSide) {
        return Image{};
    }
    if (at >= kPictures - kIcons) {
        return brush::drawIcon(picture, width, height);
    }
    switch (picture) {
    case Picture::Disc:
    case Picture::Ring:
    case Picture::Glow:
    case Picture::Pool:
    case Picture::Vignette:
        return brush::drawShape(picture, width, height);
    case Picture::Floor:
    case Picture::Rock:
        return brush::drawTile(picture, width, height);
    default:
        return brush::drawThing(picture, width, height);
    }
}

// Says whether the font has a letter of its own for a character.
bool hasLetter(char c) { return c == '?' || letterFor(c) != '?'; }

// Draws the letter of the font for a character, in white, from its rows.
Letter drawLetter(char c) {
    const char* rows = rowsFor(c);
    Letter letter;
    letter.ink = clear(widthOf(rows), kLetterHeight);
    int32_t x = 0;
    int32_t y = 0;
    for (const char* at = rows; *at != '\0'; ++at) {
        if (*at == '/') {
            x = 0;
            ++y;
            continue;
        }
        if (*at == '#' && y < kLetterHeight) {
            const auto place = y * letter.ink.w + x;
            letter.ink.px[static_cast<size_t>(place)] = rgba(255, 255, 255);
        }
        ++x;
    }
    letter.edge = edgeOf(letter.ink);
    return letter;
}

// Returns how wide a line of text is in the font, with a gap between each
// two letters.
int32_t textWidth(std::string_view text) {
    int32_t width = 0;
    for (char c : text) {
        width += widthOf(rowsFor(c));
    }
    const auto gaps = static_cast<int32_t>(text.size()) - 1;
    return text.empty() ? 0 : width + gaps * kLetterGap;
}
