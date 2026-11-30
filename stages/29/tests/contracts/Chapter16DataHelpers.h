// The helpers for Chapter 16's tests of the data files, which write
// encounters.json and discoveries.json a field at a time.
#pragma once
#include <string>    // std::string, for JSON as text and for ids
#include <vector>    // std::vector, for lists of objects and their ids
#include "content/Load.h"
#include "DataHelpers.h"

// The helpers for Chapter 16's tests of the data files, built on
// DataHelpers.h's: encounters.json and discoveries.json, written a field at
// a time, as the other files are. Until the run builder adds them, the real
// data folder has neither file, so realText() reads them without failing a
// test, and the loaders here hand over a test's own.

// The text of a file in the real data folder, such as "encounters.json",
// or "" if it's missing or can't be read, as encounters.json and
// discoveries.json are until the run builder adds them
std::string realText(const std::string& file);

// These objects as a JSON list, each written as objectText() writes it
std::string objectsText(const std::vector<Fields>& objects);

// An encounter with this id, zone, kind and enemies, each given as the bare
// word or id, which this writes as JSON text
Fields encounterOf(const std::string& id, const std::string& zone,
                   const std::string& kind,
                   const std::vector<std::string>& enemies);

// Test Encounter, which breaks no rule: the id test_encounter, a fight in
// the upper zone, against a Pale Crawler
Fields testEncounter();

// Encounters that break no rule, with every zone's fight and hard fight and
// a boss, against the real enemies: upper_crawler (an upper fight, a Pale
// Crawler), upper_bats (an upper hard fight, two Drip Bats), flooded_worm
// (a flooded fight, a Tunnel Worm), flooded_mother (a flooded hard fight, a
// Swarm Mother), deep_worms (a deep fight, two Tunnel Worms), deep_mother (a
// deep hard fight, a Swarm Mother and a Drip Bat) and the_mother (the boss,
// in the deep, a Swarm Mother), in that order
std::vector<Fields> goodEncounters();

// The good encounters, as a JSON list
std::string goodEncountersText();

// The good encounters without the one with this id, as a JSON list
std::string goodEncountersWithout(const std::string& id);

// The real cards, enemies, tuning and finds, with this as encounters.json,
// and no discoveries.json
content::Content loadWithEncounters(const std::string& encounters);

// The real cards, enemies, tuning and finds, with the good encounters, and
// with this encounter first among them
content::Content loadWithEncounter(const Fields& encounter);

// An outcome whose do is this word, with these fields after it
Fields outcomeOf(const std::string& word, const Fields& rest = {});

// An option with this text and these outcomes, which it always writes out,
// even as []
Fields optionWith(const std::string& text, const std::vector<Fields>& outcomes);

// Test Option, which breaks no rule: the text "Take 10 silver", and one
// outcome, a gain_silver of 10
Fields testOption();

// An option that walks away: the text "Walk on", with its outcomes left out
Fields walkAway();

// Test Discovery, which breaks no rule: the id test_discovery, the name Test
// Discovery, the text "A test scene", and two options, testOption() and
// walkAway()
Fields testDiscovery();

// Test Discovery with these options instead
Fields testDiscoveryWith(const std::vector<Fields>& options);

// Discoveries that break no rule: the Old Camp alone, with the id old_camp,
// whose options are "Search the pack", a gain_find with no find, and "Take
// their 25 silver", a gain_silver of 25
std::vector<Fields> goodDiscoveries();

// The good discoveries, as a JSON list
std::string goodDiscoveriesText();

// The real cards, enemies, tuning and finds, with this as discoveries.json,
// and no encounters.json
content::Content loadWithDiscoveries(const std::string& discoveries);

// The real cards, enemies, tuning and finds, with the good discoveries, and
// with this discovery first among them
content::Content loadWithDiscovery(const Fields& discovery);
