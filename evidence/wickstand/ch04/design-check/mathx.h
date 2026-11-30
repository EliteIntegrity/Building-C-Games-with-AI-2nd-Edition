// Small maths helpers shared by the game, its drawing and its sound.
#pragma once

#include <cmath>
#include <cstdint>

// Half a turn, in radians.
inline constexpr float kPi = 3.14159265358979f;

// A 2D vector, used for positions, speeds and directions.
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

// Adds two vectors.
inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }

// Subtracts one vector from another.
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }

// Turns a vector round to point the opposite way.
inline Vec2 operator-(Vec2 a) { return {-a.x, -a.y}; }

// Scales a vector by a number.
inline Vec2 operator*(Vec2 a, float s) { return {a.x * s, a.y * s}; }

// Scales a vector by a number written in front of it.
inline Vec2 operator*(float s, Vec2 a) { return {a.x * s, a.y * s}; }

// Adds a vector to this one.
inline Vec2& operator+=(Vec2& a, Vec2 b) {
    a.x += b.x;
    a.y += b.y;
    return a;
}

// Subtracts a vector from this one.
inline Vec2& operator-=(Vec2& a, Vec2 b) {
    a.x -= b.x;
    a.y -= b.y;
    return a;
}

// Scales this vector by a number.
inline Vec2& operator*=(Vec2& a, float s) {
    a.x *= s;
    a.y *= s;
    return a;
}

// Returns the dot product of two vectors.
inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }

// Returns the squared length of a vector, which is quick to compare.
inline float lengthSq(Vec2 a) { return dot(a, a); }

// Returns the length of a vector.
inline float length(Vec2 a) { return std::sqrt(dot(a, a)); }

// Returns the distance between two points.
inline float distance(Vec2 a, Vec2 b) { return length(a - b); }

// Returns the squared distance between two points.
inline float distanceSq(Vec2 a, Vec2 b) { return lengthSq(a - b); }

// Returns a vector of length one pointing the same way, or zero for zero.
inline Vec2 normalized(Vec2 a) {
    float len = length(a);
    return len > 1e-6f ? a * (1.0f / len) : Vec2{};
}

// Returns the vector turned a quarter turn, so it points to one side.
inline Vec2 perp(Vec2 a) { return {-a.y, a.x}; }

// Returns the unit vector that points at an angle, in radians.
inline Vec2 fromAngle(float angle) {
    return {std::cos(angle), std::sin(angle)};
}

// Returns the angle a vector points at, in radians.
inline float angleOf(Vec2 a) { return std::atan2(a.y, a.x); }

// Returns how far angle b is round from angle a, from -pi to pi.
inline float angleDiff(float a, float b) {
    float d = std::fmod(b - a + kPi, 2.0f * kPi);
    if (d < 0.0f) {
        d += 2.0f * kPi;
    }
    return d - kPi;
}

// Keeps a number between two limits.
inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Blends from a to b as t goes from 0 to 1.
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// Blends from one vector to another as t goes from 0 to 1.
inline Vec2 lerpv(Vec2 a, Vec2 b, float t) { return a + (b - a) * t; }

// Eases from 0 to 1 as v moves from edge0 to edge1.
inline float smoothstep(float edge0, float edge1, float v) {
    float t = clampf((v - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Returns the share of the gap to close this frame, at a given rate.
inline float approach(float rate, float dt) {
    return 1.0f - std::exp(-rate * dt);
}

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

// A small, quick maker of random numbers, which repeats for the same seed.
class Rng {
public:
    // Starts the sequence from a seed.
    explicit Rng(uint64_t seed = 1) { reseed(seed); }

    // Starts the sequence again from a new seed.
    void reseed(uint64_t seed) {
        state = 0;
        next();
        state += seed;
        next();
    }

    // Returns the next random 32-bit number, using the PCG32 recipe.
    uint32_t next() {
        uint64_t old = state;
        state = old * 6364136223846793005ull + 1442695040888963407ull;
        auto mixed = static_cast<uint32_t>(((old >> 18u) ^ old) >> 27u);
        auto turn = static_cast<uint32_t>(old >> 59u);
        return (mixed >> turn) | (mixed << ((~turn + 1u) & 31u));
    }

    // Returns a random number from 0 up to, but not including, 1.
    float unit() {
        return static_cast<float>(next() >> 8) * (1.0f / 16777216.0f);
    }

    // Returns a random number from lo up to hi.
    float range(float lo, float hi) { return lo + (hi - lo) * unit(); }

    // Returns a random whole number from lo to hi, including both.
    int between(int lo, int hi) {
        auto span = static_cast<uint32_t>(hi - lo + 1);
        return lo + static_cast<int>(next() % span);
    }

    // Returns true with the given chance, from 0 to 1.
    bool chance(float p) { return unit() < p; }

    // Returns a random direction, as a unit vector.
    Vec2 direction() { return fromAngle(range(0.0f, 2.0f * kPi)); }

private:
    uint64_t state = 0;
};
