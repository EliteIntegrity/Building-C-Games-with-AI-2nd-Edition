// The bot's rules: how it walks, from what the screen shows, and which card
// it takes. Each rule is a function of its own, with its numbers beside it,
// and decide() puts them together.
#include "bot/bot.h"

#include <cstddef>
#include <utility>

namespace {

// dodge: how far off a bat hanging still may be for the bot to walk across
// its line, which takes in any bat on the screen whose swoop could reach.
constexpr float kDodgeRange = 240.0f;

// dodge: how much room the bot wants between its edge and a swooping bat's
// as the bat passes, beyond their touching.
constexpr float kSwoopRoom = 10.0f;

// dodge: how much more the way across a bat's line counts than the rest of
// the rules' way together, so that the bot crosses the line, but on the
// side the rest lean toward.
constexpr float kDodgeWeight = 3.0f;

// keepClear: how near a crawler must be, middle to middle, to be walked
// away from.
constexpr float kClearRange = 110.0f;

// hunt and gather: how near a crawler's edge must be to the caver's middle
// to count as close.
constexpr float kClose = 50.0f;

// hunt: how many close crawlers make a crowd, which the bot doesn't walk
// into.
constexpr int32_t kCrowd = 4;

// hunt: how near a fluttering bat must be to step in at it.
constexpr float kStepIn = 90.0f;

// hunt: how far inside the pick's reach, as its arc shows it, a crawler's
// edge must already be to need no walking at, which is 22 pixels at the
// starting reach of 32, and how far off it can be to be hunted at all.
constexpr float kReachRoom = 10.0f;
constexpr float kHuntRange = 200.0f;

// gather: how near the nearest crawler's edge may be for the bot still to
// go for a spark, how near the spark must be, and how much it counts
// beside the rest of the way.
constexpr float kGatherClear = 45.0f;
constexpr float kGatherRange = 260.0f;
constexpr float kGatherWeight = 0.6f;

// homeward: how far from the middle the caver may go before it's drawn
// back, how far past that it's drawn back by one more, and how hard.
constexpr float kHome = 500.0f;
constexpr float kHomeSpan = 220.0f;
constexpr float kHomeWeight = 1.5f;

// keysFor: a way counts across, or down, once it leans more than this far
// that way, for a way of length 1: the sine of 22.5 degrees, half of the
// eighth of a turn between two ways the keys can go.
constexpr float kKeyLean = 0.38268343f;

// Says whether a creature is a crawler, Pale or Elder.
bool isCrawler(const Seen& seen) { return seen.shape != Shape::Bat; }

// Says whether a creature is a bat in its turn, hanging still or swooping,
// which a person meets as a surprise.
bool inItsTurn(const Seen& seen) {
    return seen.shape == Shape::Bat &&
           (seen.wings == Wings::Hanging || seen.wings == Wings::Swooping);
}

// Returns a creature's sighting on a screen, by its id, or nothing if the
// screen doesn't show it, or if there's no screen.
const Seen* sightingOf(const Sight* sight, int32_t id) {
    if (!sight) {
        return nullptr;
    }
    for (const Seen& seen : sight->creatures) {
        if (seen.id == id) {
            return &seen;
        }
    }
    return nullptr;
}

// Returns how far a creature's edge is from the caver's middle.
float gapTo(const Seen& seen, Vec2 caver) {
    return distance(seen.at, caver) - seen.size;
}

// Returns the side of a line, given by its way, that the rest of the
// rules' way leans toward, or its left if it leans neither way.
Vec2 sideOf(Vec2 way, Vec2 rest) {
    const Vec2 side = perp(way);
    return dot(side, rest) < 0.0f ? -side : side;
}

// Says whether the caver has more than half its health.
bool healthy(const Sight& sight) {
    return sight.health * 2 > sight.mostHealth;
}

// Returns the way the rules other than dodge go together.
Vec2 restOf(const Sight& sight) {
    Vec2 way = keepClear(sight);
    const Vec2 prey = hunt(sight);
    if (lengthSq(prey) > 0.0f) {
        way = prey;
    }
    way += gather(sight);
    way += homeward(sight);
    return way;
}

} // namespace

// Returns what the bot does on the screen it sees.
Orders decide(const Sight& sight, const Lean& lean) {
    Orders orders;
    switch (sight.screen) {
    case Screen::Title:
    case Screen::Paused:
        orders.press = Command::Confirm;
        return orders;
    case Screen::Cards:
        orders.press = static_cast<Command>(
            static_cast<int32_t>(Command::Card1) + chooseCard(sight, lean));
        return orders;
    case Screen::End:
        return orders;
    case Screen::Play:
        break;
    }
    Vec2 way = restOf(sight);
    const Vec2 aside = dodge(sight, way);
    if (lengthSq(aside) > 0.0f) {
        way = aside * kDodgeWeight + normalized(way);
    }
    return keysFor(way);
}

// Makes a bot that leans as lean says, and acts swarm steps late on what
// it's watching and reaction steps late on a bat's turn.
Bot::Bot(const Lean& lean, int32_t swarm, int32_t reaction)
    : lean_(lean), swarm_(swarm), reaction_(reaction) {}

// Returns what the bot does on the screens as they were, swarm steps ago
// and, for a bat's tell or swoop, reaction steps ago, or nothing until it
// has seen swarm steps of them.
Orders Bot::react(Sight now) {
    seen_.push_back(std::move(now));
    const int32_t keep = (swarm_ > reaction_ ? swarm_ : reaction_) + 1;
    if (static_cast<int32_t>(seen_.size()) > keep) {
        seen_.pop_front();
    }
    const int32_t newest = static_cast<int32_t>(seen_.size()) - 1;
    if (newest < swarm_) {
        return Orders{};
    }
    const Sight& watched = seen_[static_cast<size_t>(newest - swarm_)];
    if (swarm_ == reaction_) {
        return decide(watched, lean_);
    }
    const Sight* surprised =
        newest >= reaction_ ? &seen_[static_cast<size_t>(newest - reaction_)]
                            : nullptr;
    return decide(metLate(watched, surprised), lean_);
}

// Returns a screen as the bot meets it, with each creature once: as it is
// on the screen it's watching, but for a bat in its turn there, which it
// meets only as the screen that surprised it showed that bat, if at all.
Sight metLate(const Sight& watched, const Sight* surprised) {
    Sight sight = watched;
    sight.creatures.clear();
    for (const Seen& seen : watched.creatures) {
        if (!inItsTurn(seen)) {
            sight.creatures.push_back(seen);
        } else if (const Seen* older = sightingOf(surprised, seen.id)) {
            sight.creatures.push_back(*older);
        }
    }
    return sight;
}

// Returns the way to walk to keep out of a bat's swoop, or none.
Vec2 dodge(const Sight& sight, Vec2 rest) {
    for (const Seen& bat : sight.creatures) {
        if (bat.wings == Wings::Hanging) {
            // Its swoop will come through where the caver stands as it
            // begins, so the bot walks across the line it will take.
            const Vec2 line = sight.caver - bat.at;
            if (lengthSq(line) > kDodgeRange * kDodgeRange ||
                lengthSq(line) <= 0.0f) {
                continue;
            }
            return sideOf(normalized(line), rest);
        }
        if (bat.wings != Wings::Swooping) {
            continue;
        }
        const Vec2 from = sight.caver - bat.at;
        const float touch = sight.caverSize + bat.size;
        const float ahead = dot(from, bat.way);
        const float off = dot(from, perp(bat.way));
        if (ahead < -touch || off > touch + kSwoopRoom ||
            off < -(touch + kSwoopRoom)) {
            continue;
        }
        if (off > 0.0f) {
            return perp(bat.way);
        }
        if (off < 0.0f) {
            return -perp(bat.way);
        }
        return sideOf(bat.way, rest);
    }
    return Vec2{};
}

// Returns the way to walk to keep clear of the crawlers close by.
Vec2 keepClear(const Sight& sight) {
    Vec2 away;
    for (const Seen& seen : sight.creatures) {
        if (!isCrawler(seen)) {
            continue;
        }
        const Vec2 from = sight.caver - seen.at;
        const float apart = length(from);
        if (apart >= kClearRange || apart <= 0.0f) {
            continue;
        }
        const float near = (kClearRange - apart) / kClearRange;
        away += from * (near * near / apart);
    }
    return away;
}

// Returns the way to walk to hunt, or none.
Vec2 hunt(const Sight& sight) {
    if (!healthy(sight)) {
        return Vec2{};
    }
    int32_t close = 0;
    const Seen* prey = nullptr;
    float preyGap = kHuntRange;
    const Seen* bat = nullptr;
    float batGap = kStepIn;
    const float inReach = sight.reach - kReachRoom;
    for (const Seen& seen : sight.creatures) {
        const float gap = gapTo(seen, sight.caver);
        if (!isCrawler(seen)) {
            if (seen.wings == Wings::Fluttering && gap < batGap) {
                bat = &seen;
                batGap = gap;
            }
            continue;
        }
        close += gap < kClose ? 1 : 0;
        if (gap > inReach && gap < preyGap) {
            prey = &seen;
            preyGap = gap;
        }
    }
    if (close >= kCrowd) {
        return Vec2{};
    }
    if (bat) {
        return normalized(bat->at - sight.caver);
    }
    if (prey) {
        return normalized(prey->at - sight.caver);
    }
    return Vec2{};
}

// Returns the way to walk to gather a spark, or none.
Vec2 gather(const Sight& sight) {
    for (const Seen& seen : sight.creatures) {
        if (isCrawler(seen) && gapTo(seen, sight.caver) <= kGatherClear) {
            return Vec2{};
        }
    }
    const SeenSpark* nearest = nullptr;
    float best = kGatherRange * kGatherRange;
    for (const SeenSpark& spark : sight.sparks) {
        const float apart = distanceSq(spark.at, sight.caver);
        if (apart < best) {
            best = apart;
            nearest = &spark;
        }
    }
    if (!nearest) {
        return Vec2{};
    }
    return normalized(nearest->at - sight.caver) * kGatherWeight;
}

// Returns the way back toward the middle of the chamber, or none.
Vec2 homeward(const Sight& sight) {
    const float out = length(sight.caver);
    if (out <= kHome) {
        return Vec2{};
    }
    return sight.caver * (-1.0f / out) *
           ((out - kHome) / kHomeSpan * kHomeWeight);
}

// Returns the walking keys that go nearest to a way.
Orders keysFor(Vec2 way) {
    Orders orders;
    if (lengthSq(way) <= 0.0f) {
        return orders;
    }
    const Vec2 unit = normalized(way);
    orders.across = unit.x > kKeyLean ? 100 : unit.x < -kKeyLean ? -100 : 0;
    orders.down = unit.y > kKeyLean ? 100 : unit.y < -kKeyLean ? -100 : 0;
    return orders;
}

// Returns the place of the card to take.
int32_t chooseCard(const Sight& sight, const Lean& lean) {
    const auto& cards = sight.cards;
    bool allowed[3] = {true, true, true};
    for (size_t i = 0; i < cards.size(); ++i) {
        if (lean.way == Lean::Way::Take && cards[i] == lean.card) {
            return static_cast<int32_t>(i);
        }
        allowed[i] = !(lean.way == Lean::Way::Shun && cards[i] == lean.card);
    }
    if (!healthy(sight)) {
        for (Card mend : {Card::field_dressing, Card::stout_heart}) {
            for (size_t i = 0; i < cards.size(); ++i) {
                if (allowed[i] && cards[i] == mend) {
                    return static_cast<int32_t>(i);
                }
            }
        }
    }
    int32_t best = -1;
    for (size_t i = 0; i < cards.size(); ++i) {
        const auto levels = [&](size_t at) {
            return sight.taken[static_cast<size_t>(cards[at])];
        };
        if (allowed[i] &&
            (best < 0 || levels(i) < levels(static_cast<size_t>(best)))) {
            best = static_cast<int32_t>(i);
        }
    }
    return best < 0 ? 0 : best;
}
