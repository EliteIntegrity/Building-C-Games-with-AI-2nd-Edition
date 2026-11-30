// The bot: a player in code. It's given only what the screen shows, a
// Sight, and gives the commands a player's keys would: a press, and the
// walking keys held. Its rules are few and named, a function each, so that
// a reader can change one and see what it does.
//
// It acts late, as a person does, and as Bot gives it: on each screen a
// tenth of a second after it came, kSwarmSteps, since a person follows what
// they're already watching closely, but on a bat's tell or swoop only a
// quarter of a second after it began, kReactionSteps, since a person is
// slow to a surprise. Otherwise the same sight always gives the same
// orders, since the bot keeps no clock and no chance of its own, and
// remembers only the screens it has yet to act on. So a run it plays is a
// record like any other, which replays to the same fingerprint.
//
// Its rules for walking, each a way to go, added up and held as the keys:
//
// 1. dodge: while a bat hangs still, or swoops at it, walk across its line;
// 2. keepClear: walk away from the crawlers close by, the nearest most;
// 3. hunt: while healthy and not crowded, walk at the nearest crawler not
//    yet well inside the pick's reach, or at a bat fluttering after its
//    swoop, so that the pick can take it;
// 4. gather: while no crawler is close, walk to the nearest spark;
// 5. homeward: far from the middle of the chamber, walk back toward it.
//
// And for the cards, the first that applies (chooseCard):
//
// 1. lean: take the upgrade it leans toward, or never one it leans from;
// 2. mend: at half health or less, take Field Dressing, or else Stout Heart;
// 3. fewest: take the upgrade it has the fewest levels of, the leftmost of
//    any that tie.
#pragma once

#include <cstdint>
#include <deque>
#include <optional>

#include "base/vec2.h"
#include "bot/sight.h"
#include "flow/commands.h"

// Which way the bot leans when the cards come, for the balance runs: toward
// an upgrade, taking it whenever it's offered, or from it, never taking it.
struct Lean {
    enum class Way : uint8_t {
        None,  // no lean: the cards are taken by the other rules
        Take,  // takes the upgrade whenever it's offered
        Shun,  // never takes the upgrade
    };
    Way way = Way::None;
    Card card = Card::quick_hands;  // the upgrade it leans toward or from
};

// What the bot does in one step: a press, if any, and the walking keys it
// holds, each -100, 0 or 100 across and down, as a player's keys give them.
struct Orders {
    std::optional<Command> press;
    int32_t across = 0;
    int32_t down = 0;

    // Says whether two orders are the same.
    bool operator==(const Orders&) const = default;
};

// Returns what the bot does on the screen it sees: on the title, it lights
// the lamp; on the cards, it takes one; on the pause screen, it goes on;
// in play, it walks by its rules; and once the run has ended, nothing.
Orders decide(const Sight& sight, const Lean& lean = Lean{});

// swarm: how many steps late the bot acts on what it's watching, the
// caver, the crawlers, the sparks and every screen, a tenth of a second at
// 120 steps a second, since a person follows what they watch closely.
inline constexpr int32_t kSwarmSteps = 12;

// reaction: how many steps late the bot meets a surprise, a bat's tell or
// its swoop, a person's reaction time of a quarter of a second.
inline constexpr int32_t kReactionSteps = 30;

// Returns a screen as the bot meets it, each creature on it once: the one
// it's watching, as it was kSwarmSteps ago, but with each bat hanging
// still or swooping there as the screen surprised showed that same bat,
// kReactionSteps ago, or not at all if that screen didn't show it or if
// there's none so old yet. So a bat's tell or swoop is met only late, but
// where the two screens disagree otherwise, the newer stands: a bat seen
// fluttering away, spent, isn't still dodged as it swooped.
Sight metLate(const Sight& watched, const Sight* surprised);

// The bot as it plays, a step at a time, acting on the screens as they
// were some steps ago, as a person would, by metLate and decide.
class Bot {
public:
    // Makes a bot that leans as lean says, and acts swarm steps late on
    // what it's watching and reaction steps late on a bat's tell or swoop.
    explicit Bot(const Lean& lean = Lean{}, int32_t swarm = kSwarmSteps,
                 int32_t reaction = kReactionSteps);

    // Takes the screen as it is now, a step after the last, and returns
    // what the bot does: what decide makes of the screens as they were, by
    // metLate, or nothing until it has seen swarm steps of them. With the
    // two the same, it acts on the screen as it was that long ago.
    Orders react(Sight now);

private:
    Lean lean_;
    int32_t swarm_ = kSwarmSteps;
    int32_t reaction_ = kReactionSteps;
    std::deque<Sight> seen_;  // the screens it's still to meet, oldest first
};

// Returns the way to walk to keep out of a bat's swoop, or none: across
// the line from a bat hanging still to the caver, where its swoop will
// come, or off the line of a bat swooping at it, on the side it's on.
// Across a line, it goes the side the other rules lean toward, as given in
// rest, or to the left of the line if they lean neither way.
Vec2 dodge(const Sight& sight, Vec2 rest);

// Returns the way to walk to keep clear of the crawlers close by: away
// from each, the nearer the harder. Bats are left out, since only a swoop
// hurts.
Vec2 keepClear(const Sight& sight);

// Returns the way to walk to hunt, or none: while the caver has more than
// half its health and few crawlers are close, at a bat fluttering nearby,
// or else at the nearest crawler not yet well inside the pick's reach, as
// its arc shows it, so that a longer reach leaves the crawlers farther off.
Vec2 hunt(const Sight& sight);

// Returns the way to walk to gather a spark, or none: while no crawler is
// close, toward the nearest spark nearby.
Vec2 gather(const Sight& sight);

// Returns the way back toward the middle of the chamber, or none: the
// farther past a distance from it, the harder, so the caver never wanders
// to the wall.
Vec2 homeward(const Sight& sight);

// Returns the walking keys that go the nearest of the eight ways the keys
// can to a way, or none for no way at all.
Orders keysFor(Vec2 way);

// Returns the place of the card to take, 0 to 2 from the left, by the card
// rules above.
int32_t chooseCard(const Sight& sight, const Lean& lean = Lean{});
