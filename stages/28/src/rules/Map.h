// The vocabulary's map, from Chapter 16: the cave's levels, zones and
// places, and makeMap(), which makes a run's map.
#pragma once
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for a place's encounter
#include <vector>    // std::vector, for the places and where each leads

namespace rules
{

// The catalog, in Catalog.h, whose encounters makeMap() picks from
struct Catalog;

// From Chapter 16: the map, a side view of the cave, which a run goes down
// through, a level at a time, to the boss at the bottom.

// The levels of the cave, from 1 at the top down to this one, the last
// before the boss: the design's twelve
constexpr int LEVELS = 12;

// The columns across the cave, numbered from 0 at the left, which the
// passages are drawn down through
constexpr int COLUMNS = 5;

// How many passages makeMap() draws down through the columns
constexpr int PASSAGES = 4;

// The boss's level and column: below the last level, in the middle
constexpr int BOSS_LEVEL = LEVELS + 1;
constexpr int BOSS_COLUMN = COLUMNS / 2;

// The levels the design fixes: on CACHE_LEVEL every place is a cache, and
// on CAMP_LEVEL, the last before the boss, every place is a camp. Every
// place on level 1 is a fight, and no hard fight is above FIRST_HARD_LEVEL
constexpr int CACHE_LEVEL = 6;
constexpr int CAMP_LEVEL = LEVELS;
constexpr int FIRST_HARD_LEVEL = 4;

// How many levels each zone has, from the top: the upper caves have 1 to 4,
// the flooded middle 5 to 8, and the deep 9 to 12
constexpr int ZONE_LEVELS = 4;

// The kinds of place a passage can lead to
enum class PlaceKind
{
    Fight,       // enemies from the place's zone
    HardFight,   // a tougher fight, with a find as part of the reward
    Discovery,   // a short scene with a choice, from discoveries.json
    Trader,      // buy cards and finds, or leave a card behind
    Camp,        // rest, mend a card, or trim the lamp
    Cache,       // a find, left by the first expedition
    Boss,        // the bottom of the cave, where the run is won
};

// The three zones on the way down, each with enemies of its own
enum class Zone
{
    Upper,     // the dry upper caves, levels 1 to 4
    Flooded,   // the flooded middle, levels 5 to 8
    Deep,      // the deep, levels 9 to 12, and the boss below them
};

// The zone a level is in: Upper down to level ZONE_LEVELS, Flooded down to
// twice that, and Deep below, the boss's level among them
Zone zoneOf(int level);

// One place on the map, where passages meet, and where each leads on to
struct Place
{
    int level = 1;    // from 1 at the top, or BOSS_LEVEL for the boss
    int column = 0;   // from 0 at the left to COLUMNS - 1
    PlaceKind kind = PlaceKind::Fight;

    // The columns of the places on the next level down that passages lead
    // to from here, from left to right, each once. Each is this place's own
    // column or one beside it, but on the last level, where every place
    // leads to the boss alone, at BOSS_COLUMN. The boss leads nowhere
    std::vector<int> next;

    // For a fight, a hard fight or the boss: the id of the encounter in the
    // catalog it's against, whose kind is the place's kind. Empty for every
    // other place
    std::string encounter;

    bool operator==(const Place&) const = default;
};

// The whole map of a run: every place, and the passages between them, as
// each place's next says. Its places are in order, level by level from the
// top, and from left to right on each level, with the boss last. Every
// level from 1 to LEVELS has at least one place, no two places share a
// level and a column, every place on levels 2 to LEVELS is led to from one
// on the level above, and the boss, at BOSS_LEVEL and BOSS_COLUMN, is the
// one place whose kind is Boss
struct Map
{
    std::vector<Place> places;

    // The place at this level and column, or nullptr if there isn't one
    const Place* placeAt(int level, int column) const;

    bool operator==(const Map&) const = default;
};

// How often makeMap() makes each kind of place, where the design leaves it
// to chance: each kind's share of the weights of the kinds that may go
// there. The run's numbers have them, as Tuning.h says, and tuning.json may
// give them. A weight of 0 is never drawn. Where the design fixes a level's
// places, they're its own, whatever the weights
struct PlaceWeights
{
    int fight = 45;
    int hardFight = 12;
    int discovery = 22;
    int trader = 9;
    int camp = 12;
    int cache = 0;   // the design's caches are all on CACHE_LEVEL

    bool operator==(const PlaceWeights&) const = default;
};

// The seed of the place at this level and column in a run from this seed.
// It's the seed of the fight there, and the streams the rules draw from
// there, for its rewards, its trader's wares, its cache and its discovery,
// are made from it, as Run.h says. So nothing done at one place changes the
// dice at another. Each place of a run, the boss's among them, has a seed of
// its own, and the same run's seed and place always give the same one
std::uint32_t placeSeed(std::uint32_t runSeed, int level, int column);

// The map of a run from this seed, made with
// Rng(streamSeed(seed, Stream::Map)), and nothing else that's random, so
// nothing the run does changes it. It's laid out as Map says.
//
// First PASSAGES passages are drawn down through the columns, from level 1
// to LEVELS, the second starting in another column than the first's. Each
// goes from a level to the column below, or one beside it, on the next, and
// never crosses another: where one goes down from a column to the one
// beside it, no other goes down from that one back across it. The places
// are where the passages pass, and each place leads to wherever a passage
// goes on from it. Every place on the last level leads to the boss.
//
// Then each place's kind: every place on level 1 is a Fight, on CACHE_LEVEL
// a Cache, and on CAMP_LEVEL a Camp. Every other place is drawn, level by
// level from the top, with the weights of the kinds that may go there,
// which are all but these: a HardFight above FIRST_HARD_LEVEL; a Camp led
// to from a Camp, or on the level above CAMP_LEVEL, since every place there
// leads to a camp; and a Trader led to from a Trader. So no passage meets
// two camps or two traders in a row. A place where no kind that may go
// there has a weight above 0 is a Fight.
//
// Then each Fight's, HardFight's and the boss's encounter is picked, each as
// likely, from the catalog's encounters of its kind in its zone, the boss's
// from the Deep's. A place whose zone has no encounter of its kind has none,
// which checkRunSetup() refuses, but content's catalog always has them, as
// docs/DATA.md says
Map makeMap(const Catalog& catalog, const PlaceWeights& weights,
            std::uint32_t seed);

}
