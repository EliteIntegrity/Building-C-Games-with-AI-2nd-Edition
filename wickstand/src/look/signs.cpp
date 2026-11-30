// The signs the look shows so that the run reads at a glance: a bat's tell,
// the pick's arc and each Pale Crawler's tint, worked out as plain numbers.
#include "look/signs.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "base/angles.h"

namespace signs {

namespace {

// The tell's colors: a white ring, and eyes flaring red.
constexpr uint32_t kTellRing = 0xffffffu;
constexpr uint32_t kTellEyes = 0xff2a1cu;

// Returns a number from 0 to 1 that an id always gives, and that the ids
// beside it don't, by a few rounds of mixing its bits.
float shareOf(uint32_t bits) {
    bits ^= bits >> 16;
    bits *= 0x7feb352du;
    bits ^= bits >> 15;
    bits *= 0x846ca68bu;
    bits ^= bits >> 16;
    return static_cast<float>(bits & 0xffffu) / 65535.0f;
}

} // namespace

// Returns a bat's tell as it's drawn, by how much of it is left.
Tell tellOf(float left) {
    left = std::clamp(left, 0.0f, 1.0f);
    Tell tell;
    tell.across = tellAcross(left);
    // The tell, from its start, in halves of a blink: on in the even ones.
    const auto half = static_cast<int32_t>(
        (1.0f - left) * static_cast<float>(2 * kTellBlinks));
    tell.shine = half % 2 == 0 ? 1.0f : kTellDim;
    tell.ring = kTellRing;
    tell.eyes = kTellEyes;
    return tell;
}

// Returns the stretches of the pick's arc to draw.
Spans spansOf(const PickArc& arc) {
    Spans spans;
    const float half = std::min(arc.arc, kTau) / 2.0f;
    if (arc.arc >= kTau || (arc.backswing && half >= kPi / 2.0f)) {
        spans.count = 1;
        spans.spans[0] = {arc.aim - kPi, arc.aim + kPi};
        spans.closed = true;
        return spans;
    }
    spans.count = 1;
    spans.spans[0] = {arc.aim - half, arc.aim + half};
    if (arc.backswing) {
        spans.count = 2;
        spans.spans[1] = {arc.aim + kPi - half, arc.aim + kPi + half};
    }
    return spans;
}

// Returns the way to draw the arc aimed, turning toward an aim.
float ArcAim::follow(float aim, float seconds) {
    if (up_) {
        const float turn = 1.0f - std::exp(-seconds / kArcTurn);
        aim_ += angleDiff(aim_, aim) * turn;
    } else {
        aim_ = aim;
        up_ = true;
    }
    return aim_;
}

// Returns the share of red, green and blue a Pale Crawler is drawn with.
std::array<float, 3> paleTint(int32_t id) {
    const auto bits = static_cast<uint32_t>(id);
    const float light = (shareOf(bits) * 2.0f - 1.0f) * kTintLight;
    const float warm =
        (shareOf(bits ^ 0x9e3779b9u) * 2.0f - 1.0f) * kTintWarm;
    return {1.0f + light + warm, 1.0f + light, 1.0f + light - warm};
}

} // namespace signs
