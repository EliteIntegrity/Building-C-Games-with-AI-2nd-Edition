// Tests of the art's front, src/art/art.h, which pin what it promises with
// no screen: that every picture the design's screen needs has a name, an
// icon for each upgrade among them, that each picture is drawn at the size
// the look asks for and shows something, and that the font has its
// letters, each with its edge, and measures a line of them. They're in the
// contract, so that the look's builder draws the pictures against them,
// rather than changing them.
#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "art/art.h"
#include "rules/world.h"

namespace {

// A thing the design's screen shows, with the pictures it's drawn from.
struct DesignPicture {
    const char* thing;
    std::vector<Picture> pictures;
};

// What the design's screen shows that the art draws, from "The Screen" in
// docs/DESIGN.md and the art's list in docs/ARCHITECTURE.md, with the
// upgrades' icons left to a test of their own.
std::vector<DesignPicture> designPictures() {
    using enum Picture;
    return {
        {"Circles to draw the creatures, the caver and the effects from",
         {Disc, Ring}},
        {"The lamplight, warm and fading softly at its edge", {Pool}},
        {"Things that glow show up in the dark by themselves", {Glow}},
        {"The edges of the view flush red when you're hit", {Vignette}},
        {"The cave floor", {Floor}},
        {"The chamber's rock", {Rock}},
        {"Two cavers of the lost expedition... beside their cold lamps",
         {Remains}},
        {"The floor is scattered with... bones", {Bone, SnappedBone}},
        {"A glowcap mushroom... glows teal", {Glowcap}},
        {"Your health, with a heart", {Heart}},
        {"The sparks toward the next level, with a spark", {Spark}},
        {"A skull and the number of creatures felled", {Skull}},
    };
}

// Each upgrade, with the picture of its icon.
std::vector<std::pair<Upgrade, Picture>> icons() {
    return {
        {Upgrade::quick_hands, Picture::QuickHands},
        {Upgrade::heavy_pick, Picture::HeavyPick},
        {Upgrade::bright_lamp, Picture::BrightLamp},
        {Upgrade::wide_swing, Picture::WideSwing},
        {Upgrade::long_haft, Picture::LongHaft},
        {Upgrade::light_boots, Picture::LightBoots},
        {Upgrade::stout_heart, Picture::StoutHeart},
        {Upgrade::lodestone, Picture::Lodestone},
        {Upgrade::hot_wick, Picture::HotWick},
        {Upgrade::backswing, Picture::Backswing},
        {Upgrade::second_wind, Picture::SecondWind},
        {Upgrade::field_dressing, Picture::FieldDressing},
    };
}

// Says whether an image is a given size, with a pixel for every place.
bool sized(const Image& image, int32_t w, int32_t h) {
    return image.w == w && image.h == h &&
           image.px.size() == static_cast<size_t>(w) * static_cast<size_t>(h);
}

// Says whether an image shows something: some pixel isn't fully clear.
bool showsSomething(const Image& image) {
    for (uint32_t pixel : image.px) {
        if ((pixel >> 24) != 0u) {
            return true;
        }
    }
    return false;
}

// Says whether a pixel of an image isn't fully clear.
bool inked(const Image& image, int32_t x, int32_t y) {
    const auto at = static_cast<size_t>(y) * static_cast<size_t>(image.w) +
                    static_cast<size_t>(x);
    return (image.px[at] >> 24) != 0u;
}

// Says whether two images are the same, pixel for pixel.
bool same(const Image& a, const Image& b) {
    return a.w == b.w && a.h == b.h && a.px == b.px;
}

} // namespace

TEST_CASE("Every picture the design's screen needs has a name, and each "
          "name a label of its own") {
    std::vector<int32_t> named(static_cast<size_t>(kPictures), 0);
    for (const DesignPicture& thing : designPictures()) {
        CAPTURE(std::string(thing.thing));
        for (Picture picture : thing.pictures) {
            const auto at = static_cast<int32_t>(picture);
            REQUIRE(at < kPictures);
            ++named[static_cast<size_t>(at)];
        }
    }
    for (const auto& icon : icons()) {
        ++named[static_cast<size_t>(icon.second)];
    }
    std::set<std::string> labels;
    for (int32_t at = 0; at < kPictures; ++at) {
        const auto picture = static_cast<Picture>(at);
        const std::string label = pictureLabel(picture);
        CAPTURE(label);
        CHECK(named[static_cast<size_t>(at)] == 1);
        CHECK_FALSE(label.empty());
        CHECK(label.find_first_not_of("abcdefghijklmnopqrstuvwxyz_") ==
              std::string::npos);
        CHECK(labels.insert(label).second);
    }
    CHECK(std::string(pictureLabel(static_cast<Picture>(kPictures))) == "");
}

TEST_CASE("Each upgrade has an icon, the last pictures, in the order of the "
          "design's table") {
    CHECK(kIcons == kUpgradeCount);
    CHECK(icons().size() == static_cast<size_t>(kUpgradeCount));
    for (const auto& [upgrade, picture] : icons()) {
        CAPTURE(std::string(pictureLabel(picture)));
        CHECK(static_cast<int32_t>(picture) ==
              kPictures - kIcons + static_cast<int32_t>(upgrade));
    }
}

TEST_CASE("Each picture is drawn at the size the look asks for, shows "
          "something, and is the same every time") {
    const std::pair<int32_t, int32_t> showing[] = {
        {8, 8}, {16, 16}, {64, 48}, {11, 30}, {160, 90}};
    const std::pair<int32_t, int32_t> any[] = {
        {1, 1}, {3, 7}, {kMostPictureSide, 2}, {2, kMostPictureSide}};
    for (int32_t at = 0; at < kPictures; ++at) {
        const auto picture = static_cast<Picture>(at);
        CAPTURE(std::string(pictureLabel(picture)));
        for (const auto& [w, h] : showing) {
            CAPTURE(w);
            CAPTURE(h);
            const Image image = drawPicture(picture, w, h);
            CHECK(sized(image, w, h));
            CHECK(showsSomething(image));
            CHECK(same(drawPicture(picture, w, h), image));
        }
        for (const auto& [w, h] : any) {
            CAPTURE(w);
            CAPTURE(h);
            CHECK(sized(drawPicture(picture, w, h), w, h));
        }
    }
}

TEST_CASE("A picture at a size the art can't draw is empty, 0 by 0") {
    const std::pair<int32_t, int32_t> sizes[] = {
        {0, 5}, {5, 0}, {-1, 5}, {5, -3},
        {kMostPictureSide + 1, 5}, {5, kMostPictureSide + 1}};
    for (int32_t at = 0; at < kPictures; ++at) {
        const auto picture = static_cast<Picture>(at);
        CAPTURE(std::string(pictureLabel(picture)));
        for (const auto& [w, h] : sizes) {
            CHECK(sized(drawPicture(picture, w, h), 0, 0));
        }
    }
    CHECK(sized(drawPicture(static_cast<Picture>(kPictures), 8, 8), 0, 0));
}

TEST_CASE("The font has a letter for each of its characters, 7 pixels "
          "tall, with an edge a pixel round it") {
    for (char c : std::string_view(kLetters)) {
        CAPTURE(c);
        CHECK(hasLetter(c));
        const Letter letter = drawLetter(c);
        CHECK(letter.ink.h == kLetterHeight);
        CHECK(letter.ink.w >= 1);
        CHECK(sized(letter.ink, letter.ink.w, kLetterHeight));
        CHECK(sized(letter.edge, letter.ink.w + 2, kLetterHeight + 2));
        // The edge covers every pixel of the letter and every pixel next
        // to one, corners too.
        bool covered = true;
        for (int32_t y = 0; y < letter.ink.h; ++y) {
            for (int32_t x = 0; x < letter.ink.w; ++x) {
                if (!inked(letter.ink, x, y)) {
                    continue;
                }
                for (int32_t dy = 0; dy <= 2; ++dy) {
                    for (int32_t dx = 0; dx <= 2; ++dx) {
                        covered = covered && inked(letter.edge, x + dx,
                                                   y + dy);
                    }
                }
            }
        }
        CHECK(covered);
        CHECK(same(drawLetter(c).ink, letter.ink));
        // Every letter but the space shows something.
        CHECK(showsSomething(letter.ink) == (c != ' '));
    }
}

TEST_CASE("A small letter is drawn as its capital, and a character the "
          "font lacks as a question mark") {
    for (char c = 'a'; c <= 'z'; ++c) {
        CAPTURE(c);
        CHECK(hasLetter(c));
        const auto capital = static_cast<char>(c - 'a' + 'A');
        CHECK(same(drawLetter(c).ink, drawLetter(capital).ink));
    }
    const Letter question = drawLetter('?');
    for (char c : std::string_view("@$^`{|}~\t\n")) {
        CAPTURE(c);
        CHECK_FALSE(hasLetter(c));
        CHECK(same(drawLetter(c).ink, question.ink));
        CHECK(same(drawLetter(c).edge, question.edge));
    }
    CHECK_FALSE(hasLetter(static_cast<char>(200)));
}

TEST_CASE("A line of text is as wide as its letters, with a pixel between "
          "each two") {
    CHECK(textWidth("") == 0);
    CHECK(textWidth("A") == drawLetter('A').ink.w);
    const std::string line = "LV 3, 30/50!";
    int32_t width = 0;
    for (char c : line) {
        width += drawLetter(c).ink.w;
    }
    width += kLetterGap * static_cast<int32_t>(line.size() - 1);
    CHECK(textWidth(line) == width);
    CHECK(textWidth("lv 3, 30/50!") == width);
    // A character the font lacks is as wide as the question mark it's
    // drawn as.
    CHECK(textWidth("@") == textWidth("?"));
}
