// Angles: half and whole turns, degrees, and the gap between two angles.
#pragma once

#include <cmath>

#include "base/exact.h"

// Half a turn, in radians.
inline constexpr float kPi = 3.14159265358979f;

// A whole turn, in radians.
inline constexpr float kTau = 2.0f * kPi;

// Turns an angle in degrees, the way the design gives them, into radians.
constexpr float radians(float degrees) { return degrees * (kPi / 180.0f); }

// Returns how far angle b is round from angle a, from -pi to pi.
inline float angleDiff(float a, float b) {
    float d = std::fmod(b - a + kPi, kTau);
    if (d < 0.0f) {
        d += kTau;
    }
    return d - kPi;
}
