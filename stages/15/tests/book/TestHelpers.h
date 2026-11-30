#pragma once
#include <cstdint>   // std::uint32_t, for a fight's seed
#include <string>    // std::string, for card and chance ids
#include <vector>    // std::vector, for a deck
#include "../contracts/TestHelpers.h"
#include "rules/Enemy.h"
#include "rules/Fight.h"

// The book's tests use the helpers in tests/contracts, which this includes,
// and the helpers of the book's they lack, which are here

// A setup with this deck against one dummy, as the book's setupWith() gives
// when it's given no enemies
rules::FightSetup setupWith(const std::vector<std::string>& deck);

// Our first fight, as firstFight() makes it, but from this seed. The book's
// firstFight() is the same fight from seed 42, where ours uses
// FIRST_FIGHT_SEED
rules::FightSetup firstFight(std::uint32_t seed);

// The enemy's chance with this id, or nullptr if it has none. The book's
// rules have this function, beside findMove(), and its Chapter 12 tests use
// it. Ours finds a move with EnemyDef::findMove(), and has no function in
// the rules that finds a chance
const rules::ChanceDef* findChance(const rules::EnemyDef& enemy,
                                   const std::string& id);
