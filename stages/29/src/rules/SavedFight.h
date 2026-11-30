// A fight as the game saves it: three lines saying how it began, then its
// record.
#pragma once
#include <optional>  // std::optional, for how a fight began, and for text
                     // that isn't a save
#include <string>    // std::string, for a save as text
#include "Record.h"
#include "StarterFight.h"

namespace rules
{

// A fight as the game saves it: how it began, and its record. Its text is
// three lines that say how the fight began, then the record's text, as
// Record.h writes it:
//
//     foe bats
//     deck every_card
//     finds glowstone
//     version 4
//     data d8bfc859b594fc32
//     seed 7
//     play 0 1
//
// The foe and the deck are named as foeName() and deckName() name them, and
// "finds" is followed by the id of each of the hero's finds, or by nothing
// for none. A record's text on its own, such as the golden record's, is a
// save that doesn't say how its fight began. From Part 5's review, the
// record says the fingerprint of the data the fight was played with, on
// its "data" line, as Record.h says, which the game gives every save it
// makes, and a save made before then has none
struct SavedFight
{
    // How the fight began, or nothing if the save doesn't say
    std::optional<FightStart> start;

    // The version of the rules, the seed and the choices
    Record record;

    // The save as text, as above, every line ending with "\n". With no
    // start, it's the record's text alone
    std::string toText() const;

    // The save this text holds, or nothing if it isn't one. It reads
    // whatever toText() writes, with "\n" or "\r\n" at the ends of the
    // lines, and a record's text on its own. The three lines that say how
    // the fight began come first, all of them and in their order, or none
    static std::optional<SavedFight> fromText(const std::string& text);

    bool operator==(const SavedFight&) const = default;
};

}
