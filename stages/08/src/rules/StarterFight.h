#pragma once
#include <cstdint>   // std::uint32_t, for the seed
#include <optional>  // std::optional, for a name that's no foe's
#include <string>    // std::string, for card ids and foes' names
#include <vector>    // std::vector, for the deck
#include "Fight.h"

namespace rules
{

// Whom the game's fights are against until runs arrive
enum class Foe
{
    PaleCrawler,   // one Pale Crawler
    DripBats,      // two Drip Bats, side by side
};

// Every foe, in the order the game offers them
inline constexpr Foe FOES[] = {Foe::PaleCrawler, Foe::DripBats};

// The foe's short name, which the game's record files and the runner's
// command line call it by: "crawler" or "bats"
std::string foeName(Foe foe);

// The foe with this short name, or nothing if no foe has it
std::optional<Foe> foeNamed(const std::string& name);

// The ids of the enemies a fight against the foe is against, from left to
// right
std::vector<std::string> foeEnemies(Foe foe);

// The fight the game plays until runs arrive: this deck, shuffled from this
// seed, against the foe, with this health, which is the most health too,
// and the Light a run starts with, which is FightSetup's own. The deck and
// the health are the tuning's, from the data files. The game plays it and
// the runner replays its records, so both make it here, and a record of it
// replays to the same end in either
FightSetup starterFight(Foe foe, const std::vector<std::string>& deck,
                        int health, std::uint32_t seed);

}
