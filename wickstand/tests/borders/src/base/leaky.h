// Not built. A base header that reaches into the rules, which base may not
// use, and makes two draws and an inexact call of its own.
#pragma once

#include <cmath>

#include "base/rng.h"
#include "rules/run.h"

// Makes two draws in one statement.
inline float twoDraws(Rng& rng) { return rng.unit() - rng.unit(); }

// Raises 2 to a power, in a way that can differ between builds.
inline float power(float x) { return ::powf(2.0f, x); }
