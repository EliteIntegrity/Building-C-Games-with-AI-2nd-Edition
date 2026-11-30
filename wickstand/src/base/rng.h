// Seeded random numbers, which come out the same for the same seed on
// every build.
#pragma once

#include <cstdint>

#include "base/angles.h"
#include "base/vec2.h"

// A small, quick maker of random numbers, using the PCG32 recipe, which
// repeats exactly for the same seed and stream. Each stream of a seed is a
// sequence of its own, so separate uses of one seed don't disturb each
// other.
class Rng {
public:
    // Starts a sequence from a seed, drawing from one of its streams.
    explicit Rng(uint64_t seed = 1, uint64_t stream = 0) {
        reseed(seed, stream);
    }

    // Starts the sequence again from a seed and a stream.
    void reseed(uint64_t seed, uint64_t stream = 0) {
        inc_ = (stream << 1u) | 1u;
        state_ = 0;
        next();
        state_ += seed;
        next();
    }

    // Returns the next random 32-bit number.
    uint32_t next() {
        uint64_t old = state_;
        state_ = old * 6364136223846793005ull + inc_;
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
    int32_t between(int32_t lo, int32_t hi) {
        auto span = static_cast<uint64_t>(int64_t{hi} - lo + 1);
        return static_cast<int32_t>(lo + static_cast<int64_t>(next() % span));
    }

    // Returns true with the given chance, from 0 to 1.
    bool chance(float p) { return unit() < p; }

    // Returns a random direction, as a unit vector.
    Vec2 direction() { return fromAngle(range(0.0f, kTau)); }

private:
    uint64_t state_ = 0;
    uint64_t inc_ = 1;
};
