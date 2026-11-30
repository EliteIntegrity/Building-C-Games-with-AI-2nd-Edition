// The helpers for Chapter 16's tests of the map and the run: the
// made-up things in their catalog, maps, and runs played simply.
#pragma once
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for ids and text
#include <vector>    // std::vector, for kinds, events, decks and problems
#include "doctest/doctest.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/Map.h"
#include "rules/Outcome.h"
#include "rules/Rng.h"
#include "rules/Run.h"
#include "rules/Tuning.h"
#include "TestHelpers.h"

// The helpers for Chapter 16's tests.
//
// chapter16Catalog(), in Chapter16Catalog.cpp, is testCatalog(), which holds
// the real data with its made-up husk (3 health), dummy (20), brute and moth
// besides, with these made up too, and none of the real data's encounters
// and discoveries, so these are the only ones.
//
// Mended forms for the starting three: Sharp Swing (an attack costing 1:
// deal 8 damage) for Pick Swing, Firm Brace (a skill costing 1: gain 7
// Guard) for Brace, and Bright Wick (a skill costing 0: gain 2 Light, then
// draw a card) for Trim the Wick. Each is a mended card, and each starting
// card names its own as its mended, whatever the real data names.
//
// Two rare cards, so there are always three to offer: Long Pick (an attack
// costing 2: deal 14 damage) and Second Breath (a skill costing 1: gain 2
// Stamina).
//
// The encounters, which the maps here meet: upper_husk and upper_moth, the
// upper caves' fights, against a husk and a moth; upper_pair, their hard
// fight, against two husks; flooded_husk and flooded_pair, and deep_husk and
// deep_pair, the same in the flooded middle and the deep; and boss_dummy,
// the boss, against a dummy, which never moves.
//
// The discoveries, each with its options' outcomes in order: old_camp (a
// find at random | 25 silver); narrow_squeeze (lose 6 health | leave a
// card behind); still_water (mend a card | heal 10); journal_page (pick one
// of 3 cards | nothing); toll_gate (pay 20 silver, then add a Heavy Hit to
// the deck | nothing); and lamp_shrine (trim the lamp by 2, then lose 3
// health | gain the Old Helmet | nothing)
rules::Catalog chapter16Catalog();

// The catalog with only this discovery left among its discoveries
rules::Catalog withOnlyDiscovery(rules::Catalog catalog,
                                 const std::string& id);

// The catalog with every card but these made a starter, so that only these
// can be offered, and mended cards left as they are
rules::Catalog withOnlyOffered(rules::Catalog catalog,
                               const std::vector<std::string>& ids);

// The seed of the runs here, unless a test says otherwise
constexpr std::uint32_t RUN_SEED = 42;

// The encounter of chapter16Catalog() that a test map gives a place of this
// kind on this level: its zone's husk for a fight, its zone's pair for a
// hard fight, boss_dummy for the boss, and none for any other kind
std::string encounterFor(rules::PlaceKind kind, int level);

// A map of one passage, straight down column 2, BOSS_COLUMN, from level 1 to
// LEVELS and the boss: a place on each level, of these kinds from level 1
// down, and fights on the levels below them. Each fight's, hard fight's and
// the boss's encounter is encounterFor()'s
rules::Map lineMap(const std::vector<rules::PlaceKind>& kinds = {});

// A map of one passage, as lineMap() makes it, but with three places on
// level 1, in columns 1, 2 and 3, each a fight, which all lead to the one
// place on level 2
rules::Map forkMap(const std::vector<rules::PlaceKind>& kinds = {});

// A map with a fight in every column of every level, each leading straight
// down to the one below it, and the last level's to the boss
rules::Map gridMap();

// A setup for a run on this map: the starting deck, as starterDeck() gives
// it, 50 health of 50, the lamp at 6, the tuning's starting silver, no
// finds, the seed RUN_SEED, above the map, and no shuffling, so each fight
// draws the deck in its order: four Pick Swings and a Brace first
rules::RunSetup runSetupWith(const rules::Map& map);

// A run's events as short text, so a check's failure is easy to read: each
// of the run's own as its kind and then what it carries, as in "RunStarted",
// "Moved 2", "SilverChanged 15", "FindGained glowstone", "CardGained
// long_pick", "CardLeftBehind 3 brace", "CardMended 0 sharp_swing",
// "HealthChanged -6", "LampChanged 1", "CardsOffered 3", "Discovered
// still_water", "RunWon" and "RunLost", and a fight's as eventText() writes
// it. Only the run's own, unless fights is true
std::vector<std::string> runEventTexts(const std::vector<rules::Event>& events,
                                       bool fights = false);

// Makes a choice that the run must allow, and returns the events it made
std::vector<rules::Event> choose(rules::Run& run, const rules::Choice& choice);

// Makes a choice the run must allow, and returns the run's own events it
// made, as runEventTexts() writes them
std::vector<std::string> chosen(rules::Run& run, const rules::Choice& choice);

// Whether the run refuses the choice, and leaves its state, its events and
// its choices just as they were
bool refuses(rules::Run& run, const rules::Choice& choice);

// Plays the run's fight, which it must be in, the simplest way, as
// playSimply() plays a fight, until the fight is over
void winFight(rules::Run& run);

// Plays the run to its end the simplest way: down the passage to the
// leftmost place it can go to, each fight as playSimply() plays it, none of
// the cards offered, a rest at each camp, nothing from a trader, and the
// first option it can take at a discovery, with the first card it can. It
// gives up after 5,000 choices, so a run that never ends can't hang the
// tests
void playRunSimply(rules::Run& run);

// The ids of every card in the fight, in the order of their numbers, which
// as a fight starts is its deck, in the setup's order
std::vector<std::string> fightDeck(const rules::Fight& fight);

// The rewards stream of the place at this level and column, in a run from
// this seed, as Run.h makes it
rules::Rng rewardsStream(std::uint32_t seed, int level, int column);

// The discoveries stream of the place at this level and column, in a run
// from this seed, as Run.h makes it
rules::Rng discoveriesStream(std::uint32_t seed, int level, int column);

// The cards an offer of this many makes with this stream, from the
// catalog's common, uncommon and rare cards, with these weights, drawing
// just as Run.h says an offer draws
std::vector<std::string> offerFrom(rules::Rng& stream,
                                   const rules::Catalog& catalog,
                                   const rules::RarityWeights& weights,
                                   int count);

// The find a GainFind with no find of its own gains, with this stream, from
// the catalog's finds whose ids aren't among these, drawing just as Run.h
// says it draws, or "" when none is left
std::string findFrom(rules::Rng& stream, const rules::Catalog& catalog,
                     const std::vector<std::string>& held);

// The ids of every find in the catalog but these, in the catalog's order
std::vector<std::string> findsBut(const rules::Catalog& catalog,
                                  const std::vector<std::string>& ids);

// Checks that the run's events, followed from its setup, add up to its
// state: the hero's health, from the run's events and its fights', the
// silver, the lamp, the deck, the finds and which are broken, where the hero
// is, and whether the run is won or lost. The screen will follow a run's
// events the same way
void checkRunEventsAddUp(const rules::Run& run,
                         const rules::RunSetup& setup);

// What's wrong with this map, by Map.h's rules and the design's, as short
// lines, or nothing: its layout, its passages, which never cross, its
// places' kinds, and their encounters, each of its zone and kind in the
// catalog
std::vector<std::string> mapProblems(const rules::Map& map,
                                     const rules::Catalog& catalog);

// A map as text, a place to a line, with its level, column, kind, where it
// leads and its encounter, so two maps can be told apart and counted
std::string mapText(const rules::Map& map);

// The kinds of the places on this level of the map, from left to right
std::vector<rules::PlaceKind> kindsOn(const rules::Map& map, int level);

namespace doctest
{

// Shows a kind of place in a failed check by its name, as in HardFight
template <>
struct StringMaker<rules::PlaceKind>
{
    // The kind as text
    static String convert(rules::PlaceKind kind);
};

// Shows a run's phase in a failed check by its name, as in Reward
template <>
struct StringMaker<rules::RunPhase>
{
    // The phase as text
    static String convert(rules::RunPhase phase);
};

}
