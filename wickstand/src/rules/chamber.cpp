// The chamber: how a run lays it out afresh from its seed, how far its wall
// stands along a way, and its rock as the systems meet it.
#include "rules/chamber.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

#include "base/angles.h"
#include "base/rng.h"
#include "base/steady.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// How many ways round the wall is held at for each radian of a turn.
constexpr double kWaysPerRadian = kWallWays / (2.0 * std::numbers::pi);

// How many times a body is pushed out of the rock at most, should pushing
// it out of one stalagmite or the wall carry it into another. A chamber
// laid out from the design's numbers leaves too much room between them for
// that, so the first push is all it ever takes there.
constexpr int32_t kPushes = 3;

// One wave of the many the wall wanders in and out by.
struct Wave {
    float height = 0.0f;  // how far it rises and falls
    float start = 0.0f;   // the angle it starts at
};

// Lays out the wall: a circle of chamberRadius that wanders in and out by
// wallWaves waves, the first going round twice and each later one once
// more, each from its own angle and by its own height. Each wave turns on
// by the same angle from one way to the next, so its rise and fall at each
// way follows from the way before by that turn, which costs far less than
// working out a sine for every way.
Wall layWall(const Tuning& tuning, Rng& layout) {
    std::vector<Wave> waves;
    for (int32_t wave = 0; wave < tuning.wallWaves; ++wave) {
        Wave next;
        next.height =
            layout.range(tuning.wallWaveLowest, tuning.wallWaveHighest);
        next.height /= 1.0f + tuning.wallWaveFade * static_cast<float>(wave);
        next.start = layout.range(0.0f, kTau);
        waves.push_back(next);
    }
    Wall wall;
    wall.reach.fill(tuning.chamberRadius);
    for (size_t wave = 0; wave < waves.size(); ++wave) {
        const Wave& one = waves[wave];
        float turns = static_cast<float>(wave + 2);
        float turn = turns * kTau / static_cast<float>(kWallWays);
        const double turnCos = cosine(turn);
        const double turnSin = sine(turn);
        // The wave's sine and cosine at the way along x, turned on as the
        // ways go round.
        double rise = sine(one.start);
        double across = cosine(one.start);
        for (float& reach : wall.reach) {
            reach += one.height * static_cast<float>(rise);
            double turned = rise * turnCos + across * turnSin;
            across = across * turnCos - rise * turnSin;
            rise = turned;
        }
    }
    return wall;
}

// Returns how far a body of a size at a point is clear of a wall, measured
// along the way out from the chamber's middle: below 0 if it's inside it.
float clearOfWall(const Wall& wall, Vec2 pos, float size) {
    return wallReach(wall, angleOf(pos)) - length(pos) - size;
}

// Says whether a body of a size at a point is at least a gap clear of the
// edge of every stalagmite in a list.
bool clearOfStalagmites(const std::vector<Stalagmite>& stalagmites, Vec2 pos,
                        float size, float gap) {
    const Stalagmite* stalagmite = stalagmites.data();
    for (size_t i = 0; i < stalagmites.size(); ++i) {
        float apart = stalagmite[i].size + size + gap;
        float dx = stalagmite[i].pos.x - pos.x;
        float dy = stalagmite[i].pos.y - pos.y;
        if (apart > 0.0f && dx * dx + dy * dy < apart * apart) {
            return false;
        }
    }
    return true;
}

// Lays out the stalagmites: up to stalagmiteCount of them, each drawn at a
// spot evenly over the circle of chamberRadius, and drawn again if it would
// stand too near the middle, the wall or another, for layoutTries draws in
// all. They're kept from left to right.
std::vector<Stalagmite> layStalagmites(const Tuning& tuning, const Wall& wall,
                                       Rng& layout) {
    std::vector<Stalagmite> stalagmites;
    const auto wanted =
        static_cast<size_t>(std::max(0, tuning.stalagmiteCount));
    for (int32_t tries = 0;
         tries < tuning.layoutTries && stalagmites.size() < wanted; ++tries) {
        Stalagmite next;
        bool big = layout.chance(tuning.bigStalagmiteShare);
        if (big) {
            next.size = layout.range(tuning.bigStalagmiteSmallest,
                                     tuning.stalagmiteLargest);
        } else {
            next.size = layout.range(tuning.stalagmiteSmallest,
                                     tuning.smallStalagmiteLargest);
        }
        Vec2 way = layout.direction();
        float out = std::sqrt(layout.unit()) * tuning.chamberRadius;
        next.pos = way * out;
        // Each is measured from its edge.
        if (length(next.pos) - next.size >= tuning.middleClear &&
            clearOfStalagmites(stalagmites, next.pos, next.size,
                               tuning.stalagmiteGap) &&
            clearOfWall(wall, next.pos, next.size) >= tuning.wallGap) {
            stalagmites.push_back(next);
        }
    }
    std::sort(stalagmites.begin(), stalagmites.end(), comesBefore);
    return stalagmites;
}

// Lays out lostCaverCount lost cavers, their oil untaken: each drawn at a
// spot from lostNearest to lostFarthest from the middle, any way round, and
// drawn again if it would lie too near a stalagmite, the wall or another,
// for layoutTries draws each.
std::vector<LostCaver> layLostCavers(const Tuning& tuning,
                                     const Chamber& chamber, Rng& layout) {
    std::vector<LostCaver> lostCavers;
    for (int32_t place = 0; place < tuning.lostCaverCount; ++place) {
        for (int32_t tries = 0; tries < tuning.layoutTries; ++tries) {
            float angle = layout.range(0.0f, kTau);
            float out = layout.range(tuning.lostNearest, tuning.lostFarthest);
            LostCaver next;
            next.pos = fromAngle(angle) * out;
            // Says whether the new one would lie too near another.
            auto nearOther = [&next, &tuning](const LostCaver& other) {
                return distance(next.pos, other.pos) < tuning.lostApart;
            };
            if (wallReach(chamber.wall, angle) - out >= tuning.lostRoom &&
                clearOfStalagmites(chamber.stalagmites, next.pos, 0.0f,
                                   tuning.lostRoom) &&
                std::none_of(lostCavers.begin(), lostCavers.end(),
                             nearOther)) {
                lostCavers.push_back(next);
                break;
            }
        }
    }
    return lostCavers;
}

} // namespace

// Returns how far a wall stands from the chamber's middle along a way,
// blending evenly between the two ways it's held at on either side.
float wallReach(const Wall& wall, float angle) {
    const double turn = kWallWays;
    double ways = std::fmod(static_cast<double>(angle) * kWaysPerRadian, turn);
    if (ways < 0.0) {
        ways += turn;
    }
    // An angle a hair below 0 comes round to a whole turn, which is the way
    // along x again, and an angle that isn't a number is taken as that way.
    if (!(ways >= 0.0 && ways < turn)) {
        ways = 0.0;
    }
    double whole = std::floor(ways);
    auto way = static_cast<size_t>(whole);
    size_t next = (way + 1) % static_cast<size_t>(kWallWays);
    double from = wall.reach[way];
    double to = wall.reach[next];
    return static_cast<float>(from + (to - from) * (ways - whole));
}

// Lays out a chamber afresh from the layout stream: the wall, then the
// stalagmites, then the lost cavers.
Chamber layChamber(const Tuning& tuning, Rng& layout) {
    Chamber chamber;
    chamber.wall = layWall(tuning, layout);
    chamber.stalagmites = layStalagmites(tuning, chamber.wall, layout);
    chamber.lostCavers = layLostCavers(tuning, chamber, layout);
    return chamber;
}

// Says whether one stalagmite comes before another from left to right.
bool comesBefore(const Stalagmite& a, const Stalagmite& b) {
    if (a.pos.x != b.pos.x) {
        return a.pos.x < b.pos.x;
    }
    if (a.pos.y != b.pos.y) {
        return a.pos.y < b.pos.y;
    }
    return a.size < b.size;
}

// Says whether a body stands inside a stalagmite or the wall.
bool Rock::holds(Vec2 pos, float size) const {
    read();
    for (const Stalagmite& stalagmite : across(pos.x, largest_ + size)) {
        float edge = stalagmite.size + size;
        if (distanceSq(pos, stalagmite.pos) < edge * edge) {
            return true;
        }
    }
    return length(pos) > wallReach(chamber_->wall, angleOf(pos)) - size;
}

// Pushes a body out of the stalagmites it's inside, then back inside the
// wall, and again if that carried it into rock, a few times at most.
Vec2 Rock::pushOut(Vec2 pos, float size) const {
    read();
    for (int32_t push = 0; push < kPushes; ++push) {
        bool pushed = false;
        for (const Stalagmite& stalagmite : across(pos.x, largest_ + size)) {
            float edge = stalagmite.size + size;
            if (distanceSq(pos, stalagmite.pos) < edge * edge) {
                pos = stalagmite.pos + wayFrom(stalagmite.pos, pos) * edge;
                pushed = true;
            }
        }
        Vec2 inside = insideWall(pos, size);
        if (!(inside == pos)) {
            pos = inside;
            pushed = true;
        }
        if (!pushed) {
            break;
        }
    }
    return pos;
}

// Pushes a body back inside the wall, straight toward the chamber's
// middle, if it's inside the wall.
Vec2 Rock::insideWall(Vec2 pos, float size) const {
    float out = length(pos);
    float limit = wallReach(chamber_->wall, angleOf(pos)) - size;
    if (out <= limit || out <= 0.0f) {
        return pos;
    }
    return pos * (std::max(limit, 0.0f) / out);
}

// Returns the stalagmites that may lie within a distance across of a
// point: those that do, from left to right, if the chamber keeps them in
// that order, or else all of them.
std::span<const Stalagmite> Rock::across(float x, float within) const {
    read();
    const Stalagmite* stalagmites = chamber_->stalagmites.data();
    const size_t count = chamber_->stalagmites.size();
    if (!inOrder_) {
        return {stalagmites, count};
    }
    const float left = x - within;
    const float right = x + within;
    // The first that doesn't stand left of the stretch, found by halving.
    size_t from = 0;
    size_t to = count;
    while (from < to) {
        size_t middle = from + (to - from) / 2;
        if (stalagmites[middle].pos.x < left) {
            from = middle + 1;
        } else {
            to = middle;
        }
    }
    // Then those that follow it, up to the first right of the stretch.
    to = from;
    while (to < count && stalagmites[to].pos.x <= right) {
        ++to;
    }
    return {stalagmites + from, to - from};
}

// Returns the size of the largest stalagmite, or 0 if there are none.
float Rock::largest() const {
    read();
    return largest_;
}

// Reads the chamber's stalagmites the first time the rock is asked
// anything: their largest size, and whether they're kept from left to
// right.
void Rock::read() const {
    if (read_) {
        return;
    }
    const Stalagmite* stalagmites = chamber_->stalagmites.data();
    const size_t count = chamber_->stalagmites.size();
    float largest = 0.0f;
    bool inOrder = true;
    for (size_t i = 0; i < count; ++i) {
        const Stalagmite& stalagmite = stalagmites[i];
        largest = stalagmite.size > largest ? stalagmite.size : largest;
        inOrder = inOrder &&
                  (i == 0 || stalagmites[i - 1].pos.x <= stalagmite.pos.x);
    }
    largest_ = largest;
    inOrder_ = inOrder;
    read_ = true;
}
