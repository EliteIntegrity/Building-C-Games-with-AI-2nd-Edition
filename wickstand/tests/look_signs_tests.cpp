// Tests of the signs the look shows so that the run reads at a glance, as
// plain numbers, since the drawing itself is left to people: a bat's tell,
// with red eyes and a white ring that blinks as it closes; the stretches of
// the pick's arc, wider with Wide Swing and doubled behind by Backswing,
// and the way it's drawn aimed as it turns; and each Pale Crawler's own
// tint.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "base/angles.h"
#include "look/signs.h"

namespace {

// Returns how much of a whole turn the stretches of an arc take up.
float turnOf(const signs::Spans& spans) {
    float taken = 0.0f;
    for (int32_t i = 0; i < spans.count; ++i) {
        const signs::Span& span = spans.spans[static_cast<size_t>(i)];
        taken += span.to - span.from;
    }
    return taken / kTau;
}

// Returns an arc aimed one way, as wide as a number of degrees, with a
// backswing or not.
PickArc arcOf(float aim, float degrees, bool backswing) {
    PickArc arc;
    arc.aim = aim;
    arc.reach = 32.0f;
    arc.arc = std::min(kTau, radians(degrees));
    arc.backswing = backswing;
    return arc;
}

} // namespace

TEST_CASE("A bat's tell shows red eyes and a white ring, which closes "
          "evenly from 48 pixels across to 12 as the swoop comes") {
    const signs::Tell begun = signs::tellOf(1.0f);
    CHECK(begun.ring == 0xffffffu);
    // Red, as no other eyes are: far more red than green or blue.
    const uint32_t eyes = begun.eyes;
    CHECK((eyes >> 16 & 255u) == 255u);
    CHECK((eyes >> 8 & 255u) < 64u);
    CHECK((eyes & 255u) < 64u);
    CHECK(begun.across == 48.0f);
    CHECK(signs::tellOf(0.5f).across == 30.0f);
    CHECK(signs::tellOf(0.0f).across == 12.0f);
    // Nothing outside the tell draws it wider or narrower.
    CHECK(signs::tellOf(2.0f).across == 48.0f);
    CHECK(signs::tellOf(-1.0f).across == 12.0f);
}

TEST_CASE("A bat's tell's ring blinks on four times, on as it begins, and "
          "never goes out between") {
    int32_t blinks = 0;
    bool was = false;
    for (int32_t i = 0; i <= 1000; ++i) {
        const float left = 1.0f - static_cast<float>(i) / 1000.0f;
        const float shine = signs::tellOf(left).shine;
        CHECK(shine >= signs::kTellDim);
        const bool on = shine == 1.0f;
        blinks += on && !was ? 1 : 0;
        was = on;
    }
    // Four in the tell, and the moment of the swoop.
    CHECK(blinks == 5);
    CHECK(signs::tellOf(1.0f).shine == 1.0f);
    CHECK(signs::tellOf(0.8f).shine == signs::kTellDim);
}

TEST_CASE("The pick's arc is one stretch around its aim, as wide as the "
          "swing sweeps") {
    const signs::Spans spans = signs::spansOf(arcOf(1.0f, 120.0f, false));
    REQUIRE(spans.count == 1);
    CHECK(spans.spans[0].from == doctest::Approx(1.0f - radians(60.0f)));
    CHECK(spans.spans[0].to == doctest::Approx(1.0f + radians(60.0f)));
    // Each level of Wide Swing widens it, to a whole turn at the second.
    CHECK(turnOf(signs::spansOf(arcOf(0.0f, 240.0f, false))) ==
          doctest::Approx(240.0f / 360.0f));
    const signs::Spans round = signs::spansOf(arcOf(0.0f, 360.0f, false));
    CHECK(round.count == 1);
    CHECK(turnOf(round) == doctest::Approx(1.0f));
}

TEST_CASE("Backswing doubles the pick's arc behind, two thirds of a "
          "circle at first, and round once the two meet") {
    const signs::Spans both = signs::spansOf(arcOf(0.5f, 120.0f, true));
    REQUIRE(both.count == 2);
    CHECK(turnOf(both) == doctest::Approx(240.0f / 360.0f));
    const float behind =
        (both.spans[1].from + both.spans[1].to) / 2.0f;
    CHECK(std::fabs(angleDiff(behind, 0.5f + kPi)) < 1e-4f);
    // A degree short of half a turn wide, the two don't yet meet.
    CHECK(signs::spansOf(arcOf(0.0f, 179.0f, true)).count == 2);
    // With a level of Wide Swing, 240 degrees each, the stretches meet,
    // and it's one whole turn.
    const signs::Spans met = signs::spansOf(arcOf(0.0f, 240.0f, true));
    CHECK(met.count == 1);
    CHECK(turnOf(met) == doctest::Approx(1.0f));
}

TEST_CASE("Each Pale Crawler keeps its own tint, a little lighter or "
          "darker and warmer or cooler than the next") {
    CHECK(signs::paleTint(7) == signs::paleTint(7));
    float lightest = 0.0f;
    float darkest = 2.0f;
    float warmest = -1.0f;
    float coolest = 1.0f;
    int32_t differ = 0;
    for (int32_t id = 1; id <= 200; ++id) {
        const auto tint = signs::paleTint(id);
        for (float share : tint) {
            CHECK(share >= 1.0f - signs::kTintLight - signs::kTintWarm);
            CHECK(share <= 1.0f + signs::kTintLight + signs::kTintWarm);
        }
        lightest = std::max(lightest, tint[1]);
        darkest = std::min(darkest, tint[1]);
        warmest = std::max(warmest, tint[0] - tint[2]);
        coolest = std::min(coolest, tint[0] - tint[2]);
        differ += tint != signs::paleTint(id + 1) ? 1 : 0;
    }
    CHECK(differ == 200);
    // The swarm spans most of the tints there are, both ways.
    CHECK(lightest - darkest > signs::kTintLight * 1.6f);
    CHECK(warmest - coolest > signs::kTintWarm * 2.0f * 1.6f);
}

TEST_CASE("A whole turn of the pick's arc is drawn closed, with no sides, "
          "whichever way it's aimed, though its ends round apart") {
    // At an aim of 0.92, the ends of a whole turn are a hair less than a
    // turn apart, as floats round them, so the width can't say it's whole.
    const signs::Spans round = signs::spansOf(arcOf(0.92f, 360.0f, false));
    REQUIRE(round.count == 1);
    CHECK(round.spans[0].to - round.spans[0].from < kTau);
    CHECK(round.closed);
    for (float aim : {0.0f, 0.92f, -2.5f, 3.1f}) {
        CAPTURE(aim);
        CHECK(signs::spansOf(arcOf(aim, 360.0f, false)).closed);
        CHECK(signs::spansOf(arcOf(aim, 216.0f, true)).closed);
        CHECK_FALSE(signs::spansOf(arcOf(aim, 168.0f, true)).closed);
        CHECK_FALSE(signs::spansOf(arcOf(aim, 120.0f, false)).closed);
    }
}

TEST_CASE("The arc's aim turns quickly toward each new aim, and once reset, "
          "as a new run starts, takes the next aim at once") {
    signs::ArcAim aim;
    CHECK(aim.follow(1.0f, 0.0f) == 1.0f);
    // A twentieth of a second turns it most of the way, but not all.
    const float turned = aim.follow(2.0f, signs::kArcTurn);
    CHECK(turned > 1.6f);
    CHECK(turned < 2.0f);
    // A run started again, from the pause screen, goes straight into
    // lighting its lamp, and its arc starts at its own aim, not turning
    // from the last run's.
    aim.reset();
    CHECK(aim.follow(-1.5f, 1.0f / 60.0f) == -1.5f);
}
