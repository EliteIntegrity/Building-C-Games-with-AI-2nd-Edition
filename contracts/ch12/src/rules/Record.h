#pragma once
#include <cstdint>   // std::uint32_t, for the seed
#include <string>    // std::string, for the text
#include <vector>    // std::vector, for the choices
#include "Choice.h"

namespace rules
{

// The rules' version. It goes up when a change means old records no
// longer play out the same, and then the golden records are made again
constexpr int RULES_VERSION = 1;

// Everything needed to play a fight again: the rules' version, the seed
// and every choice. Replays, saves and bug reports are all records
struct Record
{
    int version = RULES_VERSION;
    std::uint32_t seed = 0;
    std::vector<Choice> choices;
};

// Writes a record as text, one line to a choice, like this:
//
//     record 1 seed 42
//     play 0 0
//     play 2
//     end
std::string toText(const Record& record);

// Reads a record written by toText(). Returns false, and leaves the record
// alone, if the text isn't one
bool fromText(const std::string& text, Record& record);

}
