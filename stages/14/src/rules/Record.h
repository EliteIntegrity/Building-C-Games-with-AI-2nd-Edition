#pragma once
#include <cstdint>   // std::uint32_t, for the seed
#include <optional>  // std::optional, for text that isn't a record
#include <string>    // std::string, for a record as text
#include <vector>    // std::vector, for the choices
#include "Choice.h"
#include "Fight.h"

namespace rules
{

// The version of the rules. It goes up with every change that could make an
// old record play differently, so that an old save says so instead of going
// wrong. It's 2 from Chapter 11, whose Dark's extra damage changes a fight
// that reaches the Dark. Chapter 12's plans make the very moves the
// patterns made before, so it stays 2, and so it does for Chapter 14, whose
// parts only explain the numbers and whose dev commands are new choices,
// which no old record has. The data's fingerprint joins the record with the
// run's record, in Chapter 16
constexpr int RULES_VERSION = 2;

// A fight as the version of the rules it was played with, its seed and its
// choices, which make the same fight again from the same setup. A replay, a
// saved game and a bug report are all one of these
struct Record
{
    int version = RULES_VERSION;
    std::uint32_t seed = 0;
    std::vector<Choice> choices;   // in the order they were made

    // The record as text, a line each, every line ending with "\n": first
    // "version 1" and "seed 42", with the record's numbers, and then a line
    // for each choice: "end" to end the turn, "play 3 0" to play the card at
    // place 3 in the hand at the enemy at place 0, and "play 1" to play the
    // card at place 1 with NO_TARGET. From Chapter 14, each of the dev
    // screen's commands has a line of its own: "give heavy_hammer" to give
    // the hero the card with that id, "health 20" to set the hero's health
    // to 20, and "health 5 0" to set the health of the enemy at place 0 to 5
    std::string toText() const;

    // The record this text holds, or nothing if it isn't a record's text.
    // It reads whatever toText() writes, with "\n" or "\r\n" at the ends of
    // the lines, and gives back the same record, for choices made with
    // Choice::endTurn() and Choice::play(), and from Chapter 14,
    // Choice::giveCard() and Choice::setHealth(). A "give" line has one word
    // after it, the card's id, whatever that word is, so the id reads back
    // when it's one word, with no spaces, tabs or line ends in it, as every
    // id in the data is
    static std::optional<Record> fromText(const std::string& text);

    bool operator==(const Record&) const = default;
};

// Makes a record's choices, in order, in a fight just started from a setup
// with the record's seed. Returns false, and changes nothing, if the record
// is from another version of the rules or has another seed, or if the fight
// has made a choice already. Otherwise it makes the choices until the fight
// refuses one, and returns whether it allowed them all
bool replay(Fight& fight, const Record& record);

}
