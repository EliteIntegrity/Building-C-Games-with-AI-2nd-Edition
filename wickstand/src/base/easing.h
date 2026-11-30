// Limits, blends and easing: keeping a number between two others, blending
// from one to another, and curves that start or settle smoothly.
#pragma once

#include "base/steady.h"

// Keeps a number between two limits.
inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Blends from a to b as t goes from 0 to 1.
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// Eases from 0 to 1 as v moves from edge0 to edge1, starting and ending
// slowly.
inline float smoothstep(float edge0, float edge1, float v) {
    float t = clampf((v - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Eases from 0 to 1 as t does, overshooting a little before it settles.
inline float easeOutBack(float t) {
    t = clampf(t, 0.0f, 1.0f) - 1.0f;
    return 1.0f + t * t * (2.70158f * t + 1.70158f);
}

// Returns the share of a gap still left after dt seconds of shrinking at a
// rate, so shrinking by it each step comes out the same however long the
// steps are.
inline float decay(float rate, float dt) { return exponential(-rate * dt); }

// Returns the share of a gap to close in dt seconds at a rate, the other
// side of decay.
inline float approach(float rate, float dt) {
    return 1.0f - decay(rate, dt);
}
