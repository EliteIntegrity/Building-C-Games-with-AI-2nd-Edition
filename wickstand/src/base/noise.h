// Hashed noise: numbers that look random but come from what they're made
// from, so the same inputs always give the same noise.
#pragma once

#include <cmath>
#include <cstdint>

#include "base/exact.h"

// Mixes three numbers into one well-scrambled 32-bit number.
inline uint32_t hash3(uint32_t a, uint32_t b, uint32_t c) {
    uint32_t h = a * 0x8da6b343u ^ b * 0xd8163841u ^ c * 0xcb1ab31fu;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}

// Returns a number from 0 up to 1, made by hashing three numbers.
inline float hashUnit(uint32_t a, uint32_t b, uint32_t c) {
    return static_cast<float>(hash3(a, b, c) >> 8) * (1.0f / 16777216.0f);
}

// Returns smooth noise from -1 to 1 that wanders as t changes.
inline float wander(float t, uint32_t seed) {
    float whole = std::floor(t);
    auto i = static_cast<uint32_t>(static_cast<int32_t>(whole));
    float f = t - whole;
    float a = hashUnit(i, seed, 7u);
    float b = hashUnit(i + 1u, seed, 7u);
    float s = f * f * (3.0f - 2.0f * f);
    return (a + (b - a) * s) * 2.0f - 1.0f;
}
