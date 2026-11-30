// What the screen shows of a run, as plain arithmetic on the run and on how
// the view is drawn, which the look draws by and the bot sees by.
#include "flow/shown.h"

#include <algorithm>
#include <cmath>

#include "base/noise.h"
#include "flow/layout.h"

namespace {

// How often a creature's eyes blink at the least, how much longer it may
// wait, and how long a blink lasts, in steps: 2.5 seconds, up to 2 more,
// and 0.14 seconds.
constexpr int64_t kBlinkShortest = 300;
constexpr float kBlinkLonger = 240.0f;
constexpr int64_t kBlinkSteps = 17;

// How the lamp's flicker grows as the oil runs low: its share of the reach
// at first, and how much more by the end of the run's time.
constexpr float kFlickerFirst = 0.012f;
constexpr float kFlickerMore = 0.035f;

// Which way the helmet rolls from the fallen caver, beside the way it
// faced.
constexpr float kRolledTurn = 0.9f;

} // namespace

// Returns how much the lamp's flicker can take from its reach, or add.
float flickerShare(const World& world) {
    const float minutes = static_cast<float>(world.clock) /
                          static_cast<float>(kStepsPerSecond * 600);
    const float oilGone = std::clamp(minutes, 0.0f, 1.0f);
    return kFlickerFirst + kFlickerMore * oilGone;
}

// Returns where the light's middle is.
Vec2 lampOf(const Run& run) {
    const Caver& caver = run.world().caver;
    if (run.phase() == Phase::Falling || run.phase() == Phase::Over) {
        return caver.pos +
               fromAngle(caver.facing + kRolledTurn) * kHelmetRolled;
    }
    return caver.pos;
}

// Returns the chamber's place at the view's top left, before any shake.
Vec2 viewCorner(Vec2 caver) {
    return Vec2{std::floor(caver.x + 0.5f) - kViewWidth / 2.0f,
                std::floor(caver.y + 0.5f) - kViewHeight / 2.0f};
}

// Returns the view as the bot is held to it.
Drawn leastDrawn(const World& world, Vec2 lamp, int64_t steps) {
    Drawn drawn;
    drawn.corner = viewCorner(world.caver.pos);
    drawn.inset = kMostJolt;
    drawn.lamp = lamp;
    drawn.light = world.lamp.reach * (1.0f - flickerShare(world));
    drawn.steps = steps;
    return drawn;
}

// Says whether a place is on the view.
bool onTheView(const Drawn& drawn, Vec2 at) {
    const Vec2 s = at - drawn.corner;
    return s.x > drawn.inset && s.y > drawn.inset &&
           s.x < static_cast<float>(kViewWidth) - drawn.inset &&
           s.y < static_cast<float>(kViewHeight) - drawn.inset;
}

// Returns how far from the light's middle the eyes shine.
float eyesReach(float light) {
    return std::max(light, 1.0f) * kEyeShare + kEyeMore;
}

// Says whether a creature's eyes are shut in a blink at a step.
bool eyesShut(int32_t id, int64_t steps) {
    const auto own = static_cast<uint32_t>(id);
    const int64_t every =
        kBlinkShortest +
        static_cast<int64_t>(kBlinkLonger * hashUnit(own, 11u, 3u));
    const auto offset = static_cast<int64_t>(
        static_cast<float>(every) * hashUnit(own, 12u, 5u));
    return (std::max<int64_t>(steps, 0) + offset) % every < kBlinkSteps;
}

// Returns what shows of a creature at a place.
Glimpse glimpseOf(const Drawn& drawn, Vec2 at, int32_t id) {
    if (!onTheView(drawn, at)) {
        return Glimpse::None;
    }
    const float apart = distance(at, drawn.lamp);
    if (apart <= drawn.light) {
        return Glimpse::Seen;
    }
    if (apart > eyesReach(drawn.light)) {
        return Glimpse::None;
    }
    return eyesShut(id, drawn.steps) ? Glimpse::Shut : Glimpse::Seen;
}

// Returns how wide a tell's ring is across.
float tellAcross(float left) {
    left = std::clamp(left, 0.0f, 1.0f);
    return kTellNarrowest + (kTellWidest - kTellNarrowest) * left;
}

// Returns the middle of a hanging bat's eyes and ring.
Vec2 tellMiddle(const Bat& bat) {
    return bat.pos - Vec2{0.0f, kHangHeight};
}

// Says whether any of a tell's ring shows on the view.
bool ringShows(const Drawn& drawn, Vec2 middle, float across) {
    const Vec2 low = drawn.corner + Vec2{drawn.inset, drawn.inset};
    const Vec2 high =
        drawn.corner + Vec2{static_cast<float>(kViewWidth) - drawn.inset,
                            static_cast<float>(kViewHeight) - drawn.inset};
    const Vec2 nearest{std::clamp(middle.x, low.x, high.x),
                       std::clamp(middle.y, low.y, high.y)};
    const float half = across / 2.0f;
    return distanceSq(nearest, middle) <= half * half;
}
