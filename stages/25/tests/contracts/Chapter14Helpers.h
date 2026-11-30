// The helpers for Chapter 14's tests of the parts of numbers: the
// made-up things in their catalog, and numbers explained as text.
#pragma once
#include <string>    // std::string, for events as text
#include <vector>    // std::vector, for events and their texts
#include "doctest/doctest.h"
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "Chapter12Helpers.h"
#include "PartCheck.h"

// The helpers for Chapter 14's tests.
//
// chapter14Catalog() is chapter12Catalog(), which holds the real data and
// Chapter 11's and 12's made-up things, as Chapter11Helpers.h and
// Chapter12Helpers.h list them, with these made up besides: Build Up (a card
// costing 0: deal 3 damage, gain 2 Might, then deal 3 damage); Bramble (30
// health, never moves: whenever it's hurt, it deals 2 damage to the hero);
// and Cracked Lens (a find: in the Dark, your hits deal 3 more, and once,
// survive a killing blow with 1 health, after which it breaks)
rules::Catalog chapter14Catalog();

// Who an event's by names, as explainedText() writes it: "hero", or "@" and
// the enemy's place, as in "@1"
std::string byText(int by);

// A Damaged or GuardGained event as short text, with where its number came
// from and its parts, so a check's failure is easy to read: its eventText(),
// " by ", who acted and the id, if it has one, and then ": " and its parts,
// as partsText() writes them. As in "Damaged @0 7 by hero pick_swing: base 5,
// might 2", "Damaged 4 blocked 4 by @0 bite: base 6, dark 2", "GuardGained
// @0 8 by @0 wall: base 6, footing 2" and "Damaged @0 4 by @0: bleed 4"
std::string explainedText(const rules::Event& event);

// The Damaged and GuardGained events among these, as explainedText() writes
// them, in order
std::vector<std::string> explainedTexts(
    const std::vector<rules::Event>& events);
