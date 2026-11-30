// A run played by the bot, from Chapter 26, as a batch plays each one: to
// its end, or until it's stopped, as docs/BOT.md says.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for the seed and
                     // the hash
#include <string>    // std::string, for why a run was stopped
#include "bot/Bot.h"
#include "content/Load.h"
#include "rules/Record.h"

namespace runner
{

// How a run the bot played ended, as runs.txt names it
enum class End
{
    Won,       // won, with the boss beaten
    Lost,      // lost, with the hero's health at 0
    Stuck,     // stopped with no legal Choice
    Endless,   // stopped in a fight past bot::MOST_TURNS turns, or in a
               // turn of bot::MOST_TURN_CHOICES choices
};

// A run the bot played, as it ended
struct BotRun
{
    End end = End::Lost;
    int level = 0;            // the hero's level, from the run's View
    std::uint64_t hash = 0;   // rules::Run::hash()
    rules::Record record;     // every choice it made
    std::string why;          // for a stopped run, why, as a sentence's
                              // end, such as "its fight reached turn 101"
};

// The run the game starts from this seed, with the data's tuning, starting
// deck and health and fingerprint, played by the bot with these leanings
// until it's won or lost, or stopped, as docs/BOT.md says. The data must
// have no problems
BotRun playByBot(const content::Content& data, std::uint32_t seed,
                 const bot::Leanings& leanings);

// The end's name, as runs.txt writes it: won, lost, stuck or endless
const char* endName(End end);

}
