// The look: the lit cave, drawn from the art's pictures. This file makes
// the view and the light, starts the effects of each frame's events, and
// draws each frame in its order: the world, the light multiplied over it,
// what glows added on top, then the HUD, cards and screens, and last the
// view scaled up to the window. The world, the creatures, the light, the
// effects, the screens, the pause screen and the dev screen are in files of
// their own.
#include "look/look.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "base/angles.h"
#include "base/easing.h"
#include "base/noise.h"
#include "flow/layout.h"
#include "flow/shown.h"
#include "look/fit.h"
#include "look/words.h"

using namespace paint;

namespace {

// The most real time a frame moves the effects on by, in seconds, so that
// a stall doesn't skip them.
constexpr float kLongestFrame = 0.25f;

// How far the view shakes with each hit of the pick, more for each
// creature hit; when the caver is hurt; at each ring; and when it falls.
constexpr float kHitShake = 1.5f;
constexpr float kHitShakeEach = 0.4f;
constexpr float kHurtShake = 4.5f;
constexpr float kRingShake = 3.0f;
constexpr float kFallShake = 6.0f;

// The shakes jolt the view no more than flow/shown.h says, by which the
// bot is held to what every jolt still shows.
static_assert(kHitShake + kHitShakeEach * 5.0f <= kMostJolt &&
              kHurtShake <= kMostJolt && kRingShake <= kMostJolt &&
              kFallShake <= kMostJolt);

// The colors of a crawler's ichor and a bat's.
constexpr uint32_t kCrawlerIchor = 0xd8d0a0u;
constexpr uint32_t kBatIchor = 0x6a2c34u;

} // namespace

// Makes what drawing needs, with the window's renderer.
Look::Look(SDL_Renderer* renderer)
    : brush_(renderer), renderer_(renderer), effects_(0x100cu) {
    view_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                              SDL_TEXTUREACCESS_TARGET, kViewWidth,
                              kViewHeight);
    light_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                               SDL_TEXTUREACCESS_TARGET, kViewWidth / 2,
                               kViewHeight / 2);
    if (!view_ || !light_) {
        SDL_Log("Couldn't make the view: %s", SDL_GetError());
        return;
    }
    // Each of the view's pixels stays a crisp square as it's scaled up,
    // and the light is smoothed as it's spread over the view.
    SDL_SetTextureScaleMode(view_, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(view_, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(light_, SDL_SCALEMODE_LINEAR);
    SDL_SetTextureBlendMode(light_, SDL_BLENDMODE_MOD);
    lastDrawn_ = SDL_GetTicksNS();
}

// Frees what drawing made.
Look::~Look() {
    for (SDL_Texture* texture : {view_, light_}) {
        if (texture) {
            SDL_DestroyTexture(texture);
        }
    }
}

// Says whether everything drawing needs was made.
bool Look::ready() const { return view_ && light_ && brush_.ready(); }

// Says whether a point in the chamber is in the view, give or take.
bool Look::onView(Vec2 at, float margin) const {
    const Vec2 s = toScreen(at);
    return s.x > -margin && s.y > -margin &&
           s.x < static_cast<float>(kViewWidth) + margin &&
           s.y < static_cast<float>(kViewHeight) + margin;
}

// Returns where the light's middle is: the lamp on the helmet, or where
// the helmet rolled, a step away, after a fall, as flow/shown.h has it.
Vec2 Look::lampAt(const Flow& flow) const { return lampOf(flow.run()); }

// Returns how far the light reaches as it's drawn: the rules' reach, with
// a flicker that grows as the oil runs low, by flow/shown.h's share.
float Look::drawnReach(const Flow& flow) const {
    const World& world = flow.run().world();
    const float wobble = wander(time_ * 7.0f, 11u) * 0.6f +
                         wander(time_ * 19.0f, 23u) * 0.4f;
    return world.lamp.reach * (1.0f + wobble * flickerShare(world));
}

// Starts afresh for a new run, and lays out its floor's dressing.
void Look::startRun(const Flow& flow) {
    seed_ = flow.run().record().seed;
    started_ = true;
    sweeps_.clear();
    crawlerBodies_.clear();
    batBodies_.clear();
    particles_.clear();
    marks_.clear();
    flashes_.clear();
    banner_.reset();
    shake_ = 0.0f;
    hurt_ = 0.0f;
    shownHealth_ = flow.run().world().caver.health;
    arcAim_.reset();
    effects_.reseed(seed_, 7u);

    // The floor's dressing, from the run's seed, on the chamber's floor
    // and clear of its stalagmites, with rubble heaped at the wall's foot.
    const World& world = flow.run().world();
    Rng lay(seed_, 11u);
    dressing_.clear();
    // Says whether a point is on the floor, clear of the rock by a gap.
    auto clear = [&world](Vec2 at, float gap) {
        if (length(at) > wallReach(world.chamber.wall, angleOf(at)) - gap) {
            return false;
        }
        for (const Stalagmite& stalagmite : world.chamber.stalagmites) {
            if (distance(at, stalagmite.pos) < stalagmite.size + gap) {
                return false;
            }
        }
        return true;
    };
    for (int32_t i = 0; i < 1800; ++i) {
        const float spread = std::sqrt(lay.unit()) * 1150.0f;
        const Vec2 at = lay.direction() * spread;
        const float roll = lay.unit();
        const float angle = lay.range(0.0f, kTau);
        const uint32_t seed = lay.next();
        if (!clear(at, 3.0f)) {
            continue;
        }
        Dress kind = Dress::Bones;
        if (roll < 0.38f) {
            kind = Dress::Pebbles;
        } else if (roll < 0.60f) {
            kind = Dress::Crack;
        } else if (roll < 0.78f) {
            kind = Dress::Rubble;
        } else if (roll < 0.89f) {
            kind = Dress::Puddle;
        } else if (roll < 0.975f) {
            kind = Dress::Fungus;
        }
        dressing_.push_back(Dressing{kind, at, angle, seed});
    }
    for (int32_t i = 0; i < 300; ++i) {
        const float angle = lay.range(0.0f, kTau);
        const float in = lay.range(3.0f, 16.0f);
        const uint32_t seed = lay.next();
        const float wall = wallReach(world.chamber.wall, angle);
        dressing_.push_back(
            Dressing{Dress::Rubble, fromAngle(angle) * (wall - in), angle,
                     seed});
    }
    std::sort(dressing_.begin(), dressing_.end(),
              [](const Dressing& a, const Dressing& b) {
                  return a.pos.x < b.pos.x;
              });
}

// Starts the effects of what happened over the last frame.
void Look::react(const Flow& flow) {
    const World& world = flow.run().world();
    const auto lastRing =
        static_cast<int32_t>(flow.tuning().ringSeconds.size());
    for (const Event& event : flow.events()) {
        const bool bat = event.creature == CreatureKind::DripBat;
        const uint32_t ichor = bat ? kBatIchor : kCrawlerIchor;
        switch (event.kind) {
        case EventKind::Swing:
            sweeps_.push_back(
                Sweep{event.angle, event.arc, event.reach, sweepWay_, 0.0f});
            sweepWay_ = -sweepWay_;
            if (event.count > 0) {
                shake_ = std::max(
                    shake_, kHitShake + kHitShakeEach *
                                            static_cast<float>(
                                                std::min(event.count, 5)));
            }
            break;
        case EventKind::CreatureHurt: {
            const Vec2 way = normalized(event.at - world.caver.pos);
            std::vector<Body>& bodies = bat ? batBodies_ : crawlerBodies_;
            for (Body& body : bodies) {
                if (body.id == event.id) {
                    if (event.by == HurtBy::HotWick) {
                        body.burning = 0.25f;
                    } else {
                        body.flash = 0.12f;
                    }
                }
            }
            if (event.by == HurtBy::HotWick) {
                if (effects_.chance(0.1f)) {
                    Particle ember;
                    ember.kind = Bit::Ember;
                    ember.pos = event.at + effects_.direction() * 2.0f;
                    ember.vel = effects_.direction() * 6.0f;
                    ember.rise = effects_.range(12.0f, 24.0f);
                    ember.life = effects_.range(0.4f, 0.8f);
                    ember.color = 0xff8a30u;
                    particles_.push_back(ember);
                }
                break;
            }
            for (int32_t i = 0; i < 3; ++i) {
                addIchor(event.at, way, ichor, 60.0f);
            }
            flashes_.push_back(
                Flash{event.at - way * 4.0f, 18.0f, 0.0f, 0.12f, 0xffe0b0u});
            break;
        }
        case EventKind::CreatureKilled: {
            const bool elder = event.creature == CreatureKind::ElderCrawler;
            for (int32_t i = 0; i < (elder ? 16 : 8); ++i) {
                addIchor(event.at, effects_.direction(), ichor, 45.0f);
            }
            Mark stain;
            stain.kind = MarkKind::Stain;
            stain.pos = event.at;
            stain.life = 25.0f;
            stain.size = elder ? 10.0f : 6.0f;
            stain.color = ichor;
            stain.seed = effects_.next();
            marks_.push_back(stain);
            break;
        }
        case EventKind::CaverHurt:
            shake_ = std::max(shake_, kHurtShake);
            hurt_ = 1.0f;
            break;
        case EventKind::Ring:
            shake_ = std::max(shake_, kRingShake);
            banner_ = Banner{event.count == lastRing ? kLastRing : kRing};
            break;
        case EventKind::Fall:
            shake_ = kFallShake;
            break;
        case EventKind::Win:
            banner_ = Banner{kWinBanner};
            break;
        case EventKind::OilTaken:
            banner_ = Banner{kOilTaken};
            flashes_.push_back(
                Flash{event.at, 40.0f, 0.0f, 0.6f, 0xffd890u});
            break;
        case EventKind::BatPair:
            if (event.count == 1) {
                banner_ = Banner{kFirstPair};
            }
            break;
        case EventKind::LevelUp:
            flashes_.push_back(
                Flash{world.caver.pos, 60.0f, 0.0f, 0.5f, 0xffd890u});
            break;
        default:
            break;
        }
    }
    // The note at the foot answers M, on any screen.
    for (Moment moment : flow.moments()) {
        if (moment == Moment::SoundOff) {
            note_ = Banner{kSoundOff};
        } else if (moment == Moment::SoundOn) {
            note_ = Banner{kSoundOn};
        }
    }
}

// Draws a whole frame of the flow into the window, ready to be shown.
void Look::draw(const Flow& flow) {
    const uint64_t now = SDL_GetTicksNS();
    const float frame = std::clamp(
        static_cast<float>(now - lastDrawn_) / 1e9f, 0.0f, kLongestFrame);
    lastDrawn_ = now;
    time_ += frame;
    if (!started_ || flow.run().record().seed != seed_) {
        startRun(flow);
    }
    const World& world = flow.run().world();
    react(flow);
    // The effects wait while the run is held, as the run does, but the
    // note at the foot answers a key, so it keeps to real time.
    const bool held = flow.choosing() || flow.devUp() || flow.paused();
    frameSeconds_ = held ? 0.0f : frame;
    advance(world, frameSeconds_);
    cardsUp_ = flow.choosing() ? cardsUp_ + frame : 0.0f;
    endUp_ = static_cast<float>(flow.resultsFor()) / 1e9f;
    wordsUp_ = static_cast<float>(flow.wordsFor()) / 1e9f;
    if (note_) {
        note_->shown += frame;
    }

    // The view follows the caver in whole pixels, so nothing shimmers,
    // and shakes a little now and then. As the results come, it drifts
    // up, so that the caver lies below them, after a fall or a win.
    const Vec2 jolt{wander(time_ * 40.0f, 3u), wander(time_ * 40.0f, 5u)};
    cam_ = viewCorner(world.caver.pos);
    cam_ += Vec2{std::round(jolt.x * shake_), std::round(jolt.y * shake_)};
    cam_.y -= endDrift();

    // The world, then the light multiplied over it, then what glows.
    SDL_SetRenderTarget(renderer_, view_);
    SDL_SetRenderScale(renderer_, 1.0f, 1.0f);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer_);
    drawFloor();
    drawWall(world);
    drawDressing(world);
    drawRemains(world);
    drawMarks();
    brush_.flush(SDL_BLENDMODE_BLEND);
    drawShadows(flow);
    brush_.flushGlows(SDL_BLENDMODE_BLEND);
    drawStalagmites(world);
    drawCrawlers(flow);
    drawCaver(flow);
    drawParticles();
    drawBats(flow);
    drawMotes(world);
    brush_.flush(SDL_BLENDMODE_BLEND);
    drawLight(flow);
    drawGlowing(flow);

    // Then what's drawn over the run.
    drawEdges(flow);
    const Phase phase = flow.run().phase();
    if (phase == Phase::Title) {
        drawTitle(flow);
    } else if (!flow.resultsUp()) {
        drawHud(flow);
    }
    // A banner still showing when the results come, such as the win's,
    // gives way to them rather than crossing their lines.
    if (!flow.resultsUp()) {
        drawBanner();
    }
    drawEnd(flow);
    // The pause screen takes the cards' place while it's up, and they
    // come back as they were when the run goes on.
    if (flow.paused()) {
        brush_.flush(SDL_BLENDMODE_BLEND);
        drawPause(flow);
    } else if (flow.choosing()) {
        brush_.flush(SDL_BLENDMODE_BLEND);
        drawCards(flow);
    }
    drawNote();
    brush_.flush(SDL_BLENDMODE_BLEND);
    if (flow.devUp()) {
        drawDev(flow);
        brush_.flush(SDL_BLENDMODE_BLEND);
    }

    // The view, scaled up to the window in whole steps, between black bars.
    SDL_SetRenderTarget(renderer_, nullptr);
    int width = 0;
    int height = 0;
    SDL_GetCurrentRenderOutputSize(renderer_, &width, &height);
    const ViewFit fit = fitView(width, height);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer_);
    const SDL_FRect where{fit.x, fit.y, fit.width, fit.height};
    SDL_RenderTexture(renderer_, view_, nullptr, &where);
}
