// The helpers every chapter's tests share: the test catalog, the first
// fight, a simple player, and events, parts and records as text.
#pragma once
#include <cstdint>   // std::uint32_t, for the first fight's seed
#include <string>    // std::string, for ids
#include <utility>   // std::pair, for events split in two
#include <vector>    // std::vector, for decks, piles and events
#include "doctest/doctest.h"
#include "rules/Card.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/Part.h"
#include "rules/Record.h"
#include "rules/Status.h"
#include "DataHelpers.h"

// The real data's catalog, as starterCatalog() gives it, plus made-up
// things for tests.
//
// The enemies: a dummy with 20 health and a husk with 3, which never move; a
// brute with 30, whose one move, Smash, deals 10 damage to the hero and then
// gives the brute 5 Guard; and a moth with 8, which makes Dive (an Attack:
// the Light drops by 1, then 4 damage to the hero) and Dust (a Trick: the
// Light drops by 2), in turn.
//
// The cards, with their costs: Shield Enemy (0: an enemy you choose gains 6
// Guard); Double Hit (1: deal 3 damage twice); Heavy Hit (2: deal 9
// damage); Sweep (1: deal 4 damage to every enemy); Wild Throw (0: deal 3
// damage to a random enemy, twice); Rummage (0: draw 2 cards); Second Wind
// (0: gain 2 Stamina); Brighten (0: gain 3 Light); Snuff (0: lose 2 Light);
// Blackout (0: set the Light to 0); Floodlight (0: set it to 10); and
// Backfire (0: deal 10 damage to yourself, then gain 4 Guard)
rules::Catalog testCatalog();

// The last event of this kind, or nullptr if there hasn't been one
const rules::Event* lastEvent(const rules::Fight& fight,
                              rules::EventKind kind);

// A deck of this many copies of one card
std::vector<std::string> copies(const std::string& id, int count);

// A deck of 12. Its first hand is Pick Swing, Brace, Pick Swing, Brace and
// Pick Swing, numbered 0 to 4, and its second is Brace, Brace, Pick Swing,
// Pick Swing and Brace
std::vector<std::string> mixedDeck();

// A setup with this deck, against these enemies, with the usual health and
// Light. It keeps the deck's order: shuffleDeck is off, so the deck is drawn
// in its order, from the first
rules::FightSetup setupWith(const std::vector<std::string>& deck,
                            const std::vector<std::string>& enemies);

// The seed of the first fight
constexpr std::uint32_t FIRST_FIGHT_SEED = 7;

// The first real fight: the starting deck, as starterDeck() gives it,
// shuffled, against a Pale Crawler, with 50 health, the Light at 6 and the
// seed FIRST_FIGHT_SEED
rules::FightSetup firstFight();

// Plays the fight to its end the simplest way: it plays the first card in
// the hand that it can, at the first living enemy if the card needs a
// target, and ends the turn when it can play none. It gives up after 1,000
// choices, so a fight that never ends can't hang the tests
void playSimply(rules::Fight& fight);

// A record of the fight so far: this version of the rules, the fight's seed
// and every choice it allowed
rules::Record recordOf(const rules::Fight& fight);

// The ids of the cards in a pile, in order
std::vector<std::string> idsOf(const std::vector<rules::Card>& pile);

// Whether the fight refuses the choice, and leaves its state, its events and
// its choices just as they were
bool refuses(rules::Fight& fight, const rules::Choice& choice);

// Makes a choice that the fight must allow, and returns the events it made
std::vector<rules::Event> choose(rules::Fight& fight,
                                 const rules::Choice& choice);

// The kinds of these events, in order
std::vector<rules::EventKind> kindsOf(const std::vector<rules::Event>& events);

// The amounts of the events of this kind, in order
std::vector<int> amountsOf(const std::vector<rules::Event>& events,
                           rules::EventKind kind);

// The cards of the events of this kind, in order
std::vector<rules::Card> cardsOf(const std::vector<rules::Event>& events,
                                 rules::EventKind kind);

// The events before the first one of this kind, and the rest
std::pair<std::vector<rules::Event>, std::vector<rules::Event>> splitAt(
    const std::vector<rules::Event>& events, rules::EventKind kind);

// Checks that the fight's events, followed from its setup, add up to its
// state: the Stamina, the Light, everyone's health, Guard and statuses, the
// piles, the Gear in play, who died, which finds broke, and whether it's won
// or lost. It checks too that each card added has the next number, and
// that no one has more health than their most. From Chapter 12, it checks
// that each enemy called in arrives at the right-hand end, and that no more
// than MOST_ENEMIES are ever alive. From Chapter 14, it checks each event's
// parts, as checkEventParts() in PartCheck.h does, and follows HealthSet.
// After a Shuffled event, the events can't say the draw pile's order, so
// only what it holds is checked. The screen will follow the events the same
// way. It's in EventCheck.cpp
void checkEventsAddUp(const rules::Fight& fight,
                      const rules::FightSetup& setup);

// From Chapter 14: a Base part of this amount, to compare a number's with
rules::Part basePart(int amount);

// From Chapter 14: a Status part for this status, of this amount
rules::Part statusPart(rules::Status status, int amount);

// From Chapter 14: the Dark's part, DARK_EXTRA_DAMAGE
rules::Part darkPart();

// From Chapter 14: a Perk part of this amount, from the find or the Gear
// card with this id
rules::Part perkPart(const std::string& id, int amount);

// From Chapter 14: a Floor part of this amount
rules::Part floorPart(int amount);

// From Chapter 14: a number's parts as short text, so a check's failure is
// easy to read: each part, with ", " between them, as in "base 5, might 2,
// shaken -2, exposed 2, dark 2, perk night_eyes 2, floor 1", where a Status
// part is its status's name and its amount, and a Perk part says its id
std::string partsText(const std::vector<rules::Part>& parts);

namespace doctest
{

// Shows a card in a failed check as its id and number, as in brace#3
template <>
struct StringMaker<rules::Card>
{
    // The card as text
    static String convert(const rules::Card& card);
};

// Shows an intention in a failed check: what shows of the move, with how
// many times an attack's hit lands, its parts and the move's id from Chapter
// 14, and whether it acts, as in {attack 6 x2 [base 6] lash, acts}, {guard
// 14 [base 14] burrow, acts}, {guard, acts}, {acts} or {}
template <>
struct StringMaker<rules::Intention>
{
    // The intention as text
    static String convert(const rules::Intention& intention);
};

// Shows a number's parts in a failed check, from Chapter 14, as
// partsText() writes them, in square brackets, as in [base 3, might 2]
template <>
struct StringMaker<std::vector<rules::Part>>
{
    // The parts as text
    static String convert(const std::vector<rules::Part>& parts);
};

}
