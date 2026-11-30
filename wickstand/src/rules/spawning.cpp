// Spawning: the crawlers that come out of the dark at the design's rate,
// just beyond the edge of the light and never inside rock, the rings of
// crawlers that come out all round the caver at once, the pairs of Drip
// Bats, the limit of 300 creatures they all share, and those left far
// behind, which come back out of the dark near the caver.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "base/angles.h"
#include "base/easing.h"
#include "base/vec2.h"
#include "rules/chamber.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// Returns how many creatures are out: the crawlers and the bats together.
size_t creaturesOut(const World& world) {
    return world.crawlers.size() + world.bats.size();
}

// Says whether there's room for more creatures to come out, so that no
// more than mostCreatures are out once they have.
bool roomFor(const World& world, const Tuning& tuning, size_t more) {
    return tuning.mostCreatures >= 0 &&
           creaturesOut(world) + more <=
               static_cast<size_t>(tuning.mostCreatures);
}

// Returns a place in the dark where a creature comes out, from nearest to
// farthest past the edge of the light: from any side alike, except that a
// caver on the move meets headOnShare of them coming the other way.
Vec2 darkSpot(const World& world, const Tuning& tuning, Rng& play,
              float nearest, float farthest) {
    const Caver& caver = world.caver;
    bool headOn = false;
    if (length(caver.vel) > tuning.movingSpeed) {
        headOn = play.chance(tuning.headOnShare);
    }
    float angle = 0.0f;
    if (headOn) {
        float spread = radians(tuning.headOnDegrees);
        float off = play.range(-spread, spread);
        angle = angleOf(caver.vel) + off;
    } else {
        angle = play.range(0.0f, kTau);
    }
    float past = play.range(nearest, farthest);
    return caver.pos + fromAngle(angle) * (world.lamp.reach + past);
}

// Returns a place in the dark where a crawler of a size comes out clear of
// the rock, drawing a spot again while one would put it inside rock, up to
// spotTries draws in all, or nothing if every draw would.
std::optional<Vec2> clearSpot(const World& world, const Tuning& tuning,
                              const Rock& rock, float size, Rng& play) {
    for (int32_t tries = 0; tries < tuning.spotTries; ++tries) {
        Vec2 spot = darkSpot(world, tuning, play, tuning.crawlerNearest,
                             tuning.crawlerFarthest);
        if (!rock.holds(spot, size)) {
            return spot;
        }
    }
    return std::nullopt;
}

// Returns a place in the dark where a bat comes out, drawing a spot again
// while one would put it inside the wall, up to spotTries draws in all, or
// nothing if every draw would. Over a stalagmite is open air to a bat.
std::optional<Vec2> airSpot(const World& world, const Tuning& tuning,
                            Rng& play) {
    for (int32_t tries = 0; tries < tuning.spotTries; ++tries) {
        Vec2 spot = darkSpot(world, tuning, play, tuning.batNearest,
                             tuning.batFarthest);
        if (!inWall(world.chamber, spot, tuning.batSize)) {
            return spot;
        }
    }
    return std::nullopt;
}

// Returns the minutes played so far.
float minutesPlayed(const World& world) {
    return static_cast<float>(world.clock) / kStepsPerMinute;
}

// Returns the share of the crawlers coming out now that are elders: none
// before elderSeconds, rising evenly to elderShare at elderFullSeconds.
float elderChance(const World& world, const Tuning& tuning) {
    float seconds = secondsIn(world.clock);
    if (seconds < tuning.elderSeconds) {
        return 0.0f;
    }
    float span = tuning.elderFullSeconds - tuning.elderSeconds;
    float risen =
        span > 0.0f ? clampf((seconds - tuning.elderSeconds) / span, 0, 1)
                    : 1.0f;
    return tuning.elderShare * risen;
}

// Returns a Pale Crawler at a spot, at rest, with the numbers one has as it
// comes out at the minutes on the clock and the next id, drawing its own
// share of the speed.
Crawler paleCrawlerAt(World& world, const Tuning& tuning, Vec2 spot,
                      Rng& play) {
    float minutes = minutesPlayed(world);
    Crawler crawler;
    crawler.pos = spot;
    float pace = play.range(tuning.slowestShare, tuning.fastestShare);
    crawler.health = tuning.paleHealth + tuning.paleHealthGrowth * minutes;
    crawler.speed =
        (tuning.paleSpeed + tuning.paleSpeedGrowth * minutes) * pace;
    crawler.damage = tuning.paleDamage + tuning.paleDamageGrowth * minutes;
    crawler.id = world.nextId++;
    return crawler;
}

// Brings one new crawler out of the dark at rest, clear of the rock, with
// its numbers set from the minutes on the clock and the next id. Whether
// it's an elder is drawn first, since an elder's bigger body needs more
// room. If no spot is clear of the rock, it doesn't come out.
void bringOne(World& world, const Tuning& tuning, const Rock& rock,
              Rng& play) {
    bool elder = play.chance(elderChance(world, tuning));
    CreatureKind kind =
        elder ? CreatureKind::ElderCrawler : CreatureKind::PaleCrawler;
    std::optional<Vec2> spot =
        clearSpot(world, tuning, rock, sizeOf(kind, tuning), play);
    if (!spot) {
        return;
    }
    Crawler crawler = paleCrawlerAt(world, tuning, *spot, play);
    if (elder) {
        crawler.kind = CreatureKind::ElderCrawler;
        crawler.health *= tuning.elderHealthShare;
        crawler.speed *= tuning.elderSpeedShare;
        crawler.damage *= tuning.elderDamageShare;
    }
    world.crawlers.push_back(crawler);
}

// Returns a spot for one of a ring's crawlers: its own place in the ring,
// the angle even, nudged round a little, or, while that or a later draw
// would put it inside rock, a spot drawn anywhere round the caver, up to
// spotTries draws in all. Each is ringNearest to ringFarthest past the
// light's edge. Gives nothing if every draw would be inside rock.
std::optional<Vec2> ringSpot(const World& world, const Tuning& tuning,
                             const Rock& rock, float even, Rng& play) {
    const float nudge = radians(tuning.ringNudgeDegrees);
    for (int32_t tries = 0; tries < tuning.spotTries; ++tries) {
        float angle = 0.0f;
        if (tries == 0) {
            float off = play.range(-nudge, nudge);
            angle = even + off;
        } else {
            angle = play.range(0.0f, kTau);
        }
        float past = play.range(tuning.ringNearest, tuning.ringFarthest);
        Vec2 spot = world.caver.pos +
                    fromAngle(angle) * (world.lamp.reach + past);
        if (!rock.holds(spot, tuning.paleSize)) {
            return spot;
        }
    }
    return std::nullopt;
}

// Brings out a ring of a number of Pale Crawlers, spaced evenly round the
// caver from an angle drawn for the ring, all waiting alike for one wait
// drawn for it. Those for whom no room is left never come, and one that
// finds no spot clear of rock doesn't come out.
void bringRingOf(World& world, const Tuning& tuning, int32_t count,
                 Rng& play) {
    const Rock rock(world.chamber);
    float start = play.range(0.0f, kTau);
    int32_t wait =
        stepsIn(play.range(tuning.ringWaitShortest, tuning.ringWaitLongest));
    for (int32_t place = 0; place < count; ++place) {
        if (!roomFor(world, tuning, 1)) {
            break;
        }
        float angle = start + kTau * static_cast<float>(place) /
                                  static_cast<float>(count);
        std::optional<Vec2> spot = ringSpot(world, tuning, rock, angle, play);
        if (!spot) {
            continue;
        }
        Crawler crawler = paleCrawlerAt(world, tuning, *spot, play);
        crawler.wait = wait;
        world.crawlers.push_back(crawler);
    }
}

// Returns a Drip Bat at a spot, arriving and at rest, with the numbers one
// has as it comes out at the minutes on the clock, the next id, and the way
// it circles: 1 the way angles grow, and -1 the other way.
Bat batAt(World& world, const Tuning& tuning, Vec2 spot, float turning) {
    float minutes = minutesPlayed(world);
    Bat bat;
    bat.id = world.nextId++;
    bat.move = BatMove::Arriving;
    bat.pos = spot;
    bat.health = tuning.batHealth + tuning.batHealthGrowth * minutes;
    bat.speed = tuning.batSpeed + tuning.batSpeedGrowth * minutes;
    bat.swoopSpeed =
        tuning.batSwoopSpeed + tuning.batSwoopSpeedGrowth * minutes;
    bat.damage = tuning.batDamage + tuning.batDamageGrowth * minutes;
    bat.round = turning;
    return bat;
}

// Brings a pair of Drip Bats out of the dark at one spot, if one can be
// found outside the wall: two bats, each the other's mate, circling
// opposite ways, each from its own point in its weave. The pair is
// counted and reported, and the next is due pairGapSeconds later. Says
// whether the pair came.
bool bringPair(World& world, const Tuning& tuning, Rng& play,
               std::vector<Event>& events) {
    std::optional<Vec2> spot = airSpot(world, tuning, play);
    if (!spot) {
        return false;
    }
    bool rising = play.chance(0.5f);
    float turning = rising ? 1.0f : -1.0f;
    Bat first = batAt(world, tuning, *spot, turning);
    Bat second = batAt(world, tuning, *spot, -turning);
    first.weave = play.range(0.0f, kTau);
    second.weave = play.range(0.0f, kTau);
    first.mate = second.id;
    second.mate = first.id;
    world.bats.push_back(first);
    world.bats.push_back(second);

    ++world.pairs;
    world.pairDue = world.clock + stepsIn(tuning.pairGapSeconds);
    Event pair;
    pair.kind = EventKind::BatPair;
    pair.id = first.id;
    pair.creature = CreatureKind::DripBat;
    pair.at = *spot;
    pair.count = world.pairs;
    events.push_back(pair);
    return true;
}

} // namespace

// Brings crawlers out of the dark at the design's rate, and brings back
// those left far behind, a few at a time, each clear of the rock.
void bringCrawlers(World& world, const Tuning& tuning, Rng& play) {
    float minutes = minutesPlayed(world);
    float rate = tuning.crawlerRate + tuning.crawlerRateGrowth * minutes +
                 tuning.crawlerRateCurve * minutes * minutes;
    if (secondsIn(world.clock) >= tuning.lastMinuteSeconds) {
        rate *= tuning.lastMinuteRate;
    }
    const Rock rock(world.chamber);
    world.crawlersDue += rate * kStepSeconds;
    while (world.crawlersDue >= 1.0f) {
        world.crawlersDue -= 1.0f;
        // One due while the most are out, crawlers and bats together, is
        // dropped, not saved for later.
        if (roomFor(world, tuning, 1)) {
            bringOne(world, tuning, rock, play);
        }
    }

    float far = world.lamp.reach + tuning.returnBeyond;
    int32_t returned = 0;
    for (Crawler& crawler : world.crawlers) {
        if (returned >= tuning.returnsPerStep) {
            break;
        }
        if (distanceSq(crawler.pos, world.caver.pos) <= far * far) {
            continue;
        }
        // One that finds no spot clear of the rock stays where it is.
        float size = sizeOf(crawler.kind, tuning);
        std::optional<Vec2> spot = clearSpot(world, tuning, rock, size, play);
        if (spot) {
            crawler.pos = *spot;
            crawler.vel = Vec2{};
            crawler.knock = Vec2{};
            ++returned;
        }
    }
}

// Brings out each ring whose time the clock has reached in this step, and
// reports it first, even when there's no room for any of its crawlers.
void bringRing(World& world, const Tuning& tuning, Rng& play,
               std::vector<Event>& events) {
    for (size_t ring = 0; ring < tuning.ringSeconds.size(); ++ring) {
        const int32_t count = tuning.ringCrawlers[ring];
        if (count <= 0 || world.clock != stepsIn(tuning.ringSeconds[ring])) {
            continue;
        }
        Event rumble;
        rumble.kind = EventKind::Ring;
        rumble.at = world.caver.pos;
        rumble.count = static_cast<int32_t>(ring) + 1;
        events.push_back(rumble);
        bringRingOf(world, tuning, count, play);
    }
}

// Returns how many Drip Bats may be out at once: the number beside the last
// of the limits' times that the clock has reached, or 0 before the first.
int32_t mostBatsAt(const World& world, const Tuning& tuning) {
    int32_t most = 0;
    for (size_t limit = 0; limit < tuning.batLimitSeconds.size(); ++limit) {
        if (world.clock >= stepsIn(tuning.batLimitSeconds[limit])) {
            most = tuning.mostBats[limit];
        }
    }
    return most;
}

// Brings a pair of Drip Bats out of the dark once it's due, if there's room
// for both, and brings back those left far behind, a few at a time, each
// outside the wall.
void bringBats(World& world, const Tuning& tuning, Rng& play,
               std::vector<Event>& events) {
    const size_t mostBats =
        static_cast<size_t>(std::max(0, mostBatsAt(world, tuning)));
    if (world.clock >= world.pairDue && world.bats.size() + 2 <= mostBats &&
        roomFor(world, tuning, 2)) {
        bringPair(world, tuning, play, events);
    }

    float far = world.lamp.reach + tuning.returnBeyond;
    int32_t returned = 0;
    for (Bat& bat : world.bats) {
        if (returned >= tuning.returnsPerStep) {
            break;
        }
        if (distanceSq(bat.pos, world.caver.pos) <= far * far) {
            continue;
        }
        // One that finds no spot outside the wall stays where it is.
        std::optional<Vec2> spot = airSpot(world, tuning, play);
        if (spot) {
            bat.pos = *spot;
            bat.move = BatMove::Arriving;
            bat.vel = Vec2{};
            bat.knock = Vec2{};
            ++returned;
        }
    }
}
