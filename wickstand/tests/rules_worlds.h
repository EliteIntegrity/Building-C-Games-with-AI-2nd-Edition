// Helpers for the rules' tests: small worlds built by hand, with crawlers,
// sparks and Drip Bats in them, times turned into steps, and a step's
// events written out as words, so that a test of their order fails with a
// message that can be read. For the chamber, they also read how far a body
// is from its rock, in the tests' own way rather than the rules', and find
// a way for the caver to walk through it.
#pragma once

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

#include "rules/systems.h"

// Returns how many steps a length of time takes, to the nearest one.
inline int32_t stepsFor(float seconds) {
    return static_cast<int32_t>(std::lround(seconds * kStepsPerSecond));
}

// Returns the clock at a time in the run, written as the design writes it,
// such as clockAt(2, 30) for 2:30.
inline int32_t clockAt(int32_t minutes, int32_t seconds) {
    return (minutes * 60 + seconds) * kStepsPerSecond;
}

// Returns the design's numbers with no crawlers coming out of the dark,
// neither at their steady rate nor in rings. The Drip Bats still come.
inline Tuning noCrawlers() {
    Tuning tuning;
    tuning.crawlerRate = 0.0f;
    tuning.crawlerRateGrowth = 0.0f;
    tuning.crawlerRateCurve = 0.0f;
    tuning.ringCrawlers.fill(0);
    return tuning;
}

// Returns the design's numbers with nothing coming out of the dark at all:
// no crawlers, at their rate or in rings, and no Drip Bats.
inline Tuning nothingComes() {
    Tuning tuning = noCrawlers();
    tuning.mostBats.fill(0);
    return tuning;
}

// Returns the world as play begins: the starting world with its lamp at
// the reach it has at 0:00.
inline World playingWorld(const Tuning& tuning) {
    World world = startingWorld(tuning);
    world.lamp.reach = tuning.lampStartReach;
    return world;
}

// Adds a crawler at a point, with the numbers one has at 0:00 and the next
// id, and returns it.
inline Crawler& addCrawler(World& world, const Tuning& tuning, Vec2 pos,
                           CreatureKind kind = CreatureKind::PaleCrawler) {
    Crawler crawler;
    crawler.id = world.nextId++;
    crawler.kind = kind;
    crawler.pos = pos;
    crawler.health = tuning.paleHealth;
    crawler.speed = tuning.paleSpeed;
    crawler.damage = tuning.paleDamage;
    if (kind == CreatureKind::ElderCrawler) {
        crawler.health *= tuning.elderHealthShare;
        crawler.speed *= tuning.elderSpeedShare;
        crawler.damage *= tuning.elderDamageShare;
    }
    world.crawlers.push_back(crawler);
    return world.crawlers.back();
}

// Adds a spark lying at rest at a point, and returns it.
inline Spark& addSpark(World& world, Vec2 pos, int32_t worth = 1) {
    Spark spark;
    spark.pos = pos;
    spark.worth = worth;
    world.sparks.push_back(spark);
    return world.sparks.back();
}

// Returns the level of one upgrade in a world, to read or to set.
inline int32_t& levelOf(World& world, Upgrade upgrade) {
    return world.upgrades[static_cast<size_t>(upgrade)];
}

// Returns the crawler with an id, or nothing if it's gone.
inline const Crawler* crawlerWithId(const World& world, int32_t id) {
    for (const Crawler& crawler : world.crawlers) {
        if (crawler.id == id) {
            return &crawler;
        }
    }
    return nullptr;
}

// Returns the health of the crawler with an id, or -1 if it's gone, so that
// a check on a crawler that died when it shouldn't fails, and doesn't crash.
inline float healthOf(const World& world, int32_t id) {
    const Crawler* crawler = crawlerWithId(world, id);
    return crawler ? crawler->health : -1.0f;
}

// Returns the crawler at a place in the world's list. If there's none
// there, it stops the test, rather than the whole test program.
inline Crawler& crawlerAt(World& world, size_t place) {
    REQUIRE(place < world.crawlers.size());
    return world.crawlers[place];
}

// Returns the spark at a place in the world's list. If there's none there,
// it stops the test, rather than the whole test program.
inline Spark& sparkAt(World& world, size_t place) {
    REQUIRE(place < world.sparks.size());
    return world.sparks[place];
}

// The Drip Bats ----------------------------------------------------------

// A wait longer than any run, which keeps a bat's turn from coming until a
// test says it may.
inline constexpr int32_t kNoTurn = 100 * 60 * kStepsPerSecond;

// Adds a Drip Bat at a point, doing something, with the numbers one has at
// 0:00, the next id and no mate, and returns its id. It circles the way
// angles grow, at the start of its weave, and its wait is longer than any
// run, so that its turn comes only when a test says.
inline int32_t addBat(World& world, const Tuning& tuning, Vec2 pos,
                      BatMove move = BatMove::Circling) {
    Bat bat;
    bat.id = world.nextId++;
    bat.move = move;
    bat.pos = pos;
    bat.health = tuning.batHealth;
    bat.speed = tuning.batSpeed;
    bat.swoopSpeed = tuning.batSwoopSpeed;
    bat.damage = tuning.batDamage;
    bat.turnIn = kNoTurn;
    world.bats.push_back(bat);
    return bat.id;
}

// Returns the bat with an id, or nothing if it's gone.
inline const Bat* batWithId(const World& world, int32_t id) {
    for (const Bat& bat : world.bats) {
        if (bat.id == id) {
            return &bat;
        }
    }
    return nullptr;
}

// Returns the bat with an id, to read or to change. If it's gone, it stops
// the test, rather than the whole test program.
inline Bat& batOf(World& world, int32_t id) {
    size_t place = 0;
    while (place < world.bats.size() && world.bats[place].id != id) {
        ++place;
    }
    CAPTURE(id);
    REQUIRE(place < world.bats.size());
    return world.bats[place];
}

// Makes two bats each other's mates, as a pair that came out together.
inline void pairUp(World& world, int32_t a, int32_t b) {
    batOf(world, a).mate = b;
    batOf(world, b).mate = a;
}

// Sets a bat swooping from where it is to a point, at its swoop speed, as
// if its swoop had just begun there.
inline void swoopTo(World& world, int32_t id, Vec2 end) {
    Bat& bat = batOf(world, id);
    bat.move = BatMove::Swoop;
    bat.swoopEnd = end;
    bat.vel = normalized(end - bat.pos) * bat.swoopSpeed;
}

// Returns how many bats are taking their turn: in their tell or their
// swoop.
inline int32_t inTurn(const World& world) {
    int32_t taking = 0;
    for (const Bat& bat : world.bats) {
        bool turn = bat.move == BatMove::Tell || bat.move == BatMove::Swoop;
        taking += turn ? 1 : 0;
    }
    return taking;
}

// Returns how many creatures are out: the crawlers and the bats together.
inline size_t creaturesIn(const World& world) {
    return world.crawlers.size() + world.bats.size();
}

// Returns the events of one kind, in order.
inline std::vector<Event> only(const std::vector<Event>& events,
                               EventKind kind) {
    std::vector<Event> found;
    for (const Event& event : events) {
        if (event.kind == kind) {
            found.push_back(event);
        }
    }
    return found;
}

// Returns an event kind's name, as it's written in rules/events.h.
inline std::string nameOf(EventKind kind) {
    switch (kind) {
    case EventKind::Lit:
        return "Lit";
    case EventKind::Win:
        return "Win";
    case EventKind::Swing:
        return "Swing";
    case EventKind::CreatureHurt:
        return "CreatureHurt";
    case EventKind::CreatureKilled:
        return "CreatureKilled";
    case EventKind::CaverHurt:
        return "CaverHurt";
    case EventKind::BatPair:
        return "BatPair";
    case EventKind::BatTell:
        return "BatTell";
    case EventKind::BatSwoop:
        return "BatSwoop";
    case EventKind::BatShriek:
        return "BatShriek";
    case EventKind::Ring:
        return "Ring";
    case EventKind::SparkGathered:
        return "SparkGathered";
    case EventKind::LevelUp:
        return "LevelUp";
    case EventKind::OilTaken:
        return "OilTaken";
    case EventKind::Fall:
        return "Fall";
    }
    return "?";
}

// Writes out the kinds of a list of events, in order, with a space between
// each, such as "Swing CreatureHurt CreatureKilled".
inline std::string kindsOf(const std::vector<Event>& events) {
    std::string words;
    for (const Event& event : events) {
        words += (words.empty() ? "" : " ") + nameOf(event.kind);
    }
    return words;
}

// Says whether an offer holds an upgrade.
inline bool holds(const Offer& offer, Upgrade upgrade) {
    return offer[0] == upgrade || offer[1] == upgrade || offer[2] == upgrade;
}

// The chamber ------------------------------------------------------------

// How far inside rock a body may seem to stand, from rounding alone, and
// still count as clear of it: a hundredth of a pixel.
inline constexpr float kRockSlack = 0.01f;

// Adds a stalagmite to a world's chamber, and returns it.
inline Stalagmite& addStalagmite(World& world, Vec2 pos, float size) {
    world.chamber.stalagmites.push_back(Stalagmite{pos, size});
    return world.chamber.stalagmites.back();
}

// Adds a lost caver to a world's chamber, with its oil untaken, and
// returns it.
inline LostCaver& addLostCaver(World& world, Vec2 pos) {
    world.chamber.lostCavers.push_back(LostCaver{pos, false});
    return world.chamber.lostCavers.back();
}

// Returns how far a wall stands from the middle along a way, read from the
// ways it's held at as rules/world.h says, but worked out here, so that a
// check of the rules' own wallReach doesn't lean on it.
inline float wallAt(const Wall& wall, double angle) {
    double degrees = std::fmod(angle * 180.0 / std::numbers::pi, 360.0);
    if (degrees < 0.0) {
        degrees += 360.0;
    }
    double whole = std::floor(degrees);
    const auto ways = static_cast<size_t>(kWallWays);
    size_t way = static_cast<size_t>(whole) % ways;
    size_t next = (way + 1) % ways;
    double from = wall.reach[way];
    double to = wall.reach[next];
    return static_cast<float>(from + (to - from) * (degrees - whole));
}

// Returns how far a body of a size at a point is clear of a chamber's
// wall, measured along the way out from the middle, which is below 0 if
// it's inside the wall.
inline float gapToWall(const Chamber& chamber, Vec2 pos, float size) {
    double way = std::atan2(static_cast<double>(pos.y),
                            static_cast<double>(pos.x));
    return wallAt(chamber.wall, way) - length(pos) - size;
}

// Returns how far a body of a size at a point is clear of the nearest
// stalagmite's edge, which is below 0 if it's inside one, or a great
// distance if there are none.
inline float gapToStalagmites(const Chamber& chamber, Vec2 pos,
                              float size) {
    float gap = 1e9f;
    for (const Stalagmite& stalagmite : chamber.stalagmites) {
        gap = std::min(gap, distance(pos, stalagmite.pos) - stalagmite.size -
                                size);
    }
    return gap;
}

// Returns how far a body of a size at a point is clear of a chamber's rock,
// whichever is nearer of its stalagmites and its wall.
inline float gapToRock(const Chamber& chamber, Vec2 pos, float size) {
    return std::min(gapToWall(chamber, pos, size),
                    gapToStalagmites(chamber, pos, size));
}

// A walk through a chamber: the points the caver's middle passes through,
// in order, from where it starts to where it ends.
using Walk = std::vector<Vec2>;

// Finds a way for the caver to walk through a chamber, from a point to
// within a distance of another, with its body clear of the rock by a margin
// all the way. It searches a grid of points a step apart, those on open
// floor, going from each to its neighbors across, down and on the slant,
// though never on the slant past a corner of rock. It returns the points of
// the walk with the fewest steps, ending at the first within the distance,
// or nothing if there's no way through. The start counts as open floor,
// wherever it is.
inline std::optional<Walk> findWalk(const Chamber& chamber,
                                    const Tuning& tuning, Vec2 from,
                                    Vec2 to, float within, float margin,
                                    float step = 4.0f) {
    const float body = tuning.caverSize + margin;
    const float half = std::max(length(from), length(to)) + within + 64.0f;
    const auto middle = static_cast<int32_t>(std::ceil(half / step));
    const int32_t side = 2 * middle + 1;
    const size_t cells = static_cast<size_t>(side) * static_cast<size_t>(side);
    // Returns the point in the middle of a cell of the grid.
    auto pointOf = [&](int32_t cell) {
        return Vec2{static_cast<float>(cell % side - middle) * step,
                    static_cast<float>(cell / side - middle) * step};
    };
    // Returns the grid's place nearest a distance across or down, from 0
    // to the far side.
    auto placeOf = [&](float at) {
        auto place = static_cast<int32_t>(std::lround(at / step)) + middle;
        return std::clamp(place, 0, side - 1);
    };

    std::vector<uint8_t> openCells(cells, 1);
    uint8_t* open = openCells.data();
    // The cells within each stalagmite, grown by the caver's body, are
    // closed.
    for (const Stalagmite& stalagmite : chamber.stalagmites) {
        const float grown = stalagmite.size + body;
        const Vec2 at = stalagmite.pos;
        for (int32_t down = placeOf(at.y - grown);
             down <= placeOf(at.y + grown); ++down) {
            for (int32_t across = placeOf(at.x - grown);
                 across <= placeOf(at.x + grown); ++across) {
                int32_t cell = down * side + across;
                if (distance(pointOf(cell), at) < grown) {
                    open[cell] = 0;
                }
            }
        }
    }
    // So are the cells beyond the wall, which only those far out can be.
    const float nearest =
        *std::min_element(chamber.wall.reach.begin(), chamber.wall.reach.end());
    for (int32_t cell = 0; cell < static_cast<int32_t>(cells); ++cell) {
        Vec2 point = pointOf(cell);
        if (length(point) + body > nearest &&
            gapToWall(chamber, point, body) < 0.0f) {
            open[cell] = 0;
        }
    }

    // Each cell reached remembers the cell it was reached from.
    std::vector<int32_t> cameFromCells(cells, -1);
    int32_t* cameFrom = cameFromCells.data();
    std::vector<int32_t> frontier;
    frontier.reserve(cells);
    const int32_t start = placeOf(from.y) * side + placeOf(from.x);
    cameFrom[start] = start;
    frontier.push_back(start);
    for (size_t next = 0; next < frontier.size(); ++next) {
        const int32_t cell = frontier[next];
        if (distance(pointOf(cell), to) <= within) {
            Walk walk;
            for (int32_t at = cell; at != start; at = cameFrom[at]) {
                walk.push_back(pointOf(at));
            }
            walk.push_back(pointOf(start));
            std::reverse(walk.begin(), walk.end());
            return walk;
        }
        const int32_t across = cell % side;
        const int32_t down = cell / side;
        for (int32_t dy = -1; dy <= 1; ++dy) {
            for (int32_t dx = -1; dx <= 1; ++dx) {
                int32_t x = across + dx;
                int32_t y = down + dy;
                if ((dx == 0 && dy == 0) || x < 0 || y < 0 || x >= side ||
                    y >= side) {
                    continue;
                }
                int32_t neighbor = y * side + x;
                if (cameFrom[neighbor] >= 0 || !open[neighbor]) {
                    continue;
                }
                if (dx != 0 && dy != 0 &&
                    (!open[down * side + x] || !open[y * side + across])) {
                    continue;
                }
                cameFrom[neighbor] = cell;
                frontier.push_back(neighbor);
            }
        }
    }
    return std::nullopt;
}
