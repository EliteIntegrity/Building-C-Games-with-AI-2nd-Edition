#pragma once
#include <string>    // std::string, for card ids
#include <vector>    // std::vector, for a deck
#include "../contracts/TestHelpers.h"
#include "rules/Fight.h"

// The book's tests use the helpers in tests/contracts, which this includes,
// and the one helper of the book's they lack, which is here

// A setup with this deck against one dummy, as the book's setupWith() gives
// when it's given no enemies
rules::FightSetup setupWith(const std::vector<std::string>& deck);
