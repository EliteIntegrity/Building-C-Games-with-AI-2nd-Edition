// A record, which replays, saves and bug reports all are: the rules' version,
// the seed and every choice, written as text and read back
#pragma once
#include <cstdint>   // std::uint32_t, for the seed
#include <string>    // std::string, for the text
#include <vector>    // std::vector, for the choices
#include "Choice.h"

namespace rules
{

// The rules' version. It goes up when a change means old records no
// longer play out the same, and then the golden records are made again.
// It went to 2 in Chapter 27, when the discard pile came to be shuffled
// back only as a turn's cards are drawn, and a fight stopped repeating the
// one just before it
constexpr int RULES_VERSION = 2;

// Everything needed to play a fight again: the rules' version, the seed
// and every choice. Replays, saves and bug reports are all records
struct Record
{
    int version = RULES_VERSION;
    std::uint32_t seed = 0;
    std::vector<Choice> choices;
    bool run = false;   // a whole run's record, rather than one fight's
};

// Writes a record as text, one line to a choice. A fight's record looks
// like this, where the last two lines are dev commands:
//
//     record 1 seed 42
//     play 0 0
//     play 2
//     end
//     dev give pick_swing
//     dev health 20
//
// A run's record says so on its first line, and has the run's choices
// among its fights':
//
//     record 1 seed 42 run
//     path 2
//     play 0 0
//     end
//     pick 1
//     path 7
//     rest
//
// The run's other choices are written skip, trim, mend 3, remove 3,
// buy card 0, buy find 1 and leave
std::string toText(const Record& record);

// Reads a record written by toText(). Returns false, and leaves the record
// alone, if the text isn't one
bool fromText(const std::string& text, Record& record);

}
