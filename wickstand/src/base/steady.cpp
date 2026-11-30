// Sine, cosine, arctangent and exponential from plain arithmetic and square
// roots alone, which IEEE 754 defines exactly, so every build gets the same
// bits. Each works in doubles, then rounds once to a float at the end.
#include "base/steady.h"

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>

namespace {

// 2/pi, for finding the quarter turn nearest an angle.
constexpr double kTwoOverPi = 0x1.45f306dc9c883p-1;

// pi/2 in two parts: the first is short enough that it times any whole
// number up to 2^20 is exact, and the second is the rest of pi/2.
constexpr double kHalfPiHigh = 0x1.921fb544p+0;
constexpr double kHalfPiLow = 0x1.0b4611a626331p-34;

// pi, pi/2 and pi/4, as close as doubles can be.
constexpr double kPiD = 0x1.921fb54442d18p+1;
constexpr double kHalfPiD = 0x1.921fb54442d18p+0;
constexpr double kQuarterPiD = 0x1.921fb54442d18p-1;

// 1/ln 2, for finding the power of 2 nearest e^x.
constexpr double kOneOverLn2 = 0x1.71547652b82fep+0;

// ln 2 in two parts, in the same way as pi/2.
constexpr double kLn2High = 0x1.62e42feep-1;
constexpr double kLn2Low = 0x1.a39ef35793c76p-33;

// The smallest double that rounds to infinity as a float.
constexpr double kFloatOverflow = 0x1.ffffffp+127;

// Returns the sine of r, for r within a little over pi/4 either way, from
// its Taylor series to r^15.
double sineNear(double r) {
    double z = r * r;
    double p = -1.0 / 1307674368000.0;
    p = p * z + 1.0 / 6227020800.0;
    p = p * z - 1.0 / 39916800.0;
    p = p * z + 1.0 / 362880.0;
    p = p * z - 1.0 / 5040.0;
    p = p * z + 1.0 / 120.0;
    p = p * z - 1.0 / 6.0;
    return r + r * z * p;
}

// Returns the cosine of r, for r within a little over pi/4 either way,
// from its Taylor series to r^16.
double cosineNear(double r) {
    double z = r * r;
    double p = 1.0 / 20922789888000.0;
    p = p * z - 1.0 / 87178291200.0;
    p = p * z + 1.0 / 479001600.0;
    p = p * z - 1.0 / 3628800.0;
    p = p * z + 1.0 / 40320.0;
    p = p * z - 1.0 / 720.0;
    p = p * z + 1.0 / 24.0;
    p = p * z - 0.5;
    return 1.0 + z * p;
}

// Finds the quarter turn nearest an angle, numbered from 0 to 3, and sets
// rest to how far the angle is from it.
int nearestQuarter(float angle, double& rest) {
    double x = angle;
    double k = std::round(x * kTwoOverPi);
    rest = (x - k * kHalfPiHigh) - k * kHalfPiLow;
    double quarter = std::fmod(k, 4.0);
    if (quarter < 0.0) {
        quarter += 4.0;
    }
    return static_cast<int>(quarter);
}

// Returns the arctangent of t, for t from 0 to 1. It halves the angle
// twice, since tan(a/2) = tan(a) / (1 + sqrt(1 + tan(a)^2)), then sums the
// series u - u^3/3 + u^5/5 - ... to u^23, plenty for an angle up to pi/16.
double arctangentNear(double t) {
    double u = t / (1.0 + std::sqrt(1.0 + t * t));
    u = u / (1.0 + std::sqrt(1.0 + u * u));
    double z = u * u;
    double p = -1.0 / 23.0;
    p = p * z + 1.0 / 21.0;
    p = p * z - 1.0 / 19.0;
    p = p * z + 1.0 / 17.0;
    p = p * z - 1.0 / 15.0;
    p = p * z + 1.0 / 13.0;
    p = p * z - 1.0 / 11.0;
    p = p * z + 1.0 / 9.0;
    p = p * z - 1.0 / 7.0;
    p = p * z + 1.0 / 5.0;
    p = p * z - 1.0 / 3.0;
    return 4.0 * (u + u * z * p);
}

} // namespace

// Returns the sine of an angle in radians, the same on every build.
float sine(float angle) {
    if (!std::isfinite(angle)) {
        return angle - angle;
    }
    if (angle == 0.0f) {
        // A zero keeps its sign, as it does with std::sin.
        return angle;
    }
    double r = 0.0;
    switch (nearestQuarter(angle, r)) {
    case 0:
        return static_cast<float>(sineNear(r));
    case 1:
        return static_cast<float>(cosineNear(r));
    case 2:
        return static_cast<float>(-sineNear(r));
    default:
        return static_cast<float>(-cosineNear(r));
    }
}

// Returns the cosine of an angle in radians, the same on every build.
float cosine(float angle) {
    if (!std::isfinite(angle)) {
        return angle - angle;
    }
    double r = 0.0;
    switch (nearestQuarter(angle, r)) {
    case 0:
        return static_cast<float>(cosineNear(r));
    case 1:
        return static_cast<float>(-sineNear(r));
    case 2:
        return static_cast<float>(-cosineNear(r));
    default:
        return static_cast<float>(sineNear(r));
    }
}

// Returns the angle from the x axis to the point (x, y), from -pi to pi,
// the same on every build.
float arctangent(float y, float x) {
    if (std::isnan(x) || std::isnan(y)) {
        return x + y;
    }
    double ax = std::fabs(static_cast<double>(x));
    double ay = std::fabs(static_cast<double>(y));
    // First the angle for |x| and |y|, from 0 to pi/2.
    double angle = 0.0;
    if (ay == ax) {
        angle = ax == 0.0 ? 0.0 : kQuarterPiD;
    } else if (ay < ax) {
        angle = arctangentNear(ay / ax);
    } else {
        angle = kHalfPiD - arctangentNear(ax / ay);
    }
    // Then the signs choose the quarter it's in, zeros included, as they do
    // with std::atan2.
    if (std::signbit(x)) {
        angle = kPiD - angle;
    }
    if (std::signbit(y)) {
        angle = -angle;
    }
    return static_cast<float>(angle);
}

// Returns e to the power of x, the same on every build.
float exponential(float x) {
    if (std::isnan(x)) {
        return x;
    }
    if (x > 89.0f) {
        return std::numeric_limits<float>::infinity();
    }
    if (x < -104.0f) {
        return 0.0f;
    }
    // e^x is 2^k times e^r, with k the whole number nearest x / ln 2.
    double k = std::round(x * kOneOverLn2);
    double r = (x - k * kLn2High) - k * kLn2Low;
    // e^r from its Taylor series to r^13, since r is at most ln 2 / 2.
    double p = 1.0 / 6227020800.0;
    p = p * r + 1.0 / 479001600.0;
    p = p * r + 1.0 / 39916800.0;
    p = p * r + 1.0 / 3628800.0;
    p = p * r + 1.0 / 362880.0;
    p = p * r + 1.0 / 40320.0;
    p = p * r + 1.0 / 5040.0;
    p = p * r + 1.0 / 720.0;
    p = p * r + 1.0 / 120.0;
    p = p * r + 1.0 / 24.0;
    p = p * r + 1.0 / 6.0;
    p = p * r + 0.5;
    p = p * r + 1.0;
    p = p * r + 1.0;
    // 2^k, made exactly from its bits, since k is from -150 to 129.
    auto exponent = static_cast<uint64_t>(static_cast<int64_t>(k) + 1023);
    double result = p * std::bit_cast<double>(exponent << 52);
    if (result >= kFloatOverflow) {
        return std::numeric_limits<float>::infinity();
    }
    return static_cast<float>(result);
}
