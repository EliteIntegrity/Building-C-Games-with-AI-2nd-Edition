// The pick's arc as the screen shows it: the faint wedge around the caver
// that says which way its next swing goes, how far it reaches and how wide
// it sweeps, which the look draws and the bot reads its reach from, so the
// two can never disagree.
#pragma once

#include "base/vec2.h"
#include "rules/tuning.h"
#include "rules/world.h"

// The pick's arc, as the screen shows it around the caver.
struct PickArc {
    Vec2 at;                 // the caver's middle, which the arc is around
    float aim = 0.0f;        // the way the next swing goes, in radians
    float reach = 0.0f;      // how far the pick reaches from the caver's
                             // middle, to a creature's edge
    float arc = 0.0f;        // how wide a swing sweeps, in radians, up to a
                             // full turn
    bool backswing = false;  // whether a swing behind follows each one
};

// Returns the pick's arc in a world. It's aimed as the pick aims, at the
// creature whose edge is nearest the caver's middle within reach, the
// lowest id first, or the way the caver faces when none is within reach.
// It reaches and sweeps as the upgrades taken make the pick, as the rules'
// own stats do, and a test holds it to them.
PickArc pickArc(const World& world, const Tuning& tuning);
