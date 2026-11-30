// The look of the creatures: the Pale and Elder Crawlers, pale and
// segmented, scuttling on six legs, each Pale Crawler in a tint of its own,
// and the Drip Bats, dark, flying above their own shadows on beating wings,
// with the streak behind a bat's swoop. Their eyes, which shine in the
// dark, and the ring round a bat through its tell are drawn with what
// glows, in light.cpp.
#include "look/look.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>

#include "base/angles.h"
#include "look/signs.h"

using namespace paint;

namespace {

// How far a crawler's links stand apart, as followBodies keeps them, for
// a crawler of the Pale Crawler's size.
constexpr float kPaleLinks = 5.0f;

// Returns a color with each of its red, green and blue scaled by a tint,
// and none past full.
SDL_FColor tinted(SDL_FColor c, const std::array<float, 3>& tint) {
    return SDL_FColor{std::min(1.0f, c.r * tint[0]),
                      std::min(1.0f, c.g * tint[1]),
                      std::min(1.0f, c.b * tint[2]), c.a};
}

} // namespace

// Draws the crawlers from the top of the view down, so that nearer ones
// overlap those behind: each body's links trailing behind its head, lit on
// the side that faces the lamp, three pairs of legs scuttling in turn, a
// Pale Crawler in its own tint, and an elder bigger, grayer and mottled. A
// crawler hit flashes white.
void Look::drawCrawlers(const Flow& flow) {
    const World& world = flow.run().world();
    const Vec2 lamp = lampAt(flow);
    order_.clear();
    for (size_t i = 0; i < world.crawlers.size(); ++i) {
        if (onView(world.crawlers[i].pos, 24.0f)) {
            order_.push_back(i);
        }
    }
    std::sort(order_.begin(), order_.end(), [&world](size_t a, size_t b) {
        return world.crawlers[a].pos.y < world.crawlers[b].pos.y;
    });
    for (size_t i : order_) {
        const Crawler& crawler = world.crawlers[i];
        const Body* body = bodyOf(crawlerBodies_, crawler.id);
        const bool elder = crawler.kind == CreatureKind::ElderCrawler;
        const float rad = elder ? flow.tuning().elderSize
                                : flow.tuning().paleSize;
        const Vec2 head = crawler.pos;
        // The links behind the head, spaced for the crawler's size.
        std::array<Vec2, 3> links{};
        for (size_t k = 0; k < links.size(); ++k) {
            const Vec2 kept = body ? body->links[k] : head;
            links[k] = head + (kept - head) * (rad / kPaleLinks);
        }
        Vec2 heading = normalized(head - links[0]);
        if (lengthSq(heading) < 0.5f) {
            heading = normalized(world.caver.pos - head);
        }
        const Vec2 side = perp(heading);
        const Vec2 toLamp = normalized(lamp - head);
        const bool white = body && body->flash > 0.0f;
        const float stride = body ? body->stride : 0.0f;
        const SDL_FColor flash = hex(0xffffffu);
        const SDL_FColor outline = hex(0x2a2224u);
        const std::array<float, 3> tint =
            elder ? std::array<float, 3>{1.0f, 1.0f, 1.0f}
                  : signs::paleTint(crawler.id);
        const SDL_FColor skin =
            white ? flash
                  : tinted(hex(elder ? 0xb4acaau : 0xdad2c2u), tint);
        const SDL_FColor shade =
            white ? flash
                  : tinted(hex(elder ? 0x7c7470u : 0xa0968au), tint);
        const SDL_FColor shine = white ? flash : hex(0xf6f2eau);
        const SDL_FColor leg = tinted(hex(elder ? 0x8a8280u : 0xa89c8eu),
                                      tint);
        const std::array<Vec2, 4> parts = {links[2], links[1], links[0],
                                           head};
        const std::array<float, 4> sizes = {rad * 1.1f, rad * 1.6f,
                                            rad * 1.9f, rad * 1.4f};

        // Three pairs of legs, scuttling in turn, drawn first so that the
        // body covers where they join.
        const float k = rad / 5.0f;
        for (size_t s = 0; s < 3; ++s) {
            const Vec2 base = toScreen(parts[2 - s]);
            const Vec2 ahead = s == 0 ? head : links[s - 1];
            Vec2 dir = normalized(ahead - links[s]);
            if (lengthSq(dir) < 0.5f) {
                dir = heading;
            }
            const Vec2 n = perp(dir);
            const float half = sizes[2 - s] * 0.5f;
            for (float sign : {-1.0f, 1.0f}) {
                const float phase = stride * 0.9f +
                                    static_cast<float>(s) * 2.1f +
                                    (sign > 0.0f ? 0.0f : kPi);
                const float step = std::sin(phase) * 1.8f * k;
                const Vec2 knee = base + n * (sign * (half + 1.5f * k)) +
                                  dir * (step * 0.5f);
                const Vec2 foot =
                    knee + n * (sign * 2.0f * k) + dir * (step - k);
                brush_.line(base, knee, 1.0f, leg);
                brush_.line(knee, foot, 1.0f, leg);
            }
        }

        // Its segments from the tail up, each one's dark edge over the one
        // behind, and each lit on the side that faces the lamp.
        for (size_t p = 0; p < parts.size(); ++p) {
            const Vec2 at = toScreen(parts[p]);
            const float d = sizes[p];
            brush_.disc(at, d + 2.0f, outline);
            brush_.disc(at, d, shade);
            brush_.disc(at + toLamp * (d * 0.12f), d * 0.78f, skin);
            brush_.disc(at + toLamp * (d * 0.26f), std::max(1.0f, d * 0.3f),
                        shine);
        }
        if (elder && !white) {
            // An elder is mottled with age.
            const SDL_FColor mottle = hex(0x6e6662u);
            brush_.disc(toScreen(links[1] - side * (rad * 0.3f)), rad * 0.5f,
                        mottle);
            brush_.disc(toScreen(links[0] + side * (rad * 0.4f)), rad * 0.4f,
                        mottle);
            brush_.disc(toScreen(head - side * (rad * 0.25f)), rad * 0.3f,
                        mottle);
        }
        const Vec2 front = head + heading * (rad * 0.75f);
        const SDL_FColor jaw = hex(0x3a2c2au);
        brush_.pixel(toScreen(front + side * (1.2f * k)), jaw);
        brush_.pixel(toScreen(front - side * (1.2f * k)), jaw);
    }
}

// Draws the Drip Bats above their shadows, on beating wings: hard through
// a tell, swept back in a swoop with a streak behind, and slow while it
// flutters, spent. A bat hit flashes white.
void Look::drawBats(const Flow& flow) {
    const World& world = flow.run().world();
    for (const Bat& bat : world.bats) {
        if (!onView(bat.pos, 24.0f)) {
            continue;
        }
        const Body* body = bodyOf(batBodies_, bat.id);
        const float stride = body ? body->stride : 0.0f;
        const Vec2 q = toScreen(bat.pos) - Vec2{0.0f, batHeight(bat, stride)};
        Vec2 heading = normalized(bat.vel);
        if (lengthSq(heading) < 0.5f) {
            heading = normalized(world.caver.pos - bat.pos);
        }
        const Vec2 side = perp(heading);
        float beat = time_ * 24.0f + static_cast<float>(bat.id) * 1.7f;
        if (bat.move == BatMove::Tell) {
            beat *= 2.0f;
        } else if (bat.move == BatMove::Spent) {
            beat *= 0.4f;
        }
        float flap = std::sin(beat);
        if (bat.move == BatMove::Swoop) {
            flap = -0.8f;  // its wings swept back
            const Vec2 back = q - heading * 14.0f;
            brush_.line(back, q - heading * 3.0f, 2.0f,
                        hex(0xe2d6f0u, 0.35f));
        }
        const bool white = body && body->flash > 0.0f;
        const SDL_FColor wing = white ? hex(0xffffffu) : hex(0x3a3044u);
        const SDL_FColor skin = white ? hex(0xffffffu) : hex(0x6a5c70u);
        const SDL_FColor bone = white ? hex(0xffffffu) : hex(0x6e6276u);
        for (float sign : {-1.0f, 1.0f}) {
            const float span = 6.0f + 2.5f * flap;
            const Vec2 shoulder = q + side * (sign * 1.5f);
            const Vec2 tip =
                q + side * (sign * span) - heading * (1.0f + 1.5f * flap);
            const Vec2 elbow = q + side * (sign * (3.5f + 1.2f * flap)) +
                               heading * 1.5f;
            const Vec2 trail = q + side * (sign * 3.0f) - heading * 3.0f;
            brush_.tri(shoulder, elbow, tip, bone, bone, wing);
            brush_.tri(shoulder, tip, trail, wing, wing, wing);
        }
        brush_.disc(q, 7.0f, hex(0x120e14u));
        brush_.disc(q, 5.0f, skin);
        brush_.disc(q + heading * 2.2f, 4.0f, hex(0x120e14u));
        brush_.disc(q + heading * 2.2f, 3.0f, skin);
        brush_.pixel(q + heading * 3.2f + side * 1.2f, bone);
        brush_.pixel(q + heading * 3.2f - side * 1.2f, bone);

    }
}
