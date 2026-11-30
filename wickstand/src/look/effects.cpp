// The look's effects, which exist only on screen: ichor, dust and embers
// flying about, footprints and stains fading on the floor, flashes, the
// shake, the red at the edges, the health that trails behind the bar, and
// the dust that hangs in the lamplight. And what the look remembers of
// each creature by its id: the body trailing behind a crawler, how far it
// has gone, and its flash when it's hit.
#include "look/look.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "base/easing.h"
#include "base/noise.h"

using namespace paint;

namespace {

// The most bits and marks kept at once, the oldest let go first.
constexpr size_t kMostParticles = 600;
constexpr size_t kMostMarks = 400;

// How far apart a crawler's links are, as a share of its size.
constexpr float kLinkGap = 0.9f;

// How far the caver walks between footprints, in pixels.
constexpr float kStride = 7.0f;

// How quickly the pale trail behind the health bar catches up, the shake
// dies away and the red at the edges fades, a second.
constexpr float kTrailCatch = 3.0f;
constexpr float kShakeFadeRate = 9.0f;
constexpr float kHurtFadeRate = 2.2f;

// Moves a vector of things on, keeping only those a test says still last.
template <typename Thing, typename Lasts>
void keepLasting(std::vector<Thing>& things, size_t most, Lasts lasts) {
    std::erase_if(things, [&](Thing& thing) { return !lasts(thing); });
    if (things.size() > most) {
        things.erase(things.begin(),
                     things.begin() +
                         static_cast<std::ptrdiff_t>(things.size() - most));
    }
}

// Moves v into the span that starts at least and is size long, as if the
// span wrapped round on itself.
float wrapInto(float v, float least, float size) {
    const float t = std::fmod(v - least, size);
    return least + (t < 0.0f ? t + size : t);
}

} // namespace

// Adds a drop of ichor flying from a point.
void Look::addIchor(Vec2 at, Vec2 way, uint32_t color, float speed) {
    Particle drop;
    drop.kind = Bit::Ichor;
    drop.pos = at;
    const Vec2 scatter = effects_.direction() * 0.6f;
    const float fling = effects_.range(0.5f, 1.3f);
    drop.vel = normalized(way + scatter) * (speed * fling);
    drop.height = 3.0f;
    drop.rise = effects_.range(30.0f, 70.0f);
    drop.life = 2.0f;
    drop.size = effects_.chance(0.3f) ? 2.0f : 1.0f;
    drop.color = color;
    particles_.push_back(drop);
}

// Adds a puff of dust.
void Look::addDust(Vec2 at, float size) {
    Particle puff;
    puff.kind = Bit::Dust;
    puff.pos = at;
    const float speed = effects_.range(3.0f, 10.0f);
    puff.vel = effects_.direction() * speed;
    puff.life = effects_.range(0.5f, 0.9f);
    puff.size = size;
    puff.color = 0x8a7c6cu;
    particles_.push_back(puff);
}

// Returns what's remembered of a creature, or nullptr.
const Look::Body* Look::bodyOf(const std::vector<Body>& bodies,
                               int32_t id) const {
    const auto at = std::lower_bound(
        bodies.begin(), bodies.end(), id,
        [](const Body& body, int32_t want) { return body.id < want; });
    return at != bodies.end() && at->id == id ? &*at : nullptr;
}

// Moves what's remembered of each creature on, by its id, both lists kept
// in the order of the ids, as the world's are: a crawler's links follow
// its head, and each body's stride grows by how far it went.
void Look::followBodies(const World& world, float dt) {
    // Matches a list of bodies to a list of creatures, adding a body for a
    // new one, and moving each on.
    auto follow = [&](std::vector<Body>& bodies, const auto& creatures,
                      float gap) {
        std::vector<Body> kept;
        kept.reserve(creatures.size());
        size_t at = 0;
        for (const auto& creature : creatures) {
            while (at < bodies.size() && bodies[at].id < creature.id) {
                ++at;
            }
            Body body;
            if (at < bodies.size() && bodies[at].id == creature.id) {
                body = bodies[at];
            } else {
                body.id = creature.id;
                for (Vec2& link : body.links) {
                    link = creature.pos;
                }
            }
            body.stride += length(creature.vel) * dt;
            body.flash = std::max(0.0f, body.flash - dt);
            body.burning = std::max(0.0f, body.burning - dt);
            Vec2 ahead = creature.pos;
            for (Vec2& link : body.links) {
                const Vec2 back = link - ahead;
                const float run = length(back);
                if (run > gap) {
                    link = ahead + back * (gap / run);
                }
                ahead = link;
            }
            kept.push_back(body);
        }
        bodies.swap(kept);
    };
    follow(crawlerBodies_, world.crawlers, 5.0f * kLinkGap);
    follow(batBodies_, world.bats, 4.0f);
}

// Moves the effects on by a number of seconds.
void Look::advance(const World& world, float dt) {
    followBodies(world, dt);
    if (banner_) {
        banner_->shown += dt;
    }
    for (Sweep& sweep : sweeps_) {
        sweep.age += dt;
    }
    std::erase_if(sweeps_, [](const Sweep& sweep) {
        return sweep.age > 0.3f;
    });

    // Bits fly, fall and settle: ichor leaves a fleck where it lands, dust
    // spreads and slows, and embers rise.
    std::vector<Mark> landed;
    for (Particle& bit : particles_) {
        bit.age += dt;
        bit.pos += bit.vel * dt;
        if (bit.kind == Bit::Ichor) {
            bit.rise -= 320.0f * dt;
            bit.height += bit.rise * dt;
            if (bit.height <= 0.0f) {
                Mark fleck;
                fleck.kind = MarkKind::Stain;
                fleck.pos = bit.pos;
                fleck.life = 12.0f;
                fleck.size = 0.6f;
                fleck.color = bit.color;
                landed.push_back(fleck);
                bit.age = bit.life;
            }
        } else if (bit.kind == Bit::Dust) {
            bit.vel *= std::exp(-3.0f * dt);
            bit.size += dt * 4.0f;
        } else {
            bit.height += bit.rise * dt;
            bit.vel *= std::exp(-3.0f * dt);
        }
    }
    keepLasting(particles_, kMostParticles,
                [](const Particle& bit) { return bit.age < bit.life; });
    marks_.insert(marks_.end(), landed.begin(), landed.end());
    for (Mark& mark : marks_) {
        mark.age += dt;
    }
    keepLasting(marks_, kMostMarks,
                [](const Mark& mark) { return mark.age < mark.life; });
    for (Flash& flash : flashes_) {
        flash.age += dt;
    }
    std::erase_if(flashes_,
                  [](const Flash& flash) { return flash.age >= flash.life; });

    // The caver leaves footprints as it walks, now and then a puff of dust.
    const Caver& caver = world.caver;
    const float moved = length(caver.vel) * dt;
    stepIn_ -= moved;
    if (stepIn_ <= 0.0f && moved > 0.0f && caver.health > 0.0f) {
        stepIn_ += kStride;
        foot_ = -foot_;
        const Vec2 side = perp(fromAngle(caver.facing)) * (2.2f * foot_);
        Mark print;
        print.kind = MarkKind::Foot;
        print.pos = caver.pos + side;
        print.life = 14.0f;
        marks_.push_back(print);
        if (foot_ > 0.0f && effects_.chance(0.5f)) {
            addDust(caver.pos + side, 2.0f);
        }
    }

    shake_ *= std::exp(-kShakeFadeRate * dt);
    hurt_ = std::max(0.0f, hurt_ - dt * kHurtFadeRate);
    shownHealth_ = caver.health > shownHealth_
                       ? caver.health
                       : shownHealth_ + (caver.health - shownHealth_) *
                                            std::min(1.0f, kTrailCatch * dt);
}

// Draws the bits flying about that don't glow: ichor and dust.
void Look::drawParticles() {
    for (const Particle& bit : particles_) {
        if (!onView(bit.pos, 10.0f) || bit.kind == Bit::Ember) {
            continue;
        }
        const Vec2 at = toScreen(bit.pos) - Vec2{0.0f, bit.height};
        const float t = bit.age / bit.life;
        if (bit.kind == Bit::Ichor) {
            brush_.disc(at, bit.size, hex(bit.color));
        } else {
            brush_.disc(at, bit.size, hex(bit.color, 0.35f * (1.0f - t)));
        }
    }
}

// Draws footprints, and the stains that soak away where creatures died.
void Look::drawMarks() {
    for (const Mark& mark : marks_) {
        if (!onView(mark.pos, 16.0f)) {
            continue;
        }
        const float t = mark.age / mark.life;
        const Vec2 at = toScreen(mark.pos);
        if (mark.kind == MarkKind::Foot) {
            brush_.disc(at, 2.0f, hex(0x120e0cu, 0.5f * (1.0f - t)));
            continue;
        }
        // A dark, wet patch, flecked with the ichor.
        const float fade = 1.0f - t * t;
        const SDL_FColor wet = hex(0x140e0cu, 0.3f * fade);
        const SDL_FColor fleck = hex(mark.color, 0.45f * fade);
        if (mark.size < 2.0f) {
            brush_.pixel(at, fleck);
            continue;
        }
        Rng pick(mark.seed);
        brush_.disc(at, mark.size * 1.3f, wet);
        for (int32_t i = 0; i < 5; ++i) {
            const Vec2 way = pick.direction();
            const float out = pick.range(0.3f, 1.3f);
            const Vec2 off = way * (mark.size * out);
            brush_.disc(at + off, pick.range(2.0f, mark.size), wet);
            brush_.pixel(at + off * 1.2f, fleck);
        }
    }
}

// Draws the dust that hangs in the lamplight, drifting, each mote fixed to
// the floor and wrapping round a span about the caver.
void Look::drawMotes(const World& world) {
    constexpr float kSpan = 360.0f;
    const Vec2 caver = world.caver.pos;
    for (uint32_t i = 0; i < 44; ++i) {
        const float drift = hashUnit(i, 3u, 99u) * 6.0f - 3.0f;
        const float sink = hashUnit(i, 4u, 99u) * 4.0f - 2.0f;
        const float x = hashUnit(i, 1u, 99u) * kSpan + time_ * drift;
        const float y = hashUnit(i, 2u, 99u) * kSpan + time_ * sink;
        const Vec2 at{wrapInto(x, caver.x - kSpan * 0.5f, kSpan),
                      wrapInto(y, caver.y - kSpan * 0.5f, kSpan)};
        const float shine =
            0.3f + 0.25f * std::sin(time_ * 1.7f + static_cast<float>(i));
        brush_.pixel(toScreen(at), hex(0xe8dcc8u, shine));
    }
}
