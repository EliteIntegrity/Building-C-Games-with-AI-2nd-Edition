// A step of play: the systems run in the order rules/systems.h sets out,
// written down in this one place.
#include <algorithm>
#include <vector>

#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// Reports something that happened where the caver stands.
void reportAtCaver(const World& world, EventKind kind,
                   std::vector<Event>& events) {
    Event event;
    event.kind = kind;
    event.at = world.caver.pos;
    events.push_back(event);
}

} // namespace

// Runs one step of play, unless an offer waits and the run is held.
void playStep(World& world, const Tuning& tuning, Rng& play, Steer steer,
              std::vector<Event>& events) {
    if (world.level.offer) {
        return;
    }

    ++world.clock;
    if (isWon(world, tuning)) {
        reportAtCaver(world, EventKind::Win, events);
        return;
    }

    walkCaver(world, tuning, steer);
    // When room is short, a ring comes out first, then a pair of bats, and
    // then the crawlers at the steady rate.
    bringRing(world, tuning, play, events);
    bringBats(world, tuning, play, events);
    bringCrawlers(world, tuning, play);
    moveCrawlers(world, tuning);
    moveBats(world, tuning, play, events);

    biteCaver(world, tuning, events);
    if (hasFallen(world)) {
        reportAtCaver(world, EventKind::Fall, events);
        return;
    }

    swingPick(world, tuning, play, events);
    burnCrawlers(world, tuning, play, events);
    moveSparks(world, tuning, events);
    takeOil(world, tuning, events);
    healCaver(world, tuning);

    Lamp& lamp = world.lamp;
    lamp.reach = lampReach(world, tuning, Phase::Playing, 0);
    lamp.flare = std::max(0, lamp.flare - 1);
    lamp.dip = std::max(0, lamp.dip - 1);

    if (world.level.owed > 0) {
        world.level.offer = drawOffer(world, tuning, play);
    }
}
