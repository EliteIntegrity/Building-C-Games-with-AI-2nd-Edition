#pragma once
#include <cstdint>   // std::uint32_t, for the seed
#include "Fight.h"

namespace rules
{

// The fight the game plays until runs arrive: the starting deck, shuffled
// from this seed, against a Pale Crawler, with the health and the Light a
// run starts with, which are FightSetup's own. The game plays it and the
// runner replays its records, so both make it here, and a record of it
// replays to the same end in either
FightSetup starterFight(std::uint32_t seed);

}
