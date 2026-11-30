// The helpers for Chapter 31's tests of the supplies: a catalog whose
// offers always hold two Used-up cards and one that isn't, runs played to
// an offer, and the golden records replayed a choice at a time.
#pragma once
#include <cstdint>   // std::uint64_t, for hashes
#include <string>    // std::string, for ids, names and hashes
#include <vector>    // std::vector, for packs, offers and hashes
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Fight.h"
#include "rules/Run.h"

// The helpers for Chapter 31's tests. Most of the rules' cases play runs on
// Chapter 16's straight map of fights against a husk, which one Pick Swing
// beats, with only three cards ever offered, so each offer holds all three,
// in the order the rewards stream picks: Lamp Oil and Flare, which are
// marked Used up, and Long Pick, which isn't. Lamp Oil and Flare are the
// real data's, which the game offers too, and Long Pick is Chapter 16's

// chapter16Catalog(), with only lamp_oil, flare and long_pick ever offered,
// as withOnlyOffered() leaves them. It's made once, and outlives every run
const rules::Catalog& suppliesCatalog();

// The setup of a run of suppliesCatalog() down lineMap(), as runSetupWith()
// makes it, with this pack: each fight draws the starting deck in its
// order, so its first hand is the supplies, then four Pick Swings and a
// Brace
rules::RunSetup suppliesSetup(const std::vector<std::string>& pack = {});

// The choice that plays the fight's first card in the hand that can be
// played and isn't a supply, by the fight View's supplies, at the first
// living enemy if it needs one, or else ends the turn
rules::Choice keepingSupplies(const rules::Fight& fight);

// Plays the run's fight, which it must be in, to its end, making the choice
// keepingSupplies() gives each time, so every supply is kept
void fightKeepingSupplies(rules::Run& run);

// A run of suppliesSetup() with this pack, gone down to its first fight and
// won it, keeping its supplies, so it's in the Reward phase, at its first
// offer, which must be there
rules::Run atFirstOffer(const std::vector<std::string>& pack = {});

// The place of the first of these ids that's this one, or -1 if none is
int placeOf(const std::vector<std::string>& ids, const std::string& id);

// A hash as tests/records keeps it: 16 hexadecimal digits, in lower case
std::string hexOf(std::uint64_t hash);

// The hashes of the golden record in tests/records with this file name, as
// it replays with the real data, set up as the runner sets it up, a choice
// at a time: before its first choice, and after each. A fight's are its
// Fight's, against the foe the save names, or the file's name, or the Pale
// Crawler, and a run's its Run's, from rules::newRun(). Fails the test it's
// in if the record can't be read or replayed
std::vector<std::string> replayedHashes(const std::string& name);

// The hashes tests/contracts/Chapter31Steps.txt holds for the golden record
// with this file name, in the order of how many choices were made, from
// none: the hashes it had at aa22c95
std::vector<std::string> savedHashes(const std::string& name);
