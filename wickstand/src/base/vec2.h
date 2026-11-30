// A 2D vector and what's done with them: positions, speeds and directions.
#pragma once

#include <cmath>

#include "base/steady.h"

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

// Says whether two vectors are exactly the same.
inline bool operator==(Vec2 a, Vec2 b) { return a.x == b.x && a.y == b.y; }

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

// Blends from one vector to another as t goes from 0 to 1.
inline Vec2 lerpv(Vec2 a, Vec2 b, float t) { return a + (b - a) * t; }

// Returns the unit vector that points at an angle, in radians.
inline Vec2 fromAngle(float angle) { return {cosine(angle), sine(angle)}; }

// Returns the angle a vector points at, in radians, from -pi to pi.
inline float angleOf(Vec2 a) { return arctangent(a.y, a.x); }
