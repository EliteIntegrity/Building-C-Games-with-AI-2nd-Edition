// The loot, which so far is the sparks, the levels they buy and the lost
// cavers' oil: how a spark lies on the floor, flies to the caver and is
// gathered, how it goes out, how a full spark bar becomes a new level, and
// how the caver takes the oil of a lost caver's lamp.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "base/easing.h"
#include "base/vec2.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// Says whether a path from one point to another passes within a distance
// of a third point.
bool passesWithin(Vec2 from, Vec2 to, Vec2 point, float within) {
    Vec2 path = to - from;
    float pathSq = lengthSq(path);
    float along =
        pathSq > 0.0f ? clampf(dot(point - from, path) / pathSq, 0, 1) : 0;
    return distanceSq(from + path * along, point) <= within * within;
}

// Adds a gathered spark to the tally and reports it. Until the run is won,
// it fills the spark bar too, and each time the bar fills, a level begins
// and is owed, and the lamp flares.
void gather(World& world, const Tuning& tuning, int32_t worth, bool won,
            std::vector<Event>& events) {
    world.tally.sparks += worth;
    Event gathered;
    gathered.kind = EventKind::SparkGathered;
    gathered.at = world.caver.pos;
    gathered.count = worth;
    events.push_back(gathered);
    if (won) {
        return;
    }
    Level& level = world.level;
    level.sparks += worth;
    while (level.sparks >= level.needed) {
        level.sparks -= level.needed;
        ++level.number;
        ++level.owed;
        level.needed = sparksToNextLevel(level.number, tuning);
        world.lamp.flare = stepsIn(tuning.flareSeconds);
        Event up;
        up.kind = EventKind::LevelUp;
        up.at = world.caver.pos;
        up.count = level.number;
        events.push_back(up);
    }
}

} // namespace

// Returns how many sparks it takes to go from a level to the next, and
// never fewer than 1, so that a bar always takes something to fill.
int32_t sparksToNextLevel(int32_t level, const Tuning& tuning) {
    float past = static_cast<float>(level - 1);
    float sparks = tuning.levelSparks + tuning.levelSparksGrowth * past +
                   tuning.levelSparksCurve * past * past;
    return std::max(1, static_cast<int32_t>(std::floor(sparks)));
}

// Moves the sparks, gathers those that reach the caver, and puts out those
// left lying too long.
void moveSparks(World& world, const Tuning& tuning,
                std::vector<Event>& events) {
    const bool won = isWon(world, tuning);
    const Vec2 caver = world.caver.pos;
    const float range = statsFor(world, tuning).gatherRange;
    const float steer = approach(tuning.flySteer, kStepSeconds);
    const float rest = decay(tuning.flingFade, kStepSeconds);
    const int32_t lifetime = stepsIn(tuning.sparkSeconds);
    std::vector<Spark>& sparks = world.sparks;
    size_t kept = 0;
    for (size_t i = 0; i < sparks.size(); ++i) {
        Spark spark = sparks[i];
        ++spark.age;
        // Once within the gather range, or once the run is won, a spark
        // flies to the caver from then on.
        bool flies = spark.flying > 0 || won ||
                     distanceSq(spark.pos, caver) <= range * range;
        if (flies) {
            // Faster and faster, its course closing on the caver.
            ++spark.flying;
            float pace = tuning.flyStartSpeed +
                         tuning.flySpeedGain * secondsIn(spark.flying);
            Vec2 to = caver - spark.pos;
            Vec2 want = to * (pace / std::max(length(to), 1.0f));
            spark.vel = lerpv(spark.vel, want, steer);
        } else {
            // Lying on the floor, slowing to rest.
            spark.vel *= rest;
        }
        Vec2 from = spark.pos;
        spark.pos += spark.vel * kStepSeconds;
        if (passesWithin(from, spark.pos, caver, tuning.caverSize)) {
            gather(world, tuning, spark.worth, won, events);
            continue;
        }
        if (spark.flying == 0 && spark.age >= lifetime) {
            // It goes out, which isn't gathering, so nothing is reported.
            continue;
        }
        sparks[kept++] = spark;
    }
    sparks.resize(kept);
}

// Takes the oil of every lost caver the caver has walked up to, in the
// order of the chamber's list, and reports each.
void takeOil(World& world, const Tuning& tuning, std::vector<Event>& events) {
    std::vector<LostCaver>& lostCavers = world.chamber.lostCavers;
    const float within = tuning.oilReach * tuning.oilReach;
    for (size_t place = 0; place < lostCavers.size(); ++place) {
        LostCaver& lost = lostCavers[place];
        if (lost.oilTaken || distanceSq(lost.pos, world.caver.pos) > within) {
            continue;
        }
        lost.oilTaken = true;
        Event taken;
        taken.kind = EventKind::OilTaken;
        taken.at = lost.pos;
        taken.count = static_cast<int32_t>(place);
        events.push_back(taken);
    }
}
