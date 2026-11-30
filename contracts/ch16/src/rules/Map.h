#pragma once
#include <cstdint>   // std::uint32_t, for the run's seed
#include <vector>    // std::vector, for the places and their passages

namespace rules
{

// The kinds of place a passage can lead to
enum class PlaceKind
{
    Fight,
    HardFight,
    Discovery,
    Trader,
    Camp,
    Cache,
    Boss,
    Unknown,   // only in a View: a place beyond the lamplight
};

// The map's fixed numbers, from the design
constexpr int LEVELS = 12;       // the levels above the boss's
constexpr int COLUMNS = 5;       // the most places across one level
constexpr int PASSAGES = 4;      // the passages drawn from the top down
constexpr int HARD_FROM = 4;     // the first level with hard fights
constexpr int CACHE_LEVEL = 6;   // every passage meets a cache here
constexpr int SIGHT = 3;         // the levels the lamplight shows below

// The cave's three zones, from the top
enum class Zone
{
    Upper,    // levels 1 to 4, the dry upper caves
    Middle,   // levels 5 to 8, the flooded middle
    Deep,     // levels 9 to 12, and the boss's
};

// The zone a level is in
Zone zoneOf(int level);

// One place on the map
struct Place
{
    PlaceKind kind = PlaceKind::Fight;
    int level = 1;            // 1 at the top, and LEVELS + 1 for the boss
    int column = 0;           // across the cave, from 0 at the left
    std::vector<int> below;   // where its passages lead, as places in the
                              // map's list, from left to right

    bool operator==(const Place&) const = default;
};

// The whole cave: every place, in order of level and then column, so the
// boss comes last
struct Map
{
    std::vector<Place> places;

    bool operator==(const Map&) const = default;
};

// How often each kind of place comes up, as weights, wherever the map's
// rules leave a place to chance
struct PlaceWeights
{
    int fight = 45;
    int hardFight = 12;
    int discovery = 22;
    int trader = 8;
    int camp = 13;
};

// Makes the map of a run with this seed, with the Map stream. Every map
// keeps the design's rules. Level 1 is all fights, level CACHE_LEVEL all
// caches, and level LEVELS all camps, which all lead to the boss. Hard
// fights come only from level HARD_FROM. No passage has two camps or two
// traders in a row. A passage leads only to the place below or one beside
// it, and passages never cross. Every place is on a way down from the top
// to the boss
Map makeMap(std::uint32_t seed, const PlaceWeights& weights);

}
