// The world of a run, as plain data, for the systems to advance and the
// other parts to read, with the one reading that every part needs: how far
// the chamber's wall stands along a way. Distances are in pixels of the
// view, with the middle of the chamber at (0, 0), x growing rightward and y
// downward. Angles are in radians, 0 along x and growing toward y. Times
// are counted in steps of 1/120 second.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "base/vec2.h"

// The upgrades, in the order of the design's table. Field Dressing comes
// last, since it's offered only as a stand-in.
enum class Upgrade : uint8_t {
    quick_hands,
    heavy_pick,
    bright_lamp,
    wide_swing,
    long_haft,
    light_boots,
    stout_heart,
    lodestone,
    hot_wick,
    backswing,
    second_wind,
    field_dressing,
};

// How many upgrades there are, Field Dressing among them.
inline constexpr int32_t kUpgradeCount = 12;

// The three upgrades on offer at a new level, from the left card to the
// right.
using Offer = std::array<Upgrade, 3>;

// How many levels of each upgrade the caver has taken, by the upgrade's
// place in Upgrade. For Field Dressing, it's how many times it was taken.
using UpgradeLevels = std::array<int32_t, kUpgradeCount>;

// The kinds of creature that come out of the dark.
enum class CreatureKind : uint8_t {
    PaleCrawler,
    ElderCrawler,
    DripBat,
};

// The caver, whom the player steers.
struct Caver {
    Vec2 pos;                 // where its middle is
    Vec2 vel;                 // how fast it's walking, in pixels a second
    Vec2 knock;               // the shove from its last hurt, dying away
    float facing = 0.0f;      // the way it faces
    float health = 0.0f;      // its health, which it falls at 0
    float maxHealth = 0.0f;   // the most health it can have
    int32_t safe = 0;         // steps left in which nothing can hurt it
};

// The pick, which swings by itself.
struct Pick {
    int32_t readyIn = 0;          // steps until it can swing; 0 when ready
    int32_t backswingIn = 0;      // steps until a backswing; 0 if none due
    float backswingAngle = 0.0f;  // the way that backswing will be aimed
};

// A Pale Crawler, or an Elder Crawler.
struct Crawler {
    int32_t id = 0;            // its id, the same for its whole life
    CreatureKind kind = CreatureKind::PaleCrawler;
    Vec2 pos;                  // where its middle is
    Vec2 vel;                  // how fast it's walking, in pixels a second
    Vec2 knock;                // the shove from its last hit, dying away
    float health = 0.0f;       // its health, which it dies at 0
    float speed = 0.0f;        // its own speed, set as it came out
    float damage = 0.0f;       // what its bite takes off the caver
    int32_t wait = 0;          // steps it still waits in its ring before it
                               // rushes in; 0 for one that walks
};

// What a Drip Bat is doing. Its tell and its swoop are its turn, which only
// one bat at a time can be taking.
enum class BatMove : uint8_t {
    Arriving,  // flying to its circle: in from the dark as it comes out, or
               // back out to the edge of the light after its flutter
    Circling,  // circling at the edge of the light, weaving in and out,
               // until its turn comes
    Tell,      // hanging still in the air, beating its wings hard
    Swoop,     // swooping in a straight line, the only time it can hurt
    Spent,     // fluttering low and slow after its swoop
};

// A Drip Bat. Bats come out of the dark in pairs, and each of a pair knows
// the other as its mate.
struct Bat {
    int32_t id = 0;              // its id, the same for its whole life
    int32_t mate = 0;            // its mate's id, or 0 once its mate has died
    BatMove move = BatMove::Arriving;  // what it's doing
    Vec2 pos;                    // where its middle is
    Vec2 vel;                    // how fast it's flying, in pixels a second
    Vec2 knock;                  // the shove from its last hit, dying away
    float health = 0.0f;         // its health, which it dies at 0
    float speed = 0.0f;          // how fast it flies, set as it came out
    float swoopSpeed = 0.0f;     // how fast it swoops, set as it came out
    float damage = 0.0f;         // what its swoop takes off the caver
    float round = 1.0f;          // the way it circles: 1 the way angles grow,
                                 // and -1 the other way
    float weave = 0.0f;          // how far through its weave in and out it
                                 // is, as an angle that grows a whole turn
                                 // with each weave
    int32_t left = 0;            // Tell and Spent: the steps left of it
    int32_t turnIn = 0;          // Circling: the steps until its turn may
                                 // come, counting on below 0 while it waits
                                 // for another bat's turn to end
    bool next = false;           // whether it takes the next turn, before
                                 // any other bat, since its mate died
    Vec2 swoopEnd;               // Swoop: where its swoop ends
};

// A spark, lying on the floor or flying to the caver.
struct Spark {
    Vec2 pos;              // where it is
    Vec2 vel;              // how fast it's moving, in pixels a second
    int32_t worth = 1;     // how many sparks it counts as: 1, or 5
    int32_t age = 0;       // steps since it fell
    int32_t flying = 0;    // steps it has flown to the caver; 0 if it isn't
};

// The lamp's light, as the creatures know it, without its flicker.
struct Lamp {
    float reach = 0.0f;   // how far the light reaches from the caver's middle
    int32_t flare = 0;    // steps left of the flare after a new level
    int32_t dip = 0;      // steps left of the dip after a hurt
};

// The levels, and the upgrades they buy.
struct Level {
    int32_t number = 1;          // the level reached, from 1
    int32_t sparks = 0;          // sparks gathered toward the next level
    int32_t needed = 0;          // sparks the next level takes, in all
    int32_t owed = 0;            // levels whose cards aren't chosen yet
    std::optional<Offer> offer;  // the cards waiting to be chosen, if any
};

// What the run has done so far, for the results.
struct Tally {
    int32_t paleCrawlers = 0;   // Pale Crawlers felled
    int32_t elderCrawlers = 0;  // Elder Crawlers felled
    int32_t dripBats = 0;       // Drip Bats felled
    int32_t sparks = 0;         // sparks gathered, each by its worth
};

// How many ways round the chamber's wall is held at: one for each degree.
inline constexpr int32_t kWallWays = 360;

// The chamber's wall, which wanders in and out. It's held as how far it
// stands from the chamber's middle along kWallWays ways, evenly spaced
// round from the way along x, so that reach[90] is the way along y. Between
// two ways, its reach blends evenly from one's to the next's, as wallReach
// gives it.
struct Wall {
    std::array<float, kWallWays> reach{};  // its reach along each way

    // Says whether two walls are the same all the way round.
    bool operator==(const Wall&) const = default;
};

// A stalagmite, which blocks the way and throws a shadow.
struct Stalagmite {
    Vec2 pos;            // where its middle is
    float size = 0.0f;   // its radius, from its middle to its edge

    // Says whether two stalagmites stand in the same place at one size.
    bool operator==(const Stalagmite&) const = default;
};

// One of the two cavers of the lost expedition, lying on the chamber floor
// beside a cold lamp that still holds a little oil. It blocks nothing: the
// caver and the crawlers walk over it.
struct LostCaver {
    Vec2 pos;               // where its middle is
    bool oilTaken = false;  // whether the caver has taken its lamp's oil

    // Says whether two lost cavers lie in the same place, oil and all.
    bool operator==(const LostCaver&) const = default;
};

// The chamber a run is played in, laid out afresh from the run's seed as
// layChamber in rules/systems.h gives it. Only the lost cavers' oil changes
// as the run goes on.
struct Chamber {
    Wall wall;
    std::vector<Stalagmite> stalagmites;
    std::vector<LostCaver> lostCavers;

    // Says whether two chambers are laid out the same, oil and all.
    bool operator==(const Chamber&) const = default;
};

// Returns how far a wall stands from the chamber's middle along a way, an
// angle in radians of any size: the reach of the way it's held at on
// either side, blended evenly by how near the angle is to each.
float wallReach(const Wall& wall, float angle);

// Everything in a run that its steps advance, as plain data. The run makes
// it as startingWorld in rules/systems.h gives it, then lays out its
// chamber.
struct World {
    // The time played, in steps of 1/120 second from when the clock starts.
    int32_t clock = 0;
    Chamber chamber;
    Caver caver;
    Pick pick;
    std::vector<Crawler> crawlers;   // kept in the order of their ids
    std::vector<Bat> bats;           // kept in the order of their ids
    std::vector<Spark> sparks;
    Lamp lamp;
    Level level;
    UpgradeLevels upgrades{};
    Tally tally;
    int32_t nextId = 1;         // the id the next creature gets
    float crawlersDue = 0.0f;   // the share of a crawler due to come out
    int32_t pairDue = 0;        // the clock from which the next pair of Drip
                                // Bats may come out, if there's room
    int32_t pairs = 0;          // how many pairs of Drip Bats have come out
};
