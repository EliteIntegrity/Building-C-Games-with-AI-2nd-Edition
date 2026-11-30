// The two things that hurt creatures: the pick, which swings by itself,
// with the backswing that can follow it, and Hot Wick, which burns them in
// the heart of the light. Both hurt crawlers and Drip Bats alike, in the
// order of their ids, and both kill in the same way: a death leaves a
// spark, and a bat's death makes its mate shriek.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

#include "base/angles.h"
#include "base/vec2.h"
#include "rules/chamber.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// One of the creatures, a crawler or a bat, by its place in its list.
struct Creature {
    bool bat = false;  // whether it's a bat, rather than a crawler
    size_t place = 0;  // its place in the world's list of its kind
};

// Calls a function with each creature, the crawlers and the bats together,
// in the order of their ids, which is the order each list is kept in. The
// function may change the creatures, but not add any or take any away.
template <typename Visit>
void eachById(const World& world, Visit visit) {
    const size_t crawlers = world.crawlers.size();
    const size_t bats = world.bats.size();
    size_t crawler = 0;
    size_t bat = 0;
    while (crawler < crawlers || bat < bats) {
        const bool batFirst =
            crawler >= crawlers ||
            (bat < bats && world.bats[bat].id < world.crawlers[crawler].id);
        if (batFirst) {
            visit(Creature{true, bat++});
        } else {
            visit(Creature{false, crawler++});
        }
    }
}

// Returns where a creature's middle is.
Vec2 middleOf(const World& world, Creature creature) {
    return creature.bat ? world.bats[creature.place].pos
                        : world.crawlers[creature.place].pos;
}

// Returns a creature's size, from its middle to its edge.
float sizeOfBody(const World& world, const Tuning& tuning,
                 Creature creature) {
    return creature.bat
               ? tuning.batSize
               : sizeOf(world.crawlers[creature.place].kind, tuning);
}

// Counts a felled creature in the tally, by its kind.
void countFelled(Tally& tally, CreatureKind kind) {
    switch (kind) {
    case CreatureKind::PaleCrawler:
        ++tally.paleCrawlers;
        break;
    case CreatureKind::ElderCrawler:
        ++tally.elderCrawlers;
        break;
    case CreatureKind::DripBat:
        ++tally.dripBats;
        break;
    }
}

// Takes damage off a creature's health, never below 0, and reports it. One
// that dies drops a spark of its worth where it fell, flung a little way,
// is counted in the tally and is reported too; it leaves the world when
// the dead are cleared. A bat that dies over a stalagmite drops its spark
// at the stalagmite's edge, straight out from its middle, so that the
// spark lies on the floor.
void hurtCreature(World& world, const Tuning& tuning, Rng& play, int32_t id,
                  CreatureKind kind, Vec2 at, float& health, float damage,
                  HurtBy by, std::vector<Event>& events) {
    health = std::max(0.0f, health - damage);
    Event hurt;
    hurt.kind = EventKind::CreatureHurt;
    hurt.id = id;
    hurt.creature = kind;
    hurt.by = by;
    hurt.at = at;
    hurt.amount = damage;
    hurt.left = health;
    events.push_back(hurt);
    if (health > 0.0f) {
        return;
    }

    Spark spark;
    spark.pos = at;
    if (kind == CreatureKind::DripBat) {
        spark.pos = Rock(world.chamber).pushOut(at, 0.0f);
    }
    spark.worth = worthOf(kind, tuning);
    Vec2 way = play.direction();
    float speed = play.range(tuning.flingSlowest, tuning.flingFastest);
    spark.vel = way * speed;
    world.sparks.push_back(spark);
    countFelled(world.tally, kind);

    Event killed;
    killed.kind = EventKind::CreatureKilled;
    killed.id = id;
    killed.creature = kind;
    killed.by = by;
    killed.at = at;
    killed.count = spark.worth;
    events.push_back(killed);
}

// Hurts a creature, crawler or bat, as hurtCreature does.
void hurtOne(World& world, const Tuning& tuning, Rng& play,
             Creature creature, float damage, HurtBy by,
             std::vector<Event>& events) {
    if (creature.bat) {
        Bat& bat = world.bats[creature.place];
        hurtCreature(world, tuning, play, bat.id, CreatureKind::DripBat,
                     bat.pos, bat.health, damage, by, events);
    } else {
        Crawler& crawler = world.crawlers[creature.place];
        hurtCreature(world, tuning, play, crawler.id, crawler.kind,
                     crawler.pos, crawler.health, damage, by, events);
    }
}

// Lets the mate of each bat that has just died shriek, in the order of the
// dead bats' ids, if the mate is still alive: it has no mate from then on,
// and it takes the next turn, as moveBats gives it.
void shriekForTheDead(World& world, std::vector<Event>& events) {
    std::vector<Bat>& bats = world.bats;
    for (size_t dead = 0; dead < bats.size(); ++dead) {
        const int32_t mateId = bats[dead].mate;
        if (bats[dead].health > 0.0f || mateId == 0) {
            continue;
        }
        for (Bat& mate : bats) {
            if (mate.id != mateId || mate.health <= 0.0f) {
                continue;
            }
            mate.mate = 0;
            mate.next = true;
            Event shriek;
            shriek.kind = EventKind::BatShriek;
            shriek.id = mate.id;
            shriek.creature = CreatureKind::DripBat;
            shriek.at = mate.pos;
            events.push_back(shriek);
        }
    }
}

// Says whether a crawler has died.
bool crawlerDead(const Crawler& crawler) { return crawler.health <= 0.0f; }

// Says whether a bat has died.
bool batDead(const Bat& bat) { return bat.health <= 0.0f; }

// Takes the creatures that have died out of the world, keeping the rest in
// the order of their ids.
void clearDead(World& world) {
    std::erase_if(world.crawlers, crawlerDead);
    std::erase_if(world.bats, batDead);
}

// Says whether a swing aimed one way strikes a body of a size at a point:
// one within reach any part of whose body is inside the arc, or one within
// touchingGap of touching the caver, whichever way it is.
bool strikes(Vec2 pos, float size, const World& world, const Tuning& tuning,
             const Stats& stats, float angle) {
    if (gapToCaver(pos, size, world, tuning) <= tuning.touchingGap) {
        return true;
    }
    Vec2 offset = pos - world.caver.pos;
    float middle = length(offset);
    if (middle - size > stats.reach) {
        return false;
    }
    if (stats.arc >= kTau || middle <= size) {
        return true;
    }
    // Half the angle the body takes up, seen from the caver's middle.
    float spread =
        arctangent(size, std::sqrt(middle * middle - size * size));
    float off = std::fabs(angleDiff(angle, angleOf(offset)));
    return off - spread <= stats.arc / 2.0f;
}

// Swings the pick one way, reports the swing, and hurts and shoves every
// creature it strikes, crawlers and bats together by id. A bat in its tell
// or its swoop that the hit doesn't kill is spent at once, fluttering the
// way it was knocked. Then each dead bat's mate shrieks, and the dead are
// cleared.
void strike(World& world, const Tuning& tuning, Rng& play,
            const Stats& stats, float angle, bool backswing,
            std::vector<Event>& events) {
    std::vector<Creature> struck;
    // Notes a creature that the swing strikes.
    auto note = [&](Creature creature) {
        if (strikes(middleOf(world, creature),
                    sizeOfBody(world, tuning, creature), world, tuning,
                    stats, angle)) {
            struck.push_back(creature);
        }
    };
    eachById(world, note);
    Event swing;
    swing.kind = EventKind::Swing;
    swing.at = world.caver.pos;
    swing.angle = angle;
    swing.arc = stats.arc;
    swing.reach = stats.reach;
    swing.count = static_cast<int32_t>(struck.size());
    swing.backswing = backswing;
    events.push_back(swing);
    const Vec2 caver = world.caver.pos;
    for (Creature creature : struck) {
        if (!creature.bat) {
            Crawler& crawler = world.crawlers[creature.place];
            crawler.knock =
                wayFrom(caver, crawler.pos) * knockOf(crawler.kind, tuning);
            hurtOne(world, tuning, play, creature, stats.damage,
                    HurtBy::Pick, events);
            continue;
        }
        Bat& bat = world.bats[creature.place];
        const Vec2 way = wayFrom(caver, bat.pos);
        bat.knock = way * knockOf(CreatureKind::DripBat, tuning);
        hurtOne(world, tuning, play, creature, stats.damage, HurtBy::Pick,
                events);
        if (bat.health > 0.0f && takingTurn(bat)) {
            // The hit cuts its turn short.
            spendBat(bat, way, tuning);
        }
    }
    shriekForTheDead(world, events);
    clearDead(world);
}

// Returns where the creature nearest the caver within reach stands: the
// one whose body's edge is nearest the caver's middle, crawler or bat, the
// lowest id first, or nothing if none is within reach.
std::optional<Vec2> nearestInReach(const World& world, const Tuning& tuning,
                                   const Stats& stats) {
    std::optional<Vec2> nearest;
    float nearestEdge = 0.0f;
    // Takes a creature as the nearest if it's nearer than any before it.
    auto look = [&](Creature creature) {
        const Vec2 middle = middleOf(world, creature);
        float edge = distance(middle, world.caver.pos) -
                     sizeOfBody(world, tuning, creature);
        if (edge <= stats.reach && (!nearest || edge < nearestEdge)) {
            nearest = middle;
            nearestEdge = edge;
        }
    };
    eachById(world, look);
    return nearest;
}

} // namespace

// Swings the pick at the nearest creature within reach when it's ready, and
// the backswing when one is due.
void swingPick(World& world, const Tuning& tuning, Rng& play,
               std::vector<Event>& events) {
    Stats stats = statsFor(world, tuning);
    Pick& pick = world.pick;
    if (pick.backswingIn > 0) {
        --pick.backswingIn;
        if (pick.backswingIn == 0) {
            strike(world, tuning, play, stats, pick.backswingAngle, true,
                   events);
        }
    }

    pick.readyIn = std::max(0, pick.readyIn - 1);
    if (pick.readyIn > 0) {
        return;
    }
    std::optional<Vec2> target = nearestInReach(world, tuning, stats);
    if (!target) {
        return;
    }
    float angle = angleOf(*target - world.caver.pos);
    strike(world, tuning, play, stats, angle, false, events);
    pick.readyIn = stepsIn(stats.swingSeconds);
    if (stats.backswing) {
        pick.backswingIn = stepsIn(tuning.backswingSeconds);
        pick.backswingAngle = angle + kPi;
    }
}

// Burns every creature in the heart of the light, crawlers and bats
// together by id, by its share of Hot Wick's burn for this step. Then each
// dead bat's mate shrieks, and the dead are cleared. A burn shoves nothing.
void burnCrawlers(World& world, const Tuning& tuning, Rng& play,
                  std::vector<Event>& events) {
    float burn = statsFor(world, tuning).burn * kStepSeconds;
    if (burn <= 0.0f) {
        return;
    }
    float heart = tuning.heartShare * world.lamp.reach;
    // Burns a creature if it's in the heart of the light.
    auto scorch = [&](Creature creature) {
        Vec2 middle = middleOf(world, creature);
        if (distanceSq(middle, world.caver.pos) <= heart * heart) {
            hurtOne(world, tuning, play, creature, burn, HurtBy::HotWick,
                    events);
        }
    };
    eachById(world, scorch);
    shriekForTheDead(world, events);
    clearDead(world);
}
