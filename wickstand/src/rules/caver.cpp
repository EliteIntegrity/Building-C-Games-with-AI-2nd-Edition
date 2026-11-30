// The caver: how a run starts it, how it walks as it's steered, stopped by
// the rock, how the crawlers that touch it bite it and the swooping bats
// that touch it hit it, and how Second Wind heals it.
#include <algorithm>
#include <vector>

#include "base/easing.h"
#include "base/vec2.h"
#include "rules/chamber.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// Returns the first crawler that touches the caver, which has the lowest
// id of those that do, or nothing if none does.
const Crawler* firstBiter(const World& world, const Tuning& tuning) {
    for (const Crawler& crawler : world.crawlers) {
        if (gapToCaver(crawler, world, tuning) <= 0.0f) {
            return &crawler;
        }
    }
    return nullptr;
}

// Returns the first swooping bat that touches the caver, which has the
// lowest id of those that do, or nothing if none does. A bat doing anything
// else does no harm, so it isn't looked for.
const Bat* firstSwooper(const World& world, const Tuning& tuning) {
    for (const Bat& bat : world.bats) {
        if (bat.move == BatMove::Swoop &&
            gapToCaver(bat, world, tuning) <= 0.0f) {
            return &bat;
        }
    }
    return nullptr;
}

// Hurts the caver by a creature's damage, never below 0, shoves it away
// from the creature, makes it safe, starts the lamp's dip, and reports it.
void hurtCaver(World& world, const Tuning& tuning, int32_t id,
               CreatureKind kind, Vec2 from, float damage,
               std::vector<Event>& events) {
    Caver& caver = world.caver;
    caver.health = std::max(0.0f, caver.health - damage);
    caver.knock = wayFrom(from, caver.pos) * tuning.caverKnock;
    caver.safe = stepsIn(tuning.safeSeconds);
    world.lamp.dip = stepsIn(tuning.dipSeconds);
    Event hurt;
    hurt.kind = EventKind::CaverHurt;
    hurt.id = id;
    hurt.creature = kind;
    hurt.at = caver.pos;
    hurt.amount = damage;
    hurt.left = caver.health;
    events.push_back(hurt);
}

} // namespace

// Returns the world as a run starts it, on the title, in a plain chamber,
// with the first pair of Drip Bats due at firstPairSeconds.
World startingWorld(const Tuning& tuning) {
    World world;
    world.chamber.wall.reach.fill(tuning.chamberRadius);
    world.caver.health = tuning.caverHealth;
    world.caver.maxHealth = tuning.caverHealth;
    world.lamp.reach = tuning.lampTitleReach;
    world.level.needed = sparksToNextLevel(1, tuning);
    world.pairDue = stepsIn(tuning.firstPairSeconds);
    return world;
}

// Walks the caver as it's steered, faces it that way, moves it by its
// shove, pushes it back out of any rock that took it into, and counts down
// its safe steps.
void walkCaver(World& world, const Tuning& tuning, Steer steer) {
    Caver& caver = world.caver;
    Vec2 way{static_cast<float>(steer.x), static_cast<float>(steer.y)};
    float push = length(way) / kFullSteer;
    Vec2 want;
    if (push > 0.0f) {
        float speed = statsFor(world, tuning).walkSpeed;
        want = normalized(way) * (speed * std::min(push, 1.0f));
        caver.facing = angleOf(way);
    }
    caver.vel = lerpv(caver.vel, want, approach(tuning.walkEase, kStepSeconds));
    caver.pos += (caver.vel + caver.knock) * kStepSeconds;
    // It stops at rock it walks straight into, and slides along rock it
    // walks into at a slant.
    caver.pos = Rock(world.chamber).pushOut(caver.pos, tuning.caverSize);
    caver.knock *= decay(tuning.caverKnockFade, kStepSeconds);
    caver.safe = std::max(0, caver.safe - 1);
}

// Lets the creature with the lowest id of those that can hurt the caver do
// so, unless the caver is safe or fallen: a crawler that touches it bites,
// and a bat that touches it while swooping hits it. The caver is safe then,
// so nothing else hurts it this step. Then every crawler that overlaps it
// is pushed back out, and any that this pushes into rock back out of the
// rock, while the bats fly over it.
void biteCaver(World& world, const Tuning& tuning,
               std::vector<Event>& events) {
    if (world.caver.safe <= 0 && !hasFallen(world)) {
        const Crawler* biter = firstBiter(world, tuning);
        const Bat* swooper = firstSwooper(world, tuning);
        if (swooper && (!biter || swooper->id < biter->id)) {
            hurtCaver(world, tuning, swooper->id, CreatureKind::DripBat,
                      swooper->pos, swooper->damage, events);
        } else if (biter) {
            hurtCaver(world, tuning, biter->id, biter->kind, biter->pos,
                      biter->damage, events);
        }
    }
    pushOutOfCaver(world, tuning, Rock(world.chamber));
}

// Heals the caver a little with each step, by Second Wind's levels.
void healCaver(World& world, const Tuning& tuning) {
    Caver& caver = world.caver;
    float heal = statsFor(world, tuning).heal * kStepSeconds;
    if (heal <= 0.0f || hasFallen(world) || caver.health >= caver.maxHealth) {
        return;
    }
    caver.health = std::min(caver.maxHealth, caver.health + heal);
}
