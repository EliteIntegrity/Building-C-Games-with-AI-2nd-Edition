// The art's things that lie on the floor, the HUD's pictures and the
// upgrades' icons, each drawn from simple shapes in a small design of its
// own, as the prototype drew them, and filling an image of any size.
#include "art/brush.h"

#include <cmath>

#include "base/angles.h"

namespace brush {

namespace {

// Packs an opaque color as rgba does, for the constants below.
constexpr uint32_t rgb(uint32_t r, uint32_t g, uint32_t b) {
    return r | g << 8 | b << 16 | 0xff000000u;
}

// The colors of the things and icons, each with a lighter or darker mate.
constexpr uint32_t kSteel = rgb(150, 152, 164);
constexpr uint32_t kSteelHi = rgb(214, 216, 226);
constexpr uint32_t kWood = rgb(132, 86, 46);
constexpr uint32_t kGold = rgb(250, 204, 84);
constexpr uint32_t kGoldHi = rgb(255, 244, 186);
constexpr uint32_t kAmber = rgb(240, 136, 40);
constexpr uint32_t kRed = rgb(206, 52, 46);
constexpr uint32_t kRedHi = rgb(246, 120, 104);
constexpr uint32_t kTeal = rgb(84, 210, 196);
constexpr uint32_t kTealHi = rgb(196, 250, 240);
constexpr uint32_t kGreen = rgb(118, 202, 92);
constexpr uint32_t kGreenHi = rgb(190, 240, 150);
constexpr uint32_t kGreenLo = rgb(58, 124, 58);
constexpr uint32_t kWhite = rgb(246, 242, 232);
constexpr uint32_t kLeather = rgb(126, 80, 48);
constexpr uint32_t kLeatherHi = rgb(166, 112, 70);
constexpr uint32_t kLeatherLo = rgb(70, 44, 30);
constexpr uint32_t kBone = rgb(214, 206, 188);
constexpr uint32_t kBoneLo = rgb(150, 142, 128);
constexpr uint32_t kSuitLo = rgb(96, 52, 44);
constexpr uint32_t kBrassLo = rgb(142, 116, 54);
constexpr uint32_t kBrassHi = rgb(186, 160, 90);
constexpr uint32_t kGlass = rgb(70, 64, 58);

// Draws a pickaxe: a haft from one point to another, and a curved head
// across its end, bending round a point behind it at a radius.
void drawPick(Canvas& c, Vec2 from, Vec2 to, float bend, float thick) {
    c.line(from.x, from.y, to.x, to.y, 1.6f, kWood);
    const Vec2 way = normalized(to - from);
    const Vec2 mid = to - way * bend;
    const float facing = std::atan2(way.y, way.x) * 180.0f / kPi;
    c.arcAround(mid.x, mid.y, bend - thick * 0.5f, bend + thick * 0.5f,
                facing, 52.0f, kSteel);
    c.arcAround(mid.x, mid.y, bend + thick * 0.5f - 0.9f,
                bend + thick * 0.5f, facing - 8.0f, 30.0f, kSteelHi);
}

// Draws the icons of the first six upgrades, on a 16 by 16 design.
void drawFirstIcons(Canvas& c, Picture picture) {
    switch (picture) {
    case Picture::QuickHands:
        drawPick(c, {5.0f, 14.5f}, {11.0f, 8.5f}, 6.0f, 2.0f);
        // Marks that say fast.
        c.line(1.5f, 2.0f, 3.5f, 4.0f, 1.0f, kGold);
        c.line(3.5f, 4.0f, 1.5f, 6.0f, 1.0f, kGold);
        c.line(4.5f, 2.0f, 6.5f, 4.0f, 1.0f, kGold);
        c.line(6.5f, 4.0f, 4.5f, 6.0f, 1.0f, kGold);
        break;
    case Picture::HeavyPick:
        drawPick(c, {3.0f, 14.0f}, {9.0f, 8.0f}, 6.0f, 3.6f);
        c.plot(2, 3, kGold);
        c.plot(3, 2, kGold);
        c.plot(1, 5, kGoldHi);
        c.plot(5, 1, kGoldHi);
        break;
    case Picture::BrightLamp:
        for (int32_t k = 0; k < 8; ++k) {
            const float a = static_cast<float>(k) * kPi / 4.0f;
            c.line(8.0f + std::cos(a) * 5.0f, 8.0f + std::sin(a) * 5.0f,
                   8.0f + std::cos(a) * 6.6f, 8.0f + std::sin(a) * 6.6f,
                   1.3f, kGold);
        }
        c.disc(8.0f, 8.0f, 3.9f, kAmber);
        c.disc(7.6f, 7.6f, 2.9f, kGold);
        c.disc(7.1f, 7.1f, 1.4f, kGoldHi);
        break;
    case Picture::WideSwing:
        c.arc(8.0f, 11.0f, 4.4f, 6.4f, 190.0f, 350.0f, kSteelHi);
        c.arrowhead(8.0f, 11.0f, 5.4f, 350.0f, 1.0f, kSteelHi);
        c.arrowhead(8.0f, 11.0f, 5.4f, 190.0f, -1.0f, kSteelHi);
        c.disc(8.0f, 11.5f, 1.7f, kGold);
        break;
    case Picture::LongHaft:
        drawPick(c, {1.5f, 14.5f}, {11.0f, 5.0f}, 5.0f, 1.8f);
        c.line(10.5f, 12.5f, 14.0f, 12.5f, 1.0f, kGold);
        c.line(12.25f, 10.8f, 12.25f, 14.3f, 1.0f, kGold);
        break;
    default:
        // Light Boots.
        c.box(6, 2, 10, 9, kLeather);
        c.box(6, 9, 13, 11, kLeather);
        c.box(5, 12, 13, 12, kLeatherLo);
        c.line(7.5f, 3.0f, 7.5f, 9.0f, 1.0f, kLeatherHi);
        c.plot(9, 4, kLeatherLo);
        c.plot(9, 6, kLeatherLo);
        c.line(4.5f, 3.5f, 1.5f, 2.5f, 1.0f, kWhite);
        c.line(4.5f, 6.0f, 1.0f, 6.0f, 1.0f, kWhite);
        c.line(4.5f, 8.5f, 2.0f, 9.5f, 1.0f, kWhite);
        break;
    }
}

// Draws the icons of the last six upgrades, on a 16 by 16 design.
void drawLastIcons(Canvas& c, Picture picture) {
    switch (picture) {
    case Picture::StoutHeart:
        c.disc(5.5f, 6.0f, 3.3f, kRed);
        c.disc(10.5f, 6.0f, 3.3f, kRed);
        c.tri({2.3f, 7.0f}, {13.7f, 7.0f}, {8.0f, 13.6f}, kRed);
        c.disc(5.0f, 5.0f, 1.3f, kRedHi);
        break;
    case Picture::Lodestone:
        c.arc(8.0f, 7.0f, 2.5f, 6.0f, 180.0f, 360.0f, kRed);
        c.box(2, 7, 4, 10, kRed);
        c.box(11, 7, 13, 10, kRed);
        c.box(2, 11, 4, 12, kSteelHi);
        c.box(11, 11, 13, 12, kSteelHi);
        c.arc(8.0f, 7.0f, 4.3f, 5.1f, 200.0f, 255.0f, kRedHi);
        c.plot(7, 11, kGold);
        c.plot(8, 13, kGoldHi);
        c.plot(9, 11, kGold);
        break;
    case Picture::HotWick:
        c.disc(8.0f, 10.0f, 4.2f, kAmber);
        c.tri({3.9f, 9.3f}, {12.1f, 9.3f}, {8.0f, 1.2f}, kAmber);
        c.disc(8.0f, 10.6f, 2.6f, kGold);
        c.tri({5.6f, 10.0f}, {10.4f, 10.0f}, {8.0f, 4.6f}, kGold);
        c.disc(8.0f, 11.2f, 1.3f, kGoldHi);
        break;
    case Picture::Backswing:
        c.arc(8.0f, 8.0f, 3.9f, 5.7f, 20.0f, 150.0f, kSteelHi);
        c.arc(8.0f, 8.0f, 3.9f, 5.7f, 200.0f, 330.0f, kSteelHi);
        c.arrowhead(8.0f, 8.0f, 4.8f, 150.0f, 1.0f, kSteelHi);
        c.arrowhead(8.0f, 8.0f, 4.8f, 330.0f, 1.0f, kSteelHi);
        break;
    case Picture::SecondWind:
        c.line(5.0f, 14.0f, 9.5f, 3.5f, 1.1f, kGreenLo);
        c.line(6.2f, 10.0f, 2.6f, 7.4f, 2.8f, kGreen);
        c.line(8.0f, 7.4f, 12.0f, 5.6f, 2.8f, kGreen);
        c.line(9.0f, 4.0f, 7.4f, 1.6f, 2.2f, kGreen);
        c.plot(4, 8, kGreenHi);
        c.plot(10, 6, kGreenHi);
        break;
    default:
        // Field Dressing: a red pouch with a white cross.
        c.box(2, 5, 13, 13, kRed);
        c.box(6, 3, 9, 4, kSteel);
        c.box(7, 6, 8, 12, kWhite);
        c.box(4, 8, 11, 10, kWhite);
        c.line(3.0f, 5.5f, 12.0f, 5.5f, 1.0f, kRedHi);
        break;
    }
}

// Draws what's left of a caver of the lost expedition, on a 24 by 15
// design: bones in a faded red suit, and the helmet rolled off beside them
// with its cold brass lamp.
void drawRemains(Canvas& c) {
    c.disc(11.0f, 9.0f, 3.4f, kSuitLo);
    c.disc(14.0f, 9.5f, 3.0f, kSuitLo);
    c.disc(5.0f, 6.5f, 2.9f, kBone);
    c.box(4, 9, 6, 9, kBoneLo);
    c.plot(4, 6, kDim);
    c.plot(6, 6, kDim);
    c.line(8.0f, 7.0f, 16.0f, 8.0f, 1.0f, kBoneLo);
    for (int32_t k = 0; k < 4; ++k) {
        const float x = 9.5f + 2.0f * static_cast<float>(k);
        c.line(x, 5.0f, x + 0.5f, 10.5f, 1.0f, kBone);
    }
    c.line(9.0f, 12.5f, 16.0f, 13.0f, 1.0f, kBone);
    c.line(16.5f, 8.5f, 20.5f, 11.5f, 1.0f, kBoneLo);
    c.disc(19.5f, 4.5f, 3.0f, kBrassLo);
    c.plot(19, 3, kBrassHi);
    c.plot(17, 5, kGlass);
    c.outline(kDim);
}

} // namespace

// Draws one of the things that lie on the floor, or one of the HUD's
// pictures, in the design the prototype drew it at.
Image drawThing(Picture picture, int32_t w, int32_t h) {
    switch (picture) {
    case Picture::Remains: {
        Canvas c(w, h, 24.0f, 15.0f);
        drawRemains(c);
        return c.image();
    }
    case Picture::Bone: {
        Canvas c(w, h, 13.0f, 9.0f);
        c.line(3.0f, 4.5f, 10.0f, 4.5f, 1.3f, kBone);
        c.disc(2.4f, 3.8f, 1.3f, kBone);
        c.disc(2.4f, 5.4f, 1.3f, kBone);
        c.disc(10.6f, 3.8f, 1.3f, kBone);
        c.disc(10.6f, 5.4f, 1.3f, kBone);
        c.outline(kDim);
        return c.image();
    }
    case Picture::SnappedBone: {
        Canvas c(w, h, 13.0f, 9.0f);
        c.line(3.0f, 6.5f, 9.0f, 2.5f, 1.2f, kBone);
        c.disc(2.6f, 6.0f, 1.2f, kBone);
        c.disc(3.4f, 7.2f, 1.2f, kBone);
        c.plot(9, 2, kBoneLo);
        c.plot(10, 3, kBoneLo);
        c.outline(kDim);
        return c.image();
    }
    case Picture::Glowcap: {
        Canvas c(w, h, 11.0f, 10.0f);
        c.line(3.0f, 8.5f, 3.0f, 5.0f, 1.0f, kBone);
        c.line(6.0f, 8.5f, 6.5f, 3.5f, 1.0f, kBone);
        c.line(8.5f, 8.5f, 8.5f, 6.0f, 1.0f, kBone);
        c.disc(3.0f, 4.4f, 1.8f, kTeal);
        c.disc(6.5f, 3.2f, 2.4f, kTeal);
        c.disc(8.6f, 5.6f, 1.5f, kTeal);
        c.plot(6, 2, kTealHi);
        c.outline(kDim);
        return c.image();
    }
    case Picture::Heart: {
        Canvas c(w, h, 11.0f, 10.0f);
        c.disc(3.6f, 3.6f, 2.4f, kRed);
        c.disc(7.4f, 3.6f, 2.4f, kRed);
        c.tri({1.2f, 4.2f}, {9.8f, 4.2f}, {5.5f, 8.8f}, kRed);
        c.plot(3, 2, kRedHi);
        c.outline(kInk);
        return c.image();
    }
    case Picture::Spark: {
        Canvas c(w, h, 9.0f, 9.0f);
        c.tri({4.5f, 0.6f}, {7.6f, 4.5f}, {4.5f, 8.4f}, kGold);
        c.tri({4.5f, 0.6f}, {1.4f, 4.5f}, {4.5f, 8.4f}, kGold);
        c.disc(4.5f, 4.5f, 1.3f, kGoldHi);
        c.outline(kInk);
        return c.image();
    }
    default: {
        // The skull.
        Canvas c(w, h, 11.0f, 11.0f);
        c.disc(5.5f, 4.8f, 3.7f, kBone);
        c.box(3, 6, 7, 8, kBone);
        c.box(3, 4, 4, 5, kInk);
        c.box(6, 4, 7, 5, kInk);
        c.plot(4, 8, kBoneLo);
        c.plot(6, 8, kBoneLo);
        c.outline(kInk);
        return c.image();
    }
    }
}

// Draws one of the upgrades' icons, on a 16 by 16 design, edged in ink.
Image drawIcon(Picture picture, int32_t w, int32_t h) {
    Canvas c(w, h, 16.0f, 16.0f);
    if (static_cast<int32_t>(picture) <
        static_cast<int32_t>(Picture::StoutHeart)) {
        drawFirstIcons(c, picture);
    } else {
        drawLastIcons(c, picture);
    }
    c.outline(kInk);
    return c.image();
}

} // namespace brush
