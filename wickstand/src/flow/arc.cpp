// The pick's arc as the screen shows it, worked out from the world and the
// numbers the same way the rules work out the pick's own reach and sweep.
#include "flow/arc.h"

#include <algorithm>
#include <cstddef>

#include "base/angles.h"

namespace {

// Returns how many levels of an upgrade the caver has taken, as a number to
// scale by.
float levels(const World& world, Upgrade upgrade) {
    return static_cast<float>(world.upgrades[static_cast<size_t>(upgrade)]);
}

// Returns a crawler's size, from its middle to its edge.
float crawlerSize(const Crawler& crawler, const Tuning& tuning) {
    return crawler.kind == CreatureKind::ElderCrawler ? tuning.elderSize
                                                      : tuning.paleSize;
}

} // namespace

// Returns the pick's arc in a world, aimed as the pick aims.
PickArc pickArc(const World& world, const Tuning& tuning) {
    PickArc arc;
    arc.at = world.caver.pos;
    arc.reach = tuning.pickReach +
                tuning.longHaftReach * levels(world, Upgrade::long_haft);
    arc.arc = std::min(
        kTau, radians(tuning.pickArcDegrees +
                      tuning.wideSwingDegrees *
                          levels(world, Upgrade::wide_swing)));
    arc.backswing = world.upgrades[static_cast<size_t>(
                        Upgrade::backswing)] > 0;
    arc.aim = world.caver.facing;
    bool found = false;
    float nearest = 0.0f;
    int32_t nearestId = 0;
    // Takes a creature as the aim if its edge is within reach and nearer
    // than any before it, or as near and with a lower id.
    auto look = [&](Vec2 middle, float size, int32_t id) {
        const float edge = distance(middle, arc.at) - size;
        if (edge > arc.reach) {
            return;
        }
        if (!found || edge < nearest || (edge == nearest && id < nearestId)) {
            found = true;
            nearest = edge;
            nearestId = id;
            arc.aim = angleOf(middle - arc.at);
        }
    };
    for (const Crawler& crawler : world.crawlers) {
        look(crawler.pos, crawlerSize(crawler, tuning), crawler.id);
    }
    for (const Bat& bat : world.bats) {
        look(bat.pos, tuning.batSize, bat.id);
    }
    return arc;
}
