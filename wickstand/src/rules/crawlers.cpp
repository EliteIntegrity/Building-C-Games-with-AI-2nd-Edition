// The crawlers: how they walk for the caver, hurrying through the dark and
// creeping in the light and turning aside around the stalagmites, how a
// ring's crawlers wait and then rush in together, how they crowd instead of
// climbing over each other, how the rock keeps them out, and what they do
// once the run is over.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "base/easing.h"
#include "base/vec2.h"
#include "rules/chamber.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// Returns the way a crawler of a size heads when it wants to go one way, a
// way one long: turned aside, away from the stalagmite in its way, if there
// is one, by turnShare of a pixel for each pixel ahead. A stalagmite is in
// its way when its middle lies ahead, no more than turnAhead past touching,
// and the crawler going straight on would pass within turnSide of touching
// it. If more than one is, it turns from the nearest ahead, and to pass
// one whose middle lies dead ahead, it turns to its own left, as the view
// shows it.
Vec2 turnAside(const Rock& rock, const Tuning& tuning, Vec2 pos, float size,
               Vec2 way) {
    // How far ahead and to the side a stalagmite in the way can lie, at the
    // most, and so how far across.
    float mostAhead = rock.largest() + size + tuning.turnAhead;
    float mostSide = rock.largest() + size + tuning.turnSide;
    const Stalagmite* inTheWay = nullptr;
    float nearestAhead = 0.0f;
    float itsSide = 0.0f;
    for (const Stalagmite& stalagmite :
         rock.across(pos.x, mostAhead + mostSide)) {
        Vec2 to = stalagmite.pos - pos;
        float ahead = dot(to, way);
        if (ahead <= 0.0f ||
            ahead > stalagmite.size + size + tuning.turnAhead) {
            continue;
        }
        // How far to the side its middle lies, below 0 on the side that
        // perp turns the way toward.
        float side = to.x * way.y - to.y * way.x;
        if (std::fabs(side) > stalagmite.size + size + tuning.turnSide) {
            continue;
        }
        if (!inTheWay || ahead < nearestAhead) {
            inTheWay = &stalagmite;
            nearestAhead = ahead;
            itsSide = side;
        }
    }
    if (!inTheWay) {
        return way;
    }
    Vec2 away = perp(way) * (itsSide > 0.0f ? 1.0f : -1.0f);
    return normalized(way + away * tuning.turnShare);
}

// A crawler's place in the world's list, with where it stood across when
// the list was sorted, for finding the crawlers near it quickly.
struct Across {
    float x = 0.0f;      // where its middle was across
    int32_t id = 0;      // its id, which breaks ties
    size_t place = 0;    // its place in the world's list
};

// Says whether one crawler comes before another from left to right, the
// lower id first where they stand level.
bool comesFirst(const Across& a, const Across& b) {
    return a.x < b.x || (a.x == b.x && a.id < b.id);
}

// Pushes apart every two crawlers that overlap, to crowdShare of their two
// sizes between their middles, the bigger giving way less. It goes from
// left to right, so that only the crawlers near each one are looked at.
void crowd(World& world, const Tuning& tuning) {
    std::vector<Crawler>& crawlers = world.crawlers;
    std::vector<Across> order;
    order.reserve(crawlers.size());
    for (size_t i = 0; i < crawlers.size(); ++i) {
        order.push_back(Across{crawlers[i].pos.x, crawlers[i].id, i});
    }
    std::sort(order.begin(), order.end(), comesFirst);

    // No two crawlers farther apart across than this can overlap.
    float widest =
        tuning.crowdShare * 2.0f * std::max(tuning.paleSize, tuning.elderSize);
    for (size_t i = 0; i < order.size(); ++i) {
        Crawler& a = crawlers[order[i].place];
        float sizeA = sizeOf(a.kind, tuning);
        for (size_t j = i + 1;
             j < order.size() && order[j].x - order[i].x < widest; ++j) {
            Crawler& b = crawlers[order[j].place];
            float sizeB = sizeOf(b.kind, tuning);
            float apart = tuning.crowdShare * (sizeA + sizeB);
            if (distanceSq(a.pos, b.pos) >= apart * apart) {
                continue;
            }
            Vec2 way = wayFrom(a.pos, b.pos);
            float overlap = apart - distance(a.pos, b.pos);
            // Each gives way by the other's share of their two areas.
            float bigA = sizeA * sizeA;
            float bigB = sizeB * sizeB;
            float giveA = bigB / (bigA + bigB);
            a.pos -= way * (overlap * giveA);
            b.pos += way * (overlap * (1.0f - giveA));
        }
    }
}

} // namespace

// Moves the crawlers for the caver, or away from it once the run is won,
// turning aside around the stalagmites, except those still waiting in their
// ring while the run goes on, then crowds them, and last of all pushes any
// inside rock back out.
void moveCrawlers(World& world, const Tuning& tuning) {
    const Vec2 caver = world.caver.pos;
    const bool won = isWon(world, tuning);
    const bool fallen = !won && hasFallen(world);
    const float reach = world.lamp.reach;
    const float ease = approach(tuning.crawlerEase, kStepSeconds);
    const float fade = decay(tuning.knockFade, kStepSeconds);
    const Rock rock(world.chamber);
    for (Crawler& crawler : world.crawlers) {
        const float size = sizeOf(crawler.kind, tuning);
        Vec2 toward = wayFrom(crawler.pos, caver);
        Vec2 want;
        if (won) {
            Vec2 way = turnAside(rock, tuning, crawler.pos, size, -toward);
            want = way * (crawler.speed * tuning.fleeShare);
        } else if (!fallen && crawler.wait > 0) {
            // Still waiting in its ring, it wants to go nowhere, and it
            // walks from the step after its wait runs out.
            --crawler.wait;
        } else if (!fallen || gapToCaver(crawler, world, tuning) > 0.0f) {
            bool lit = distanceSq(crawler.pos, caver) <= reach * reach;
            float pace = lit ? tuning.lightPace : tuning.darkPace;
            Vec2 way = turnAside(rock, tuning, crawler.pos, size, toward);
            want = way * (crawler.speed * pace);
        }
        crawler.vel = lerpv(crawler.vel, want, ease);
        crawler.pos += (crawler.vel + crawler.knock) * kStepSeconds;
        crawler.knock *= fade;
    }
    crowd(world, tuning);

    if (fallen) {
        // They close in on the fallen caver, and wait at its edge.
        pushOutOfCaver(world, tuning, rock);
    }
    if (won) {
        float gone = reach + tuning.goneBeyond;
        // Says whether a crawler has fled far enough into the dark to go.
        auto fled = [&](const Crawler& crawler) {
            return distanceSq(crawler.pos, caver) > gone * gone;
        };
        std::erase_if(world.crawlers, fled);
    }
    for (Crawler& crawler : world.crawlers) {
        crawler.pos = rock.pushOut(crawler.pos, sizeOf(crawler.kind, tuning));
    }
}
