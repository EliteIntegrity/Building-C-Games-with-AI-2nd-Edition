// Not built. A rules file with each kind of fault the check of borders and
// habits looks for in the rules, which tests/borders/expected.txt lists.
#include "rules/run.h"
#include "rules/systems.h"
#include "base/vec2.h"
#include "flow/flow.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <random>
#include <unordered_map>
#include <chrono>
#include "helper.h"

// Comments and quoted text may name std::sin and rng.unit() * rng.unit().
const char* kText = "std::cos(1.0f) and rng.unit() * rng.unit()";

// Calls three functions that differ between builds, and makes more than
// one draw in a statement three times over. Base's own lerpf is no fault.
float faults(Rng& rng, Rng* other, float x) {
    float a = std::sin(x) + expf(x) + std::sqrt(x) + std::floor(x);
    a += std::lerp(a, x, 0.5f) + lerpf(a, x, 0.5f);
    float b = rng.unit();
    float c = rng.unit();
    Vec2 d{rng.range(0.0f, 1.0f), rng.range(0.0f, 1.0f)};
    float e = static_cast<float>(other->next() + other->between(1, 6));
    for (int i = 0; i < 3; ++i) {
        b += rng.chance(0.5f) ? c : rng.unit() * rng.unit();
    }
    return a + b + c + d.x + e;
}
