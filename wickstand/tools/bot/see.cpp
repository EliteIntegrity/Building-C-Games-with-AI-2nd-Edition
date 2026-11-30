// Makes what the bot sees from the flow: only what the screen would show a
// player, as the look draws it, worked out from the world the look draws
// from by flow/shown.h, the same arithmetic the look draws by, with nothing
// more of the world passed on.
#include "bot/see.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "flow/arc.h"
#include "flow/layout.h"
#include "rules/run.h"

namespace {

// The cards name the rules' upgrades, one for one and in the same order.
static_assert(kCardNames == kUpgradeCount);
static_assert(static_cast<int32_t>(Card::field_dressing) ==
              static_cast<int32_t>(Upgrade::field_dressing));
static_assert(static_cast<int32_t>(Card::stout_heart) ==
              static_cast<int32_t>(Upgrade::stout_heart));

// Returns where a creature was last seen, on the last sight, or nothing if
// it wasn't.
const Seen* lastSeen(const Sight* last, int32_t id) {
    if (!last) {
        return nullptr;
    }
    for (const Seen& seen : last->creatures) {
        if (seen.id == id) {
            return &seen;
        }
    }
    return nullptr;
}

// Adds what shows of a creature to a sight: itself, as seen, or where it
// was last seen while its eyes are shut in a blink, or nothing.
void addGlimpse(Sight& sight, Glimpse glimpse, const Seen& seen,
                const Sight* last) {
    if (glimpse == Glimpse::Seen) {
        sight.creatures.push_back(seen);
    } else if (glimpse == Glimpse::Shut) {
        if (const Seen* before = lastSeen(last, seen.id)) {
            sight.creatures.push_back(*before);
        }
    }
}

// Returns how much of a hanging bat's ring is left to close, from 1 as its
// tell begins to 0 as it swoops.
float ringLeft(const Bat& bat, const Tuning& tuning) {
    const float steps = std::max(
        1.0f, tuning.tellSeconds * static_cast<float>(kStepsPerSecond));
    return std::clamp(static_cast<float>(bat.left) / steps, 0.0f, 1.0f);
}

// Returns what a bat is seen doing, by what it's doing.
Wings wingsOf(BatMove move) {
    switch (move) {
    case BatMove::Tell:
        return Wings::Hanging;
    case BatMove::Swoop:
        return Wings::Swooping;
    case BatMove::Spent:
        return Wings::Fluttering;
    default:
        return Wings::Flying;
    }
}

// Returns what the screen shows of a bat: where it is, and what it's seen
// doing, with the way its streak points as it swoops, and how much of its
// ring is left to close as it hangs.
Seen seenBat(const Bat& bat, const World& world, const Tuning& tuning) {
    Seen seen;
    seen.id = bat.id;
    seen.shape = Shape::Bat;
    seen.at = bat.pos;
    seen.size = tuning.batSize;
    seen.wings = wingsOf(bat.move);
    if (seen.wings == Wings::Swooping) {
        seen.way = normalized(bat.vel);
        if (lengthSq(seen.way) < 0.5f) {
            seen.way = normalized(world.caver.pos - bat.pos);
        }
    }
    if (seen.wings == Wings::Hanging) {
        seen.ring = ringLeft(bat, tuning);
    }
    return seen;
}

} // namespace

// Returns what the screen shows of the flow.
Sight see(const Flow& flow, const Sight* last) {
    Screen screen = Screen::Play;
    const Phase phase = flow.run().phase();
    if (flow.paused()) {
        screen = Screen::Paused;
    } else if (flow.choosing()) {
        screen = Screen::Cards;
    } else if (phase == Phase::Title) {
        screen = Screen::Title;
    } else if (phase == Phase::Falling || phase == Phase::Over ||
               phase == Phase::Won) {
        screen = Screen::End;
    }
    const World& world = flow.run().world();
    const Drawn drawn =
        leastDrawn(world, lampOf(flow.run()), flow.steps());
    Sight sight = seeWorld(world, flow.tuning(), screen, drawn, last);
    if (screen == Screen::Cards) {
        const Offer offer = *flow.run().offer();
        for (size_t i = 0; i < offer.size(); ++i) {
            sight.cards[i] = static_cast<Card>(offer[i]);
        }
    }
    return sight;
}

// Returns what the screen shows of a world in play, on a screen.
Sight seeWorld(const World& world, const Tuning& tuning, Screen screen,
               const Drawn& drawn, const Sight* last) {
    Sight sight;
    sight.screen = screen;
    sight.caver = world.caver.pos;
    sight.caverSize = tuning.caverSize;
    sight.health = static_cast<int32_t>(std::ceil(world.caver.health));
    sight.mostHealth = static_cast<int32_t>(std::ceil(world.caver.maxHealth));
    sight.light = drawn.light;
    if (screen != Screen::Title && screen != Screen::End) {
        sight.reach = pickArc(world, tuning).reach;
    }
    // Room for everything at once, since a sight is made every frame.
    sight.creatures.reserve(world.crawlers.size() + world.bats.size());
    sight.sparks.reserve(world.sparks.size());
    for (const Crawler& crawler : world.crawlers) {
        Seen seen;
        seen.id = crawler.id;
        const bool elder = crawler.kind == CreatureKind::ElderCrawler;
        seen.shape = elder ? Shape::Elder : Shape::Pale;
        seen.at = crawler.pos;
        seen.size = elder ? tuning.elderSize : tuning.paleSize;
        addGlimpse(sight, glimpseOf(drawn, crawler.pos, crawler.id), seen,
                   last);
    }
    for (const Bat& bat : world.bats) {
        if (bat.move == BatMove::Tell) {
            const float across = tellAcross(ringLeft(bat, tuning));
            if (ringShows(drawn, tellMiddle(bat), across)) {
                sight.creatures.push_back(seenBat(bat, world, tuning));
            }
            continue;
        }
        addGlimpse(sight, glimpseOf(drawn, bat.pos, bat.id),
                   seenBat(bat, world, tuning), last);
    }
    for (const Spark& spark : world.sparks) {
        if (onTheView(drawn, spark.pos)) {
            sight.sparks.push_back({spark.pos, spark.worth > 1});
        }
    }
    if (screen == Screen::Cards) {
        for (size_t i = 0; i < world.upgrades.size(); ++i) {
            sight.taken[i] = world.upgrades[i];
        }
    }
    return sight;
}

// Returns what the screen shows of a world in play, as the bot sees it
// with the lamp on the caver, at the run's first step.
Sight seeWorld(const World& world, const Tuning& tuning, Screen screen) {
    return seeWorld(world, tuning, screen,
                    leastDrawn(world, world.caver.pos, 0));
}
