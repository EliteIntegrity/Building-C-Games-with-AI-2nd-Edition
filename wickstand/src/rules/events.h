// The events a run reports, so the other parts learn what just happened
// without the rules ever calling out to them. A step's events come in the
// order things happened in it.
#pragma once

#include <cstdint>

#include "base/vec2.h"
#include "rules/world.h"

// The kinds of thing a run can report.
enum class EventKind : uint8_t {
    Lit,             // the lamp was lit, and the run has begun
    Win,             // ten minutes have passed, and the run is won
    Swing,           // the pick swung
    CreatureHurt,    // a creature lost health
    CreatureKilled,  // a creature died, and dropped its spark
    CaverHurt,       // a crawler bit the caver, or a swooping bat hit it
    BatPair,         // a pair of Drip Bats came out of the dark
    BatTell,         // a bat's turn came: it hangs still, eyes flaring,
                     // and squeaks
    BatSwoop,        // a bat began its swoop
    BatShriek,       // a bat's mate died, so it shrieked, and it takes the
                     // next turn
    Ring,            // crawlers came out all round the caver at once
    SparkGathered,   // a spark reached the caver
    LevelUp,         // the spark bar filled, and a new level began
    OilTaken,        // the caver took a lost caver's oil, so its light
                     // reaches farther for the rest of the run
    Fall,            // the caver's health reached 0, and it fell
};

// What hurt a creature.
enum class HurtBy : uint8_t {
    Pick,     // a swing of the pick, or a backswing
    HotWick,  // the burning heart of the light
};

// One thing that happened in a run, for the other parts to react to. Each
// kind fills in only the fields named for it, and leaves the rest as they
// are by default.
struct Event {
    EventKind kind = EventKind::Lit;
    // CreatureHurt and CreatureKilled: the creature. CaverHurt: the crawler
    // that bit, or the bat that hit. BatTell, BatSwoop and BatShriek: the
    // bat. BatPair: the first of the pair, whose mate has the next id.
    int32_t id = 0;
    // The kind of the creature that id names: DripBat for each bat's event.
    CreatureKind creature = CreatureKind::PaleCrawler;
    // CreatureHurt and CreatureKilled: what did it.
    HurtBy by = HurtBy::Pick;
    // Where it happened: the creature's middle for CreatureHurt,
    // CreatureKilled, BatTell and BatShriek; where the bat began for
    // BatSwoop; where the pair came out for BatPair; the lost caver's for
    // OilTaken; and the caver's for every other kind.
    Vec2 at;
    // Swing: the way it was aimed. BatSwoop: the way the bat swoops.
    float angle = 0.0f;
    // Swing: how wide it swept, in radians.
    float arc = 0.0f;
    // Swing: how far it reached, from the caver's middle. BatSwoop: how far
    // the bat will swoop, from where it began to where its swoop ends.
    float reach = 0.0f;
    // CreatureHurt and CaverHurt: the damage dealt, which can be more than
    // the health there was.
    float amount = 0.0f;
    // CreatureHurt and CaverHurt: the health left, never below 0.
    float left = 0.0f;
    // Swing: how many it hit. CreatureKilled and SparkGathered: the spark's
    // worth. LevelUp: the level just reached. OilTaken: which lost caver's,
    // by its place in the chamber's list of them. BatPair: which pair of
    // the run it is, from 1, so the first pair's banner can show. Ring:
    // which ring of the run it is, from 1, so the last ring's banner can
    // differ.
    int32_t count = 0;
    // Swing: whether it's a backswing, following a swing from behind.
    bool backswing = false;
};
