// The record of a fight: its rules version, its seed and its choices,
// which it writes and reads as text, and replays.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for the seed and the
                     // data's fingerprint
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
// which no old record has, and for Chapter 16, whose runs fight ordinary
// fights and whose choices are new too. From Chapter 16, a run's record
// holds the data's fingerprint as well, the version's other part, so a save
// made before a card was retuned says so too. It's 3 from Chapter 22's
// review, since the camp now refuses a trim at full Light, which it once
// allowed, and a cache with no find left gives silver, so an older run's
// choices could replay differently. It's 4 from Chapter 27's first balance
// round, since the cold takes health from turn COLD_TURN of a fight, as
// Fight.h says. An older record is set aside, never replayed. From Part 5's
// review, a fight's record holds the data's fingerprint too, which changes
// how it's written but not how any fight plays, so it stays 4: a fight's
// record made before then says so by having no fingerprint. From Chapter
// 31, a run that packs nothing plays just as it did, and packing is a new
// choice, which no old record has, so it stays 4
constexpr int RULES_VERSION = 4;

// A fight, or from Chapter 16 a run, as the version of the rules it was
// played with, its seed and its choices, which make the same fight or run
// again from the same setup. A replay, a saved game and a bug report are
// all one of these
struct Record
{
    int version = RULES_VERSION;
    std::uint32_t seed = 0;
    std::vector<Choice> choices;   // in the order they were made

    // From Chapter 16: whether it's a run's record, rather than a fight's
    bool run = false;

    // From Chapter 16, for a run's record: the fingerprint of the data the
    // run was played with, as content hands it over, which Run.h's replay()
    // goes by, as it does by the version. From Part 5's review, a fight's
    // record holds the fingerprint of the data its fight was played with
    // too, which whoever replays it goes by, as the runner does, since a
    // Fight isn't told its data's. 0 for a fight's record that says nothing
    // of its data, as one made before then doesn't, which is never
    // replayed with data, since nothing says what it would replay to
    std::uint64_t fingerprint = 0;

    // The record as text, a line each, every line ending with "\n": first
    // "version 1" and "seed 42", with the record's numbers, and then a line
    // for each choice: "end" to end the turn, "play 3 0" to play the card at
    // place 3 in the hand at the enemy at place 0, and "play 1" to play the
    // card at place 1 with NO_TARGET. From Chapter 14, each of the dev
    // screen's commands has a line of its own: "give heavy_hammer" to give
    // the hero the card with that id, "health 20" to set the hero's health
    // to 20, and "health 5 0" to set the health of the enemy at place 0 to 5.
    //
    // From Chapter 16, a run's record says it's a run's on its first line,
    // "run", and its fingerprint, as 16 hexadecimal digits in lower case,
    // after its version, so it starts "run", "version 2", "data
    // 0123456789abcdef" and "seed 42". A fight's record has no "run" line.
    // From Part 5's review, a fight's record with a fingerprint has its
    // "data" line too, after its version, so it starts "version 4", "data
    // 0123456789abcdef" and "seed 42"; one whose fingerprint is 0 has none.
    // Each of a run's choices has a line of its own, with each place
    // counted from 0: "path 2" to go down to the place in column 2; "take 1"
    // to take the card at place 1 among those offered, and "skip" to take
    // none; "camp rest", "camp mend 3", to mend the card at place 3 in the
    // deck, and "camp trim"; "buy card 2" and "buy find 1" to buy the card
    // at place 2 or the find at place 1 among a trader's, "leave 4" to pay
    // to leave the card at place 4 in the deck behind, and "move on" to
    // leave the trader; and "option 1" to take the discovery's option at
    // place 1, or "option 1 4" to take it with the card at place 4 in the
    // deck. From Chapter 31, "pack 1" packs the card at place 1 among those
    // offered. A run's fights' choices have the lines a fight's have
    std::string toText() const;

    // The record this text holds, or nothing if it isn't a record's text.
    // It reads whatever toText() writes, with "\n" or "\r\n" at the ends of
    // the lines, and gives back the same record, for choices made with
    // Choice::endTurn() and Choice::play(), and from Chapter 14,
    // Choice::giveCard() and Choice::setHealth(). A "give" line has one word
    // after it, the card's id, whatever that word is, so the id reads back
    // when it's one word, with no spaces, tabs or line ends in it, as every
    // id in the data is. From Chapter 16, it reads a run's record too, and
    // its choices, made with the run's factories in Choice.h, from Chapter
    // 31 Choice::packCard() among them. A run's
    // record starts with its four lines, "run", "version", "data" and
    // "seed", all of them and in that order, and a "data" line has exactly
    // 16 hexadecimal digits after it, in either case. A fight's record
    // starts with its two, "version" and "seed", and has no "run" line;
    // from Part 5's review, it may have a "data" line between them, read as
    // a run's is, and without one its fingerprint is 0. Either may hold any
    // choice's line, though a fight allows none of a run's
    static std::optional<Record> fromText(const std::string& text);

    bool operator==(const Record&) const = default;
};

// Makes a record's choices, in order, in a fight just started from a setup
// with the record's seed. Returns false, and changes nothing, if the record
// is from another version of the rules or has another seed, if from
// Chapter 16 it's a run's record, or if the fight has made a choice
// already. Otherwise it makes the choices until the fight refuses one, and
// returns whether it allowed them all. A run's record replays in a run, as
// Run.h says. From Part 5's review, it doesn't go by the record's
// fingerprint, since a Fight isn't told its data's: whoever made the
// fight's setup from the data checks it first, as the runner does
bool replay(Fight& fight, const Record& record);

}
