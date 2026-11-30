#pragma once
#include <string>    // std::string, for ids
#include <utility>   // std::pair, for events split in two
#include <vector>    // std::vector, for decks, piles and events
#include "doctest/doctest.h"
#include "rules/Card.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"

// The starting catalog, plus made-up things for tests: a dummy with 20
// health and a husk with 3, which never move; Shield Enemy (0 Stamina: an
// enemy you choose gains 6 Guard); Double Hit (1: deal 3 damage twice); and
// Heavy Hit (2: deal 9 damage)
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

// A setup with this deck, against these enemies, with the usual health
rules::FightSetup setupWith(const std::vector<std::string>& deck,
                            const std::vector<std::string>& enemies);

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
// state: the Stamina, everyone's health and Guard, the piles, who died and
// whether it's won. The screen will follow the events the same way
void checkEventsAddUp(const rules::Fight& fight,
                      const rules::FightSetup& setup);

namespace doctest
{

// Shows a card in a failed check as its id and number, as in brace#3
template <>
struct StringMaker<rules::Card>
{
    // The card as text
    static String convert(const rules::Card& card);
};

}
