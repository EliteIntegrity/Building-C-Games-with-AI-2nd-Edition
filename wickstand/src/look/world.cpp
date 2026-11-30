// The look of the world beneath the light: the floor's tiles, the rock
// beyond the chamber's wall, the floor's dressing, the lost cavers'
// remains, the soft shadows beneath things, the stalagmites, and the caver
// with its pick, each drawn from the art's shapes and pictures, as the
// prototype drew them.
#include "look/look.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "base/angles.h"
#include "base/easing.h"
#include "base/noise.h"

using namespace paint;

namespace {

// How many pieces the wall is drawn in, round the chamber.
constexpr int32_t kWallPieces = 256;

// The size of the floor's and the rock's tiles, in pixels.
constexpr float kTile = 256.0f;

// Returns a number for a stalagmite, from where it stands, so that its
// lumps are the same in every frame.
uint32_t seedOf(Vec2 at) {
    return hash3(static_cast<uint32_t>(static_cast<int32_t>(at.x * 8.0f)),
                 static_cast<uint32_t>(static_cast<int32_t>(at.y * 8.0f)),
                 41u);
}

} // namespace

// Draws the cave floor's tile under everything, fixed to the chamber.
void Look::drawFloor() {
    const float left = std::floor(cam_.x / kTile) * kTile;
    const float top = std::floor(cam_.y / kTile) * kTile;
    for (float y = top; y < cam_.y + static_cast<float>(kViewHeight);
         y += kTile) {
        for (float x = left; x < cam_.x + static_cast<float>(kViewWidth);
             x += kTile) {
            const SDL_FRect where{x - cam_.x, y - cam_.y, kTile, kTile};
            SDL_RenderTexture(renderer_, brush_.floorTile(), nullptr, &where);
        }
    }
}

// Draws the rock beyond the chamber's wall, from its tile, shaded darker
// as it rises from the wall's foot into the dark, and the floor darkening
// where it meets the wall.
void Look::drawWall(const World& world) {
    const Wall& wall = world.chamber.wall;
    const Vec2 middle = cam_ + Vec2{kMiddleX, kMiddleY};
    float nearest = 1e9f;
    for (float reach : wall.reach) {
        nearest = std::min(nearest, reach);
    }
    if (length(middle) + 380.0f < nearest - 20.0f) {
        return;
    }
    // Four rings of corners: the wall's foot, its face, and the rock above
    // fading into the dark.
    constexpr std::array<float, 4> kOut = {-1.0f, 7.0f, 30.0f, 900.0f};
    constexpr std::array<float, 4> kShade = {0.95f, 0.72f, 0.42f, 0.22f};
    std::vector<SDL_Vertex> corners;
    corners.reserve((kWallPieces + 1) * 4);
    std::vector<SDL_Vertex> foot;
    foot.reserve((kWallPieces + 1) * 2);
    for (int32_t i = 0; i <= kWallPieces; ++i) {
        const float angle = static_cast<float>(i) * kTau /
                            static_cast<float>(kWallPieces);
        const Vec2 way{std::cos(angle), std::sin(angle)};
        const float reach = wallReach(wall, angle);
        for (size_t k = 0; k < kOut.size(); ++k) {
            const Vec2 at = way * (reach + kOut[k]);
            const Vec2 s = toScreen(at);
            corners.push_back(SDL_Vertex{{s.x, s.y},
                                         {kShade[k], kShade[k], kShade[k], 1},
                                         {at.x / kTile, at.y / kTile}});
        }
        const Vec2 in = toScreen(way * (reach - 14.0f));
        const Vec2 edge = toScreen(way * (reach - 1.0f));
        foot.push_back(SDL_Vertex{{in.x, in.y}, {0, 0, 0, 0}, {0, 0}});
        foot.push_back(SDL_Vertex{{edge.x, edge.y}, {0, 0, 0, 0.6f}, {0, 0}});
    }
    std::vector<int> order;
    order.reserve(kWallPieces * 18);
    for (int i = 0; i < kWallPieces; ++i) {
        for (int k = 0; k < 3; ++k) {
            const int a = i * 4 + k;
            const int b = a + 4;
            for (int at : {a, b, b + 1, a, b + 1, a + 1}) {
                order.push_back(at);
            }
        }
    }
    SDL_RenderGeometry(renderer_, brush_.rockTile(), corners.data(),
                       static_cast<int>(corners.size()), order.data(),
                       static_cast<int>(order.size()));
    order.clear();
    for (int i = 0; i < kWallPieces; ++i) {
        const int a = i * 2;
        for (int at : {a, a + 2, a + 3, a, a + 3, a + 1}) {
            order.push_back(at);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    SDL_RenderGeometry(renderer_, nullptr, foot.data(),
                       static_cast<int>(foot.size()), order.data(),
                       static_cast<int>(order.size()));
}

// Draws the pebbles, cracks, rubble, puddles, fungus and bones that lie
// on the floor in the view. They're kept from left to right, so only
// those across the view are looked at.
void Look::drawDressing(const World& world) {
    const Vec2 lamp = world.caver.pos;
    const auto first = std::lower_bound(
        dressing_.begin(), dressing_.end(), cam_.x - 30.0f,
        [](const Dressing& d, float x) { return d.pos.x < x; });
    for (auto at = first; at != dressing_.end(); ++at) {
        const Dressing& d = *at;
        if (d.pos.x > cam_.x + static_cast<float>(kViewWidth) + 30.0f) {
            break;
        }
        if (!onView(d.pos, 30.0f)) {
            continue;
        }
        const Vec2 s = toScreen(d.pos);
        const Vec2 toLamp = normalized(lamp - d.pos);
        Rng pick(d.seed);
        switch (d.kind) {
        case Dress::Pebbles: {
            const int32_t count = pick.between(1, 3);
            for (int32_t i = 0; i < count; ++i) {
                const float dx = pick.range(-5.0f, 5.0f);
                const Vec2 p = s + Vec2{dx, pick.range(-4.0f, 4.0f)};
                const auto size = static_cast<float>(pick.between(1, 2) * 2);
                const uint32_t tone =
                    pick.chance(0.5f) ? 0x6e6458u : 0x5c534au;
                brush_.disc(p + Vec2{1.0f, 1.0f}, size,
                            hex(0x16120fu, 0.6f));
                brush_.disc(p, size, hex(tone));
                brush_.pixel(p + toLamp * (size * 0.3f), hex(0x8e8272u));
            }
            break;
        }
        case Dress::Rubble: {
            constexpr uint32_t kTones[3] = {0x3e3731u, 0x4a423au, 0x564d44u};
            const int32_t count = pick.between(3, 5);
            for (int32_t i = 0; i < count; ++i) {
                const Vec2 way = pick.direction();
                const Vec2 p = s + way * pick.range(0.0f, 6.0f);
                const auto size = static_cast<float>(pick.between(3, 7));
                const uint32_t tone = kTones[pick.between(0, 2)];
                brush_.disc(p + Vec2{1.0f, 1.5f}, size + 1.0f,
                            hex(0x120f0du, 0.7f));
                brush_.disc(p, size, hex(tone));
                brush_.disc(p + toLamp * (size * 0.22f), size * 0.5f,
                            hex(0x6c6256u));
            }
            break;
        }
        case Dress::Crack: {
            Vec2 p = s;
            float angle = d.angle;
            const int32_t count = pick.between(3, 5);
            for (int32_t i = 0; i < count; ++i) {
                const Vec2 q = p + fromAngle(angle) * pick.range(3.0f, 7.0f);
                brush_.line(p, q, 1.0f, hex(0x181412u, 0.85f));
                p = q;
                angle += pick.range(-0.7f, 0.7f);
            }
            break;
        }
        case Dress::Puddle: {
            const float size = pick.range(9.0f, 18.0f);
            const Vec2 off = fromAngle(d.angle) * (size * 0.3f);
            brush_.disc(s - off, size, hex(0x1c222au));
            brush_.disc(s + off, size * 0.8f, hex(0x1c222au));
            brush_.disc(s - off * 0.3f, size * 0.55f, hex(0x242d37u));
            // The lamp shines back out of the water.
            const Vec2 glint = s + toLamp * (size * 0.25f);
            brush_.pixel(glint, hex(0xc8d4e0u, 0.9f));
            brush_.pixel(glint + perp(toLamp), hex(0x7a8a9cu, 0.7f));
            break;
        }
        case Dress::Fungus: {
            Vec2 dots[8];
            float sizes[8];
            const int32_t count = fungusDots(d.seed, s, dots, sizes);
            for (int32_t i = 0; i < count; ++i) {
                brush_.disc(dots[i], sizes[i], hex(0x2a8a80u));
            }
            break;
        }
        case Dress::Bones:
            brush_.pictureAt(pick.chance(0.5f) ? Picture::Bone
                                               : Picture::SnappedBone,
                             s, SDL_FColor{1.0f, 1.0f, 1.0f, 0.9f});
            break;
        }
    }
}

// Draws the two lost cavers, lying on the floor beside their cold lamps.
void Look::drawRemains(const World& world) {
    for (const LostCaver& lost : world.chamber.lostCavers) {
        if (onView(lost.pos, 30.0f)) {
            brush_.pictureAt(Picture::Remains, toScreen(lost.pos),
                             SDL_FColor{1.0f, 1.0f, 1.0f, 1.0f});
        }
    }
}

// Draws the soft shadows beneath the caver, the creatures and the
// stalagmites, each crawler's and bat's falling away from the lamp.
void Look::drawShadows(const Flow& flow) {
    const World& world = flow.run().world();
    const Vec2 lamp = lampAt(flow);
    brush_.glow(toScreen(world.caver.pos) + Vec2{0.0f, 1.0f}, 9.0f,
                SDL_FColor{0, 0, 0, 0.55f});
    for (const Crawler& crawler : world.crawlers) {
        if (!onView(crawler.pos, 20.0f)) {
            continue;
        }
        const bool elder = crawler.kind == CreatureKind::ElderCrawler;
        const float size = elder ? flow.tuning().elderSize
                                 : flow.tuning().paleSize;
        const Vec2 away = normalized(crawler.pos - lamp);
        const float d = distance(crawler.pos, lamp);
        const Vec2 off = away * std::min(3.5f, d * 0.03f);
        brush_.glow(toScreen(crawler.pos) + off, size * 1.7f,
                    SDL_FColor{0, 0, 0, 0.5f});
    }
    for (const Bat& bat : world.bats) {
        if (!onView(bat.pos, 20.0f)) {
            continue;
        }
        const Vec2 away = normalized(bat.pos - lamp);
        const float d = distance(bat.pos, lamp);
        const float height = bat.move == BatMove::Spent ? 2.0f : 7.0f;
        const Vec2 off = away * std::min(9.0f, height * d / 50.0f);
        brush_.glow(toScreen(bat.pos) + off, 4.5f,
                    SDL_FColor{0, 0, 0, 0.4f});
    }
    for (const Stalagmite& stalagmite : world.chamber.stalagmites) {
        if (onView(stalagmite.pos, stalagmite.size * 2.0f)) {
            brush_.glow(toScreen(stalagmite.pos), stalagmite.size * 1.45f,
                        SDL_FColor{0, 0, 0, 0.6f});
        }
    }
}

// Draws the stalagmites, each a lumpy cone of rock seen from above, lit on
// the side that faces the lamp.
void Look::drawStalagmites(const World& world) {
    const SDL_FColor edge = hex(0x14110fu);
    const SDL_FColor base = hex(0x3a332du);
    const SDL_FColor mid = hex(0x50473eu);
    const SDL_FColor lit = hex(0x685e52u);
    const SDL_FColor tip = hex(0x8c8070u);
    for (const Stalagmite& stalagmite : world.chamber.stalagmites) {
        const float r = stalagmite.size;
        if (!onView(stalagmite.pos, r + 6.0f)) {
            continue;
        }
        const Vec2 s = toScreen(stalagmite.pos);
        const Vec2 toLamp = normalized(world.caver.pos - stalagmite.pos);
        const float d = r * 2.0f;
        Rng pick(seedOf(stalagmite.pos));
        std::array<Vec2, 3> lumps{};
        std::array<float, 3> lumpSize{};
        for (size_t k = 0; k < lumps.size(); ++k) {
            lumps[k] = s + pick.direction() * (r * 0.7f);
            lumpSize[k] = d * pick.range(0.35f, 0.55f);
        }
        for (size_t k = 0; k < lumps.size(); ++k) {
            brush_.disc(lumps[k], lumpSize[k] + 2.0f, edge);
        }
        brush_.disc(s, d + 2.0f, edge);
        for (size_t k = 0; k < lumps.size(); ++k) {
            brush_.disc(lumps[k], lumpSize[k], base);
        }
        brush_.disc(s, d, base);
        brush_.disc(s + toLamp * (r * 0.16f), d * 0.74f, mid);
        brush_.disc(s + toLamp * (r * 0.3f), d * 0.46f, lit);
        brush_.disc(s + toLamp * (r * 0.42f), std::max(2.0f, d * 0.16f),
                    tip);
    }
}

// Draws the caver, seen from above: boots stepping in turn, a pack on its
// back, red shoulders, and the brass helmet with its lamp at the front,
// blinking white while nothing can hurt it. Fallen, it lies flat, with
// its helmet rolled away.
void Look::drawCaver(const Flow& flow) {
    const Caver& caver = flow.run().world().caver;
    const Vec2 s = toScreen(caver.pos);
    const Vec2 f = fromAngle(caver.facing);
    const Vec2 side = perp(f);
    const SDL_FColor ink = hex(0x221412u);
    if (caver.health <= 0.0f) {
        brush_.disc(s - f * 3.0f, 9.0f, ink);
        brush_.disc(s + f * 3.0f, 9.0f, ink);
        brush_.disc(s - f * 3.0f, 7.0f, hex(0x8e3a2au));
        brush_.disc(s + f * 3.0f, 7.0f, hex(0x9c4230u));
        const Vec2 helmet = toScreen(lampAt(flow));
        brush_.disc(helmet, 9.0f, ink);
        brush_.disc(helmet, 7.0f, hex(0xbe9a44u));
        return;
    }
    const bool blink = caver.safe > 0 && std::fmod(time_, 0.14f) < 0.07f;
    const float stride = static_cast<float>(flow.run().world().clock) /
                         static_cast<float>(kStepsPerSecond);
    const float walking = clampf(length(caver.vel) / 40.0f, 0.0f, 1.0f);
    const float step = std::sin(stride * 12.0f) * 2.2f * walking;
    const SDL_FColor boot = hex(0x34241cu);
    brush_.disc(s + side * 2.0f + f * step, 4.0f, ink);
    brush_.disc(s - side * 2.0f - f * step, 4.0f, ink);
    brush_.disc(s + side * 2.0f + f * step, 3.0f, boot);
    brush_.disc(s - side * 2.0f - f * step, 3.0f, boot);

    const SDL_FColor white = hex(0xffffffu);
    const SDL_FColor suit = blink ? white : hex(0xb03e2au);
    const SDL_FColor suitLit = blink ? white : hex(0xd8643eu);
    const Vec2 pack = s - f * 3.4f;
    const Vec2 left = s + side * 2.7f - f * 0.5f;
    const Vec2 right = s - side * 2.7f - f * 0.5f;
    brush_.disc(pack, 8.0f, ink);
    brush_.disc(left, 8.0f, ink);
    brush_.disc(right, 8.0f, ink);
    brush_.disc(pack, 6.0f, hex(0x4a5240u));
    brush_.disc(pack - side * 0.8f, 3.0f, hex(0x5e6a50u));
    brush_.disc(left, 6.0f, suit);
    brush_.disc(right, 6.0f, suit);
    brush_.disc(left + f * 0.8f, 3.0f, suitLit);
    brush_.disc(right + f * 0.8f, 3.0f, suitLit);

    drawPick(s, caver.facing);

    const Vec2 h = s + f * 1.2f;
    brush_.disc(h, 9.0f, ink);
    brush_.disc(h, 7.0f, blink ? white : hex(0xb8902cu));
    brush_.disc(h - f * 0.4f, 5.0f, blink ? white : hex(0xe2bc44u));
    brush_.pixel(h - side * 1.4f - f * 1.0f, hex(0xfae8a0u));
    brush_.disc(h + f * 3.0f, 2.0f, hex(0xfff6dcu));
}

// Draws the pick: resting over the caver's shoulder between swings, and
// sweeping round through the newest swing while it lasts.
void Look::drawPick(Vec2 body, float facing) {
    float angle = facing + 2.3f;
    float reach = 9.0f;
    if (!sweeps_.empty()) {
        const Sweep& sweep = sweeps_.back();
        const float t = clampf(sweep.age / 0.16f, 0.0f, 1.0f);
        const float eased = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        const float start = sweep.angle - sweep.way * sweep.arc * 0.5f;
        angle = start + sweep.way * sweep.arc * eased;
        reach = std::min(sweep.reach * 0.55f, 18.0f);
    }
    const Vec2 way = fromAngle(angle);
    const Vec2 hand = body + way * 4.0f;
    const Vec2 end = body + way * (4.0f + reach);
    const Vec2 across = perp(way);
    brush_.line(hand, end, 2.0f, hex(0x2a1a10u));
    brush_.line(hand, end, 1.0f, hex(0x9a6a3cu));
    brush_.line(end - across * 4.0f, end + across * 3.0f, 2.0f,
                hex(0x8a8c98u));
    brush_.pixel(end - across * 4.0f, hex(0xdcdee8u));
}
