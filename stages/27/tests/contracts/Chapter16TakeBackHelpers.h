// The helpers for Chapter 16's tests of taking a card back: a fight as
// a take-back must put it back, and the checks of one.
#pragma once
#include <cstdint>   // std::uint64_t, for a fight's hash
#include <string>    // std::string, for ids, reasons and fights described
#include <vector>    // std::vector, for decks, events and choices
#include "rules/Card.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/View.h"

// The helpers for Chapter 16's tests of taking a card back, in
// Chapter16TakeBackTests.cpp. They're in a namespace of their own, so no
// other chapter's helpers can clash with their names
namespace takeback
{

// A fight as a take-back must put it back: its state, as describe() gives
// it, its View, its events, its choices and its hash
struct Kept
{
    std::string state;
    rules::FightView view;
    std::vector<rules::Event> events;
    std::vector<rules::Choice> choices;
    std::uint64_t hash = 0;
};

// The fight as it is now
Kept keep(const rules::Fight& fight);

// Whether two lists of events are the same in every field of every event
bool sameEvents(const std::vector<rules::Event>& a,
                const std::vector<rules::Event>& b);

// Checks that the fight is just as it was when it was kept
void checkAsKept(const rules::Fight& fight, const Kept& kept);

// Takes back the last choice, which the fight must allow, with no reason
// against it
void takeBackLast(rules::Fight& fight);

// Makes a choice the fight must allow, takes it back, and checks that the
// fight is just as it was before it. Returns the events the choice made
std::vector<rules::Event> tryOut(rules::Fight& fight,
                                 const rules::Choice& choice);

// Checks that the fight won't take its last choice back, for this reason,
// naming this card, in these words, and that asking changes nothing
void checkRefused(rules::Fight& fight, rules::TakeBackReason reason,
                  const rules::Card& card, const std::string& text);

// Checks that no choice made since the turn started stands, so nothing can
// be taken back, in the words "Nothing has been played this turn."
void checkNothingThisTurn(rules::Fight& fight);

// Checks that the fight is over, so nothing can be taken back, in the words
// "The fight is over."
void checkOver(rules::Fight& fight);

// A deck of this card and then five Braces, numbered 0 to 5, so the first
// hand is the card and four Braces, and the draw pile holds one Brace
std::vector<std::string> cardThenBraces(const std::string& id);

// The hash as 16 hexadecimal digits, as the golden records keep it
std::string hexOf(std::uint64_t hash);

}
