// The look's light. The world is drawn first, as if lit all over, and then
// multiplied by a map of the light, drawn at half the view's size: nearly
// black everywhere, with the lamp's warm pool added where it reaches, the
// stalagmites' shadows cut out of it, and every small light added in.
// What glows is added on top after that, so that it shows in the dark by
// itself: the flame, the sparks, the fungus, the eyes at the edge of the
// light, the brass of the lost cavers' lamps, the embers, a bat's tell,
// the pick's faint arc and its bright sweep.
#include "look/look.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>

#include "base/angles.h"
#include "base/easing.h"
#include "base/noise.h"
#include "flow/arc.h"
#include "flow/shown.h"
#include "look/signs.h"

using namespace paint;

namespace {

// How long the pick's sweep takes, and how long its trail lingers after.
constexpr float kSweepSeconds = 0.16f;
constexpr float kTrailSeconds = 0.12f;

// How faint the pick's arc is, as shares of full brightness: its edge at
// the pick's reach, and the sides of its stretches, so that it shows the
// way without hiding what's beneath it.
constexpr float kArcEdge = 0.22f;
constexpr float kArcSide = 0.1f;

// How far out from the caver's middle the sides of the arc's stretches
// begin, as a share of its reach, as the sweep's do.
constexpr float kArcInner = 0.45f;

// How wide each straight piece of the arc's edge is, in radians.
constexpr float kArcPiece = 0.1f;

// Returns how bright a spark is as it fades, from 1 while it's new to 0
// once it's out, sputtering in its last seconds.
float sparkShine(const Spark& spark, const Tuning& tuning, float seconds) {
    if (spark.flying > 0) {
        return 1.0f;
    }
    const float age = static_cast<float>(spark.age) /
                      static_cast<float>(kStepsPerSecond);
    const float left = tuning.sparkSeconds - age;
    if (left > tuning.sputterSeconds) {
        return 1.0f;
    }
    const float sputter = 0.6f + 0.4f * std::sin(seconds * 30.0f);
    return clampf(left / tuning.sputterSeconds, 0.0f, 1.0f) * sputter;
}

// Returns where a lost caver's brass lamp lies in its remains, which the
// art draws beside its bones.
Vec2 brassOf(const LostCaver& lost) { return lost.pos + Vec2{7.5f, -3.0f}; }

} // namespace

// Draws the light map at half the view's size and multiplies it over the
// world.
void Look::drawLight(const Flow& flow) {
    const World& world = flow.run().world();
    SDL_SetRenderTarget(renderer_, light_);
    SDL_SetRenderScale(renderer_, 0.5f, 0.5f);
    SDL_SetRenderDrawColorFloat(renderer_, kAmbient.r, kAmbient.g,
                                kAmbient.b, 1.0f);
    SDL_RenderClear(renderer_);

    const float reach = drawnReach(flow);
    const Vec2 lamp = toScreen(lampAt(flow));
    if (reach > 1.0f) {
        // A warm halo, the pool of the lamplight, and a hot heart.
        brush_.glow(lamp, reach * 1.2f, hex(0x7a3c14u));
        brush_.glow(lamp, reach, hex(0xffcc90u), true);
        brush_.glow(lamp, reach * 0.45f, hex(0x30261au));
        const float flare = static_cast<float>(world.lamp.flare) /
                            static_cast<float>(kStepsPerSecond);
        if (flare > 0.0f) {
            brush_.glow(lamp, reach * 1.2f,
                        hex(0x705838u, clampf(flare, 0.0f, 1.0f)));
        }
        brush_.flushGlows(SDL_BLENDMODE_ADD);
        drawStalagmiteShadows(world, lampAt(flow), reach);
        brush_.flushGlows(SDL_BLENDMODE_BLEND);
    }

    // The small lights: sparks, fungus, flashes and Hot Wick's burning.
    for (const Spark& spark : world.sparks) {
        if (onView(spark.pos, 30.0f)) {
            const float size = spark.worth > 1 ? 16.0f : 11.0f;
            const float shine = sparkShine(spark, flow.tuning(), time_);
            brush_.glow(toScreen(spark.pos), size,
                        hex(0xb86a20u, 0.9f * shine));
        }
    }
    for (const Dressing& d : dressing_) {
        if (d.kind == Dress::Fungus && onView(d.pos, 30.0f)) {
            const float pulse =
                0.75f + 0.25f * std::sin(time_ * 0.8f + d.angle);
            brush_.glow(toScreen(d.pos), 24.0f, hex(0x123e3au, pulse));
        }
    }
    for (const Flash& flash : flashes_) {
        const float t = flash.age / flash.life;
        brush_.glow(toScreen(flash.pos), flash.radius * (1.0f - 0.4f * t),
                    hex(flash.color, 1.0f - t));
    }
    for (const Crawler& crawler : world.crawlers) {
        const Body* body = bodyOf(crawlerBodies_, crawler.id);
        if (body && body->burning > 0.0f && onView(crawler.pos, 20.0f)) {
            brush_.glow(toScreen(crawler.pos), 12.0f, hex(0x803010u, 0.8f));
        }
    }
    brush_.flushGlows(SDL_BLENDMODE_ADD);

    SDL_SetRenderScale(renderer_, 1.0f, 1.0f);
    SDL_SetRenderTarget(renderer_, view_);
    SDL_RenderTexture(renderer_, light_, nullptr, nullptr);
}

// Draws the shadow each stalagmite in the light throws away from the lamp,
// back into the dark, with soft edges either side. Its near half stays lit.
void Look::drawStalagmiteShadows(const World& world, Vec2 lamp,
                                 float reach) {
    const SDL_FColor solid = kAmbient;
    const SDL_FColor clear{kAmbient.r, kAmbient.g, kAmbient.b, 0.0f};
    const Vec2 at = toScreen(lamp);
    for (const Stalagmite& stalagmite : world.chamber.stalagmites) {
        const Vec2 c = toScreen(stalagmite.pos);
        const Vec2 d = c - at;
        const float away = length(d);
        const float r = stalagmite.size;
        if (away > reach + r || away <= r + 0.5f) {
            continue;
        }
        const Vec2 dir = d * (1.0f / away);
        const Vec2 side = perp(dir);
        const float angle = std::atan2(dir.y, dir.x);
        const float half = std::asin(std::min(1.0f, r / away));
        const float far = reach * 1.6f + 40.0f;
        const Vec2 n1 = c + side * r;
        const Vec2 n2 = c - side * r;
        // Returns the point far off along an angle from the lamp.
        auto out = [&](float a) {
            return at + Vec2{std::cos(a), std::sin(a)} * far;
        };
        const Vec2 f1 = out(angle + half);
        const Vec2 f2 = out(angle - half);
        brush_.glowTri(n1, f1, f2, solid, solid, solid);
        brush_.glowTri(n1, f2, n2, solid, solid, solid);
        constexpr float kSoft = 0.08f;
        brush_.glowTri(n1, out(angle + half + kSoft), f1, solid, clear,
                       solid);
        brush_.glowTri(n2, f2, out(angle - half - kSoft), solid, solid,
                       clear);
    }
}

// Draws what glows, added over the lit world.
void Look::drawGlowing(const Flow& flow) {
    const World& world = flow.run().world();
    const float reach = drawnReach(flow);
    if (reach > 1.0f) {
        // The flame at the front of the helmet, or where the helmet rolled.
        const bool down = world.caver.health <= 0.0f;
        const Vec2 flame =
            down ? lampAt(flow)
                 : world.caver.pos + fromAngle(world.caver.facing) * 4.4f;
        brush_.glow(toScreen(flame), 6.0f, hex(0x8a6a40u, 0.6f));
        brush_.pixel(toScreen(flame), hex(0xfff4d8u));
    }

    for (size_t i = 0; i < world.sparks.size(); ++i) {
        const Spark& spark = world.sparks[i];
        if (!onView(spark.pos, 10.0f)) {
            continue;
        }
        const float shine = sparkShine(spark, flow.tuning(), time_);
        const auto own = static_cast<float>(i);
        const float bob = std::sin(time_ * 3.0f + own);
        const Vec2 s = toScreen(spark.pos) - Vec2{0.0f, 2.0f + bob};
        const float twinkle = 0.75f + 0.25f * std::sin(time_ * 9.0f +
                                                       own * 1.3f);
        const bool big = spark.worth > 1;
        brush_.glow(s, big ? 7.0f : 4.5f,
                    hex(0xff9a30u, 0.8f * shine * twinkle));
        const SDL_FColor core = hex(0xfff0c0u, shine);
        if (big) {
            brush_.rect(std::floor(s.x) - 1.0f, std::floor(s.y) - 1.0f, 2.0f,
                        2.0f, core);
        } else {
            brush_.pixel(s, core);
        }
        if (spark.flying > 0 && lengthSq(spark.vel) > 100.0f) {
            const Vec2 back = normalized(spark.vel) * -2.0f;
            brush_.pixel(s + back, hex(0xff9a30u, 0.6f));
            brush_.pixel(s + back * 2.0f, hex(0xff9a30u, 0.3f));
        }
    }

    for (const Dressing& d : dressing_) {
        if (d.kind != Dress::Fungus || !onView(d.pos, 10.0f)) {
            continue;
        }
        Vec2 dots[8];
        float sizes[8];
        const int32_t count = fungusDots(d.seed, toScreen(d.pos), dots, sizes);
        for (int32_t i = 0; i < count; ++i) {
            const float pulse =
                0.5f + 0.3f * std::sin(time_ * 1.3f + static_cast<float>(i) +
                                       d.angle * 3.0f);
            brush_.disc(dots[i], sizes[i], hex(0x3cd8c0u, pulse));
        }
    }

    drawEyes(flow, reach);

    for (const Particle& bit : particles_) {
        if (bit.kind == Bit::Ember && onView(bit.pos, 10.0f)) {
            const Vec2 s = toScreen(bit.pos) - Vec2{0.0f, bit.height};
            brush_.pixel(s, hex(bit.color, 1.0f - bit.age / bit.life));
        }
    }
    drawArc(flow);
    drawSweeps(toScreen(world.caver.pos));
    brush_.flushGlows(SDL_BLENDMODE_ADD);
    brush_.flush(SDL_BLENDMODE_ADD);
}

// Draws the eyes that shine at the edge of the light, red for crawlers and
// amber for bats, brightest out in the dark, each blinking in its own
// time, by the run's steps, as flow/shown.h has it, which the bot sees by
// too; a bat's flaring red through its tell, with a wide white ring that
// blinks as it closes in on it; and the glint of each lost caver's lamp
// that still holds its oil.
void Look::drawEyes(const Flow& flow, float reach) {
    const World& world = flow.run().world();
    const Vec2 lamp = lampAt(flow);
    const float outer = eyesReach(reach);
    const int64_t steps = flow.steps();
    // Draws a pair of eyes of a tint round a head, looking along a way.
    auto eyes = [&](Vec2 head, Vec2 look, float apart, float shine,
                    uint32_t tint, float size) {
        const Vec2 side = perp(look) * apart;
        const Vec2 s = toScreen(head);
        brush_.rect(std::floor(s.x + side.x), std::floor(s.y + side.y), size,
                    size, hex(tint, shine));
        brush_.rect(std::floor(s.x - side.x), std::floor(s.y - side.y), size,
                    size, hex(tint, shine));
        brush_.glow(s, 4.5f, hex(tint, shine * 0.5f));
    };
    // Returns how brightly eyes at a distance from the lamp shine.
    auto shineAt = [&](float d) {
        float shine = smoothstep(outer, reach + 10.0f, d);
        return d < reach * 0.85f ? shine * 0.35f : shine;
    };
    for (const Crawler& crawler : world.crawlers) {
        const float d = distance(crawler.pos, lamp);
        if (d > outer || !onView(crawler.pos, 10.0f) ||
            eyesShut(crawler.id, steps)) {
            continue;
        }
        const bool elder = crawler.kind == CreatureKind::ElderCrawler;
        const float rad = elder ? flow.tuning().elderSize
                                : flow.tuning().paleSize;
        const Vec2 look = normalized(world.caver.pos - crawler.pos);
        eyes(crawler.pos + look * (rad * 0.5f), look, rad * 0.35f,
             shineAt(d), 0xff5a48u, 1.0f);
    }
    const float tellSteps =
        std::max(1.0f, flow.tuning().tellSeconds *
                           static_cast<float>(kStepsPerSecond));
    for (const Bat& bat : world.bats) {
        const Body* body = bodyOf(batBodies_, bat.id);
        const float stride = body ? body->stride : 0.0f;
        const Vec2 head = bat.move == BatMove::Tell
                              ? tellMiddle(bat)
                              : bat.pos - Vec2{0.0f, batHeight(bat, stride)};
        const Vec2 look = normalized(world.caver.pos - bat.pos);
        if (bat.move == BatMove::Tell) {
            // Its eyes flare red, and a white ring two pixels wide closes
            // in on it, blinking, as its swoop comes.
            const signs::Tell tell =
                signs::tellOf(static_cast<float>(bat.left) / tellSteps);
            const SDL_FColor ring = hex(tell.ring, tell.shine);
            brush_.ring(toScreen(head), tell.across, ring);
            brush_.ring(toScreen(head), tell.across - 2.0f, ring);
            eyes(head + look * 2.0f, look, 1.2f, 1.0f, tell.eyes, 2.0f);
            brush_.glow(toScreen(head), 7.0f, hex(tell.eyes, 0.5f));
            continue;
        }
        const float d = distance(bat.pos, lamp);
        if (d > outer || !onView(bat.pos, 10.0f) ||
            eyesShut(bat.id, steps)) {
            continue;
        }
        eyes(head + look * 2.0f, look, 1.0f, shineAt(d), 0xffb050u, 1.0f);
    }
    for (const LostCaver& lost : world.chamber.lostCavers) {
        const Vec2 brass = brassOf(lost);
        if (lost.oilTaken || distance(brass, lamp) > outer) {
            continue;
        }
        const float wave = std::sin(1.9f * time_ + brass.x);
        const float flash = std::pow(std::max(wave, 0.0f), 8.0f);
        const Vec2 s = toScreen(brass);
        brush_.glow(s, 5.0f, hex(0xffe8a0u, 0.4f + 0.4f * flash));
        brush_.pixel(s, hex(0xfff4d0u, 0.7f + 0.3f * flash));
        if (flash > 0.3f) {
            const SDL_FColor ray = hex(0xffe8a0u, flash * 0.6f);
            brush_.line(s - Vec2{4.0f, 0.0f}, s + Vec2{4.0f, 0.0f}, 1.0f,
                        ray);
            brush_.line(s - Vec2{0.0f, 4.0f}, s + Vec2{0.0f, 4.0f}, 1.0f,
                        ray);
        }
    }
}

// Draws the pick's faint arc around the caver while the run is played: an
// edge at the pick's reach over each stretch a swing will sweep, and the
// stretches' sides, turning quickly toward the way the next swing goes,
// so that the arc says which way the caver faces and where the pick hits.
void Look::drawArc(const Flow& flow) {
    const Phase phase = flow.run().phase();
    if (phase != Phase::Lighting && phase != Phase::Playing) {
        arcAim_.reset();
        return;
    }
    PickArc arc = pickArc(flow.run().world(), flow.tuning());
    arc.aim = arcAim_.follow(arc.aim, frameSeconds_);
    const signs::Spans spans = signs::spansOf(arc);
    const Vec2 caver = toScreen(arc.at);
    const SDL_FColor edge = hex(0xffe8c0u, kArcEdge);
    const SDL_FColor side = hex(0xffe8c0u, kArcSide);
    for (int32_t i = 0; i < spans.count; ++i) {
        const signs::Span& span = spans.spans[static_cast<size_t>(i)];
        const float wide = span.to - span.from;
        const int32_t pieces =
            std::max(4, static_cast<int32_t>(std::ceil(wide / kArcPiece)));
        Vec2 last = caver + fromAngle(span.from) * arc.reach;
        for (int32_t k = 1; k <= pieces; ++k) {
            const float share =
                static_cast<float>(k) / static_cast<float>(pieces);
            const Vec2 next =
                caver + fromAngle(span.from + wide * share) * arc.reach;
            brush_.line(last, next, 1.0f, edge);
            last = next;
        }
        if (spans.closed) {
            continue;
        }
        for (float way : {span.from, span.to}) {
            const Vec2 d = fromAngle(way);
            brush_.line(caver + d * (arc.reach * kArcInner),
                        caver + d * arc.reach, 1.0f, side);
        }
    }
}

// Draws the bright sweep of the pick through the air, brightest at its
// leading edge, where the pick is now, and fading quickly once it's done.
void Look::drawSweeps(Vec2 caver) {
    for (const Sweep& sweep : sweeps_) {
        if (sweep.age > kSweepSeconds + kTrailSeconds) {
            continue;
        }
        const float t = clampf(sweep.age / kSweepSeconds, 0.0f, 1.0f);
        const float eased = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        const float fade =
            sweep.age < kSweepSeconds
                ? 1.0f
                : 1.0f - (sweep.age - kSweepSeconds) / kTrailSeconds;
        const float start = sweep.angle - sweep.way * sweep.arc * 0.5f;
        const float swept = sweep.way * sweep.arc * eased;
        const int32_t steps =
            std::max(6, static_cast<int32_t>(std::fabs(swept) / 0.12f));
        const float inner = sweep.reach * 0.45f;
        const float outer = sweep.reach;
        for (int32_t i = 0; i < steps; ++i) {
            const float k0 = static_cast<float>(i) /
                             static_cast<float>(steps);
            const float k1 = static_cast<float>(i + 1) /
                             static_cast<float>(steps);
            const Vec2 d0 = fromAngle(start + swept * k0);
            const Vec2 d1 = fromAngle(start + swept * k1);
            const SDL_FColor o0 = hex(0xffe8c0u, 0.5f * k0 * k0 * fade);
            const SDL_FColor o1 = hex(0xffe8c0u, 0.5f * k1 * k1 * fade);
            const SDL_FColor i0 = scaled(o0, 0.2f);
            const SDL_FColor i1 = scaled(o1, 0.2f);
            brush_.tri(caver + d0 * inner, caver + d0 * outer,
                       caver + d1 * outer, i0, o0, o1);
            brush_.tri(caver + d0 * inner, caver + d1 * outer,
                       caver + d1 * inner, i0, o1, i1);
        }
        const Vec2 tip = fromAngle(start + swept);
        brush_.line(caver + tip * inner, caver + tip * outer, 1.0f,
                    hex(0xfff4e0u, 0.8f * fade));
    }
}
