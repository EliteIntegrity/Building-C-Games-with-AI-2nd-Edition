// Sine, cosine, arctangent and exponential that give the same answers, to
// the last bit, on every build. The versions in <cmath> are only nearly
// exact, and two libraries can differ in the last bit, so the rules use
// these instead (see "The Same Run on Every Build" in docs/ARCHITECTURE.md).
#pragma once

#include "base/exact.h"

// Returns the sine of an angle in radians, the same on every build. It's
// as close as a float can be for angles within about a million radians.
float sine(float angle);

// Returns the cosine of an angle in radians, the same on every build. It's
// as close as a float can be for angles within about a million radians.
float cosine(float angle);

// Returns the angle from the x axis to the point (x, y), from -pi to pi,
// as std::atan2 does, the same on every build.
float arctangent(float y, float x);

// Returns e to the power of x, the same on every build.
float exponential(float x);
