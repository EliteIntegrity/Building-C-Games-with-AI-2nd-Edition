// Tests of base: its vectors, angles, easing, noise and random numbers, and
// its own sine, cosine, arctangent and exponential. Those four must stay
// close to <cmath>'s, and give the answers stored here bit for bit on every
// build. The answers were saved once from a Windows build, and the browser
// build must give the same ones. Change them only when a job changes base's
// math on purpose, and never to let a build that differs pass.
#include <doctest/doctest.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <span>
#include <string>
#include <vector>

#include "base/angles.h"
#include "base/easing.h"
#include "base/noise.h"
#include "base/rng.h"
#include "base/steady.h"
#include "base/vec2.h"

namespace {

// Returns a float's bits, so that two answers can be compared exactly.
uint32_t bitsOf(float f) { return std::bit_cast<uint32_t>(f); }

// Writes 32 bits in hex, the way the tables below hold them.
std::string hex(uint32_t bits) {
    char text[16];
    std::snprintf(text, sizeof text, "0x%08x", bits);
    return text;
}

// Writes 64 bits in hex, the way the sweeps' hashes below are held.
std::string hex(uint64_t bits) {
    char text[24];
    std::snprintf(text, sizeof text, "0x%016llx",
                  static_cast<unsigned long long>(bits));
    return text;
}

// Returns a float's place in the order of all floats, as a whole number.
int64_t orderOf(float f) {
    int32_t bits = std::bit_cast<int32_t>(f);
    return bits >= 0 ? int64_t{bits} : -int64_t{bits & 0x7fffffff};
}

// Returns how many floats apart two floats are: 0 for the same, 1 for
// neighbors, counting across zero.
int64_t floatsApart(float a, float b) {
    int64_t gap = orderOf(a) - orderOf(b);
    return gap < 0 ? -gap : gap;
}

// Checks a table of answers' bits against the stored table. When any
// differ, it says where, and shows the whole table as this build gives it.
void checkPinned(const std::string& name, const std::vector<uint32_t>& got,
                 std::span<const uint32_t> stored) {
    REQUIRE(got.size() == stored.size());
    std::string differ;
    std::string table;
    for (size_t i = 0; i < got.size(); ++i) {
        if (got[i] != stored[i]) {
            differ += " " + std::to_string(i);
        }
        table += (i % 6 == 0 ? "\n    " : " ") + hex(got[i]) + ",";
    }
    INFO(name << " differs at" << differ << ". This build gives {" << table
              << "\n}");
    CHECK(differ.empty());
}

// Builds a hash of answers' bits by the FNV-1a recipe, so that a sweep of
// thousands of answers can be stored as one number.
class AnswerHash {
public:
    // Adds an answer's bits to the hash.
    void add(float answer) {
        uint32_t bits = bitsOf(answer);
        for (int shift = 0; shift < 32; shift += 8) {
            hash_ ^= (bits >> shift) & 0xffu;
            hash_ *= 0x100000001b3ull;
        }
    }

    // Returns the hash of every answer added so far.
    uint64_t value() const { return hash_; }

private:
    uint64_t hash_ = 0xcbf29ce484222325ull;
};

// A point to take the arctangent of, given as std::atan2 takes it.
struct Point {
    float y;
    float x;
};

// The angles whose sines and cosines are stored: both zeros, small and
// large angles, and the floats nearest pi, pi/2 and pi/4.
constexpr float kAngles[] = {
    0.0f,   -0.0f,          0x1p-10f,       0.25f,          0.5f,
    0.75f,  1.0f,           1.5f,           2.0f,           2.5f,
    3.0f,   0x1.921fb6p+1f, 0x1.921fb6p+0f, 0x1.921fb6p-1f, -1.0f,
    -2.75f, 4.0f,           6.0f,           10.0f,          -33.5f,
    100.0f, 1000.5f,        -12345.25f,     100000.0f};

// The sines of kAngles, as a Windows build gave them.
constexpr uint32_t kSines[] = {
    0x00000000, 0x80000000, 0x3a7ffffd, 0x3e7d5777, 0x3ef57744, 0x3f2e7fe1,
    0x3f576aa4, 0x3f7f5bd5, 0x3f68c7b7, 0x3f193578, 0x3e1081c3, 0xb3bbbd2e,
    0x3f800000, 0x3f3504f3, 0xbf576aa4, 0xbec36912, 0xbf41bdcf, 0xbe8f0f8c,
    0xbf0b44f8, 0xbf5f0308, 0xbf01a12e, 0x3f7eca46, 0x3f6f7059, 0x3d126d55};

// The cosines of kAngles, as a Windows build gave them.
constexpr uint32_t kCosines[] = {
    0x3f800000, 0x3f800000, 0x3f7ffff8, 0x3f780aa5, 0x3f60a940, 0x3f3b4ff6,
    0x3f0a5140, 0x3d90deaa, 0xbed51133, 0xbf4d17bf, 0xbf7d7026, 0xbf800000,
    0xb33bbd2e, 0x3f3504f3, 0x3f0a5140, 0xbf6c9f15, 0xbf275530, 0x3f75cdb8,
    0xbf56cd64, 0xbefb68e7, 0x3f5cc0ee, 0x3dc6dffc, 0x3eb529ce, 0xbf7fd61c};

// The points whose arctangents are stored: each side of each axis, the
// diagonals, steep and shallow angles, and zeros with each sign.
constexpr Point kPoints[] = {
    {0.0f, 1.0f},    {1.0f, 1.0f},      {1.0f, 0.0f},     {1.0f, -1.0f},
    {0.0f, -1.0f},   {-1.0f, -1.0f},    {-1.0f, 0.0f},    {-1.0f, 1.0f},
    {0.5f, 2.0f},    {2.0f, 0.5f},      {3.0f, -0.25f},   {-7.5f, 4.0f},
    {0x1p-10f, 1.0f}, {1.0f, 0x1p-10f}, {100.0f, -0.5f},  {-0.125f, -64.0f},
    {0.0f, 0.0f},    {0.0f, -0.0f},     {-0.0f, 0.0f},    {-0.0f, -0.0f}};

// The arctangents of kPoints, as a Windows build gave them.
constexpr uint32_t kArctangents[] = {
    0x00000000, 0x3f490fdb, 0x3fc90fdb, 0x4016cbe4, 0x40490fdb, 0xc016cbe4,
    0xbfc90fdb, 0xbf490fdb, 0x3e7adbb0, 0x3fa9b465, 0x3fd3b43a, 0xbf8a58ef,
    0x3a7ffffb, 0x3fc8efdb, 0x3fc9b3b1, 0xc048efdb, 0x00000000, 0x40490fdb,
    0x80000000, 0xc0490fdb};

// The powers whose exponentials are stored: small, large, the edge of
// overflow, and answers too small for a float to hold in full.
constexpr float kPowers[] = {
    0.0f,  0x1p-10f, 0.25f, 0.5f,   1.0f,    2.0f,    10.0f,
    50.25f, 88.0f,   88.5f, 89.0f,  -0.5f,   -1.0f,   -10.0f,
    -50.25f, -87.5f, -100.0f, -103.5f, -104.5f};

// The exponentials of kPowers, as a Windows build gave them.
constexpr uint32_t kExponentials[] = {
    0x3f800000, 0x3f802004, 0x3fa45af2, 0x3fd3094c, 0x402df854, 0x40ec7326,
    0x46ac14ee, 0x63b47241, 0x7ef882b7, 0x7f4cdcc4, 0x7f800000, 0x3f1b4598,
    0x3ebc5ab2, 0x383e6bce, 0x1b35981d, 0x006cb2bc, 0x0000001b, 0x00000001,
    0x00000000};

// The hashes of sweeps of 10,000 answers each, as a Windows build gave
// them: sines, cosines, arctangents and exponentials.
constexpr uint64_t kSineSweep = 0xf7ebf472ba097838;
constexpr uint64_t kCosineSweep = 0x90c1e4a0e17e9cf9;
constexpr uint64_t kArctangentSweep = 0xb61be90790941eca;
constexpr uint64_t kExponentialSweep = 0xd3fbafce6092b509;

// Rng's draws from seed 7 and stream 3, as a Windows build gave them.
constexpr uint32_t kDraws[] = {
    0xdb7b2723, 0x3f3de007, 0xbf92b9b4, 0x00000003, 0x00000207, 0x00000001,
    0xbe43e41b, 0xbf7b45a8};

// The noise for a few inputs, as a Windows build gave it.
constexpr uint32_t kNoise[] = {
    0x00000000, 0x04569f7c, 0x6dab2cc6, 0x3f08c1d2, 0x3e83b9f8, 0x3f3a0dd8,
    0x3eae0fb4, 0xbf303799};

} // namespace

TEST_CASE("Base's sine and cosine give the stored answers, bit for bit") {
    std::vector<uint32_t> sines;
    std::vector<uint32_t> cosines;
    for (float angle : kAngles) {
        sines.push_back(bitsOf(sine(angle)));
        cosines.push_back(bitsOf(cosine(angle)));
    }
    checkPinned("kSines", sines, kSines);
    checkPinned("kCosines", cosines, kCosines);
}

TEST_CASE("Base's arctangent gives the stored answers, bit for bit") {
    std::vector<uint32_t> arctangents;
    for (Point point : kPoints) {
        arctangents.push_back(bitsOf(arctangent(point.y, point.x)));
    }
    checkPinned("kArctangents", arctangents, kArctangents);
}

TEST_CASE("Base's exponential gives the stored answers, bit for bit") {
    std::vector<uint32_t> exponentials;
    for (float power : kPowers) {
        exponentials.push_back(bitsOf(exponential(power)));
    }
    checkPinned("kExponentials", exponentials, kExponentials);
}

TEST_CASE("Sweeps of 10,000 of base's answers hash to the stored values") {
    Rng rng(2026, 11);
    AnswerHash sines;
    AnswerHash cosines;
    AnswerHash arctangents;
    AnswerHash exponentials;
    for (int i = 0; i < 10000; ++i) {
        float angle = rng.range(-100.0f, 100.0f);
        sines.add(sine(angle));
        cosines.add(cosine(angle));
        float y = rng.range(-50.0f, 50.0f);
        float x = rng.range(-50.0f, 50.0f);
        arctangents.add(arctangent(y, x));
        float power = rng.range(-104.0f, 89.0f);
        exponentials.add(exponential(power));
    }
    CHECK_MESSAGE(sines.value() == kSineSweep,
                  "This build gives " << hex(sines.value()));
    CHECK_MESSAGE(cosines.value() == kCosineSweep,
                  "This build gives " << hex(cosines.value()));
    CHECK_MESSAGE(arctangents.value() == kArctangentSweep,
                  "This build gives " << hex(arctangents.value()));
    CHECK_MESSAGE(exponentials.value() == kExponentialSweep,
                  "This build gives " << hex(exponentials.value()));
}

TEST_CASE("Base's sine and cosine stay within one float of <cmath>'s") {
    Rng rng(2026, 1);
    int64_t worst = 0;
    float worstAngle = 0.0f;
    for (int i = 0; i < 40000; ++i) {
        // Mostly angles within a few turns, and some much farther out.
        float reach = i % 8 == 0 ? 100000.0f : 20.0f;
        float angle = rng.range(-reach, reach);
        double exact = angle;
        int64_t apart = std::max(
            floatsApart(sine(angle), static_cast<float>(std::sin(exact))),
            floatsApart(cosine(angle), static_cast<float>(std::cos(exact))));
        if (apart > worst) {
            worst = apart;
            worstAngle = angle;
        }
    }
    INFO("The worst was " << worst << " apart, at " << worstAngle);
    CHECK(worst <= 1);
}

TEST_CASE("Base's arctangent stays within one float of <cmath>'s") {
    Rng rng(2026, 2);
    int64_t worst = 0;
    Point worstPoint{0.0f, 0.0f};
    for (int i = 0; i < 40000; ++i) {
        // Mostly points nearby, and some very near or very far.
        float reach = i % 3 == 0 ? (i % 2 == 0 ? 0.001f : 1e6f) : 100.0f;
        float y = rng.range(-reach, reach);
        float x = rng.range(-reach, reach);
        float exact = static_cast<float>(std::atan2(double{y}, double{x}));
        int64_t apart = floatsApart(arctangent(y, x), exact);
        if (apart > worst) {
            worst = apart;
            worstPoint = {y, x};
        }
    }
    INFO("The worst was " << worst << " apart, at y " << worstPoint.y
                          << " and x " << worstPoint.x);
    CHECK(worst <= 1);
}

TEST_CASE("Base's exponential stays within one float of <cmath>'s") {
    Rng rng(2026, 3);
    int64_t worst = 0;
    float worstPower = 0.0f;
    for (int i = 0; i < 40000; ++i) {
        float power = rng.range(-104.0f, 89.0f);
        float exact = static_cast<float>(std::exp(double{power}));
        int64_t apart = floatsApart(exponential(power), exact);
        if (apart > worst) {
            worst = apart;
            worstPower = power;
        }
    }
    INFO("The worst was " << worst << " apart, at " << worstPower);
    CHECK(worst <= 1);
}

TEST_CASE("Base's math gives exact answers where there are some") {
    CHECK(sine(0.0f) == 0.0f);
    CHECK(std::signbit(sine(-0.0f)));
    CHECK(cosine(0.0f) == 1.0f);
    CHECK(arctangent(1.0f, 1.0f) == kPi / 4.0f);
    CHECK(arctangent(1.0f, 0.0f) == kPi / 2.0f);
    CHECK(arctangent(0.0f, -1.0f) == kPi);
    CHECK(arctangent(-0.0f, -1.0f) == -kPi);
    CHECK(exponential(0.0f) == 1.0f);
    CHECK(std::isinf(exponential(89.0f)));
    CHECK(exponential(-105.0f) == 0.0f);
    float infinity = std::numeric_limits<float>::infinity();
    float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(std::isnan(sine(infinity)));
    CHECK(std::isnan(cosine(nan)));
    CHECK(std::isnan(arctangent(nan, 1.0f)));
    CHECK(std::isnan(exponential(nan)));
    CHECK(exponential(-infinity) == 0.0f);
}

TEST_CASE("Rng follows the PCG32 recipe, giving its reference's numbers") {
    // The first numbers that PCG32's reference implementation gives for
    // seed 42 and stream 54, in its demo program.
    Rng rng(42, 54);
    const uint32_t reference[] = {0xa15c02b7, 0x7b47f409, 0xba1d3330,
                                  0x83d2f293, 0xbfa4784b, 0xcbed606e};
    for (uint32_t number : reference) {
        CHECK(rng.next() == number);
    }
}

TEST_CASE("Rng's draws give the stored answers, bit for bit") {
    Rng rng(7, 3);
    std::vector<uint32_t> draws;
    draws.push_back(rng.next());
    draws.push_back(bitsOf(rng.unit()));
    draws.push_back(bitsOf(rng.range(-5.0f, 5.0f)));
    draws.push_back(static_cast<uint32_t>(rng.between(1, 6)));
    draws.push_back(static_cast<uint32_t>(rng.between(-1000, 1000)));
    draws.push_back(rng.chance(0.5f) ? 1u : 0u);
    Vec2 direction = rng.direction();
    draws.push_back(bitsOf(direction.x));
    draws.push_back(bitsOf(direction.y));
    checkPinned("kDraws", draws, kDraws);
}

TEST_CASE("Each stream of a seed is a sequence of its own") {
    Rng first(5, 1);
    Rng again(5, 1);
    Rng second(5, 2);
    Rng otherSeed(6, 1);
    int same = 0;
    for (int i = 0; i < 100; ++i) {
        uint32_t number = first.next();
        CHECK(number == again.next());
        same += number == second.next() ? 1 : 0;
        same += number == otherSeed.next() ? 1 : 0;
    }
    CHECK(same == 0);
}

TEST_CASE("Rng's draws stay within their ranges, and reach both ends") {
    Rng rng(99, 4);
    bool seen[7] = {};
    for (int i = 0; i < 6000; ++i) {
        int32_t roll = rng.between(1, 6);
        REQUIRE(roll >= 1);
        REQUIRE(roll <= 6);
        seen[roll] = true;
        float unit = rng.unit();
        REQUIRE(unit >= 0.0f);
        REQUIRE(unit < 1.0f);
        float ranged = rng.range(-3.0f, 5.0f);
        REQUIRE(ranged >= -3.0f);
        REQUIRE(ranged < 5.0f);
        REQUIRE(length(rng.direction()) == doctest::Approx(1.0f));
    }
    for (int face = 1; face <= 6; ++face) {
        CHECK(seen[face]);
    }
}

TEST_CASE("Noise gives the stored answers, bit for bit") {
    std::vector<uint32_t> noise{
        hash3(0u, 0u, 0u),
        hash3(1u, 2u, 3u),
        hash3(0xffffffffu, 7u, 99u),
        bitsOf(hashUnit(7u, 8u, 9u)),
        bitsOf(wander(0.0f, 1u)),
        bitsOf(wander(2.5f, 9u)),
        bitsOf(wander(-3.25f, 4u)),
        bitsOf(wander(1000.125f, 77u))};
    checkPinned("kNoise", noise, kNoise);
}

TEST_CASE("Noise wanders smoothly between -1 and 1") {
    float last = wander(0.0f, 3u);
    for (int i = 1; i <= 10000; ++i) {
        float now = wander(static_cast<float>(i) * 0.001f, 3u);
        REQUIRE(now >= -1.0f);
        REQUIRE(now <= 1.0f);
        REQUIRE(std::fabs(now - last) < 0.01f);
        last = now;
    }
}

TEST_CASE("Vectors add, scale, measure and turn as they should") {
    Vec2 a{3.0f, 4.0f};
    Vec2 b{-1.0f, 2.0f};
    CHECK(a + b == Vec2{2.0f, 6.0f});
    CHECK(a - b == Vec2{4.0f, 2.0f});
    CHECK(a * 2.0f == Vec2{6.0f, 8.0f});
    CHECK(-a == Vec2{-3.0f, -4.0f});
    CHECK(dot(a, b) == 5.0f);
    CHECK(length(a) == 5.0f);
    CHECK(distance(a, b) == doctest::Approx(std::sqrt(20.0f)));
    CHECK(normalized(a).x == doctest::Approx(0.6f));
    CHECK(normalized(a).y == doctest::Approx(0.8f));
    CHECK(normalized(Vec2{}) == Vec2{});
    CHECK(perp(Vec2{1.0f, 0.0f}) == Vec2{0.0f, 1.0f});
    CHECK(lerpv(a, b, 0.5f) == Vec2{1.0f, 3.0f});
    CHECK(fromAngle(0.0f) == Vec2{1.0f, 0.0f});
    CHECK(angleOf(Vec2{0.0f, 1.0f}) == kPi / 2.0f);
    Vec2 turned = fromAngle(radians(120.0f));
    CHECK(angleOf(turned) == doctest::Approx(radians(120.0f)));
}

TEST_CASE("The gap between two angles goes the short way round") {
    CHECK(radians(180.0f) == doctest::Approx(kPi));
    CHECK(angleDiff(0.0f, 1.0f) == doctest::Approx(1.0f));
    CHECK(angleDiff(1.0f, 0.0f) == doctest::Approx(-1.0f));
    CHECK(angleDiff(3.0f, -3.0f) == doctest::Approx(kTau - 6.0f));
    CHECK(angleDiff(0.1f, 6.2f) == doctest::Approx(6.1f - kTau));
}

TEST_CASE("Easing starts at 0, ends at 1, and overshoots only where meant") {
    CHECK(clampf(5.0f, 0.0f, 1.0f) == 1.0f);
    CHECK(clampf(-5.0f, 0.0f, 1.0f) == 0.0f);
    CHECK(lerpf(2.0f, 4.0f, 0.25f) == 2.5f);
    CHECK(smoothstep(0.0f, 1.0f, 0.0f) == 0.0f);
    CHECK(smoothstep(0.0f, 1.0f, 0.5f) == 0.5f);
    CHECK(smoothstep(0.0f, 1.0f, 2.0f) == 1.0f);
    CHECK(easeOutBack(0.0f) == doctest::Approx(0.0f));
    CHECK(easeOutBack(1.0f) == 1.0f);
    CHECK(easeOutBack(0.7f) > 1.0f);
    // Two steps of a decay make the same as one step twice as long.
    float twice = decay(4.0f, 0.25f) * decay(4.0f, 0.25f);
    CHECK(twice == doctest::Approx(decay(4.0f, 0.5f)));
    CHECK(decay(4.0f, 0.5f) + approach(4.0f, 0.5f) == doctest::Approx(1.0f));
}
