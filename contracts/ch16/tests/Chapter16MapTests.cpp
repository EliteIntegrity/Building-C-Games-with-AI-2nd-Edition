// Chapter 16's tests of the map: the design's rules hold on a thousand
// seeds, whatever way an implementation draws its passages
#include <cstddef>   // std::size_t, for places in the map's list
#include <cstdint>   // std::uint32_t, for seeds
#include <cstdlib>   // std::abs, for how far a passage moves across
#include <set>       // std::set, for the places reached
#include <vector>    // std::vector, for places and levels
#include "doctest/doctest.h"
#include "rules/Map.h"

using namespace rules;

// Calls check with the map of each of the first thousand seeds
template <typename Check>
static void everyMap(Check check)
{
    for (std::uint32_t seed = 1; seed <= 1000; ++seed)
    {
        CAPTURE(seed);
        check(makeMap(seed, PlaceWeights{}));
    }
}

TEST_CASE("Every map has twelve levels, and the boss alone at the bottom")
{
    everyMap([](const Map& map)
             {
                 REQUIRE_FALSE(map.places.empty());
                 const Place& boss = map.places.back();
                 CHECK(boss.kind == PlaceKind::Boss);
                 CHECK(boss.level == LEVELS + 1);
                 CHECK(boss.below.empty());
                 std::vector<int> perLevel(LEVELS + 2, 0);
                 for (const Place& place : map.places)
                 {
                     REQUIRE(place.level >= 1);
                     REQUIRE(place.level <= LEVELS + 1);
                     ++perLevel[static_cast<std::size_t>(place.level)];
                 }
                 for (int level = 1; level <= LEVELS; ++level)
                 {
                     CHECK(perLevel[static_cast<std::size_t>(level)] >= 1);
                 }
                 CHECK(perLevel[LEVELS + 1] == 1);
             });
}

TEST_CASE("Places come in order of level, then column, one to a spot")
{
    everyMap([](const Map& map)
             {
                 for (std::size_t i = 1; i < map.places.size(); ++i)
                 {
                     const Place& a = map.places[i - 1];
                     const Place& b = map.places[i];
                     CHECK((a.level < b.level ||
                            (a.level == b.level && a.column < b.column)));
                 }
                 for (const Place& place : map.places)
                 {
                     CHECK(place.column >= 0);
                     CHECK(place.column < COLUMNS);
                 }
             });
}

TEST_CASE("Level 1 is all fights, level 6 all caches, level 12 all camps")
{
    everyMap([](const Map& map)
             {
                 for (const Place& place : map.places)
                 {
                     if (place.level == 1)
                     {
                         CHECK(place.kind == PlaceKind::Fight);
                     }
                     if (place.level == CACHE_LEVEL)
                     {
                         CHECK(place.kind == PlaceKind::Cache);
                     }
                     if (place.level == LEVELS)
                     {
                         CHECK(place.kind == PlaceKind::Camp);
                     }
                 }
             });
}

TEST_CASE("Hard fights come only from level 4, and nothing is unknown")
{
    everyMap([](const Map& map)
             {
                 for (const Place& place : map.places)
                 {
                     CHECK(place.kind != PlaceKind::Unknown);
                     if (place.kind == PlaceKind::HardFight)
                     {
                         CHECK(place.level >= HARD_FROM);
                     }
                     if (place.level <= LEVELS)
                     {
                         CHECK(place.kind != PlaceKind::Boss);
                     }
                 }
             });
}

TEST_CASE("A passage leads to the place below, or one beside it")
{
    everyMap([](const Map& map)
             {
                 const int count = static_cast<int>(map.places.size());
                 for (const Place& place : map.places)
                 {
                     int lastColumn = -1;
                     for (int next : place.below)
                     {
                         REQUIRE(next >= 0);
                         REQUIRE(next < count);
                         const Place& to =
                             map.places[static_cast<std::size_t>(next)];
                         CHECK(to.level == place.level + 1);
                         if (to.kind != PlaceKind::Boss)
                         {
                             CHECK(std::abs(to.column - place.column) <= 1);
                         }
                         CHECK(to.column > lastColumn);
                         lastColumn = to.column;
                     }
                 }
             });
}

TEST_CASE("Passages never cross")
{
    everyMap([](const Map& map)
             {
                 for (const Place& a : map.places)
                 {
                     for (const Place& b : map.places)
                     {
                         if (a.level != b.level || a.column >= b.column ||
                             a.level == LEVELS)
                         {
                             continue;
                         }
                         for (int fromA : a.below)
                         {
                             for (int fromB : b.below)
                             {
                                 const Place& toA = map.places[
                                     static_cast<std::size_t>(fromA)];
                                 const Place& toB = map.places[
                                     static_cast<std::size_t>(fromB)];
                                 CHECK(toA.column <= toB.column);
                             }
                         }
                     }
                 }
             });
}

TEST_CASE("No passage has two camps or two traders in a row")
{
    everyMap([](const Map& map)
             {
                 for (const Place& place : map.places)
                 {
                     for (int next : place.below)
                     {
                         const Place& to =
                             map.places[static_cast<std::size_t>(next)];
                         bool camps = place.kind == PlaceKind::Camp &&
                                      to.kind == PlaceKind::Camp;
                         bool traders = place.kind == PlaceKind::Trader &&
                                        to.kind == PlaceKind::Trader;
                         CHECK_FALSE(camps);
                         CHECK_FALSE(traders);
                     }
                 }
             });
}

TEST_CASE("Every place is on a way down from the top to the boss")
{
    everyMap([](const Map& map)
             {
                 std::set<int> reached;
                 std::vector<int> waiting;
                 for (int i = 0; i < static_cast<int>(map.places.size()); ++i)
                 {
                     if (map.places[static_cast<std::size_t>(i)].level == 1)
                     {
                         waiting.push_back(i);
                     }
                 }
                 while (!waiting.empty())
                 {
                     int at = waiting.back();
                     waiting.pop_back();
                     if (reached.insert(at).second)
                     {
                         for (int next :
                              map.places[static_cast<std::size_t>(at)].below)
                         {
                             waiting.push_back(next);
                         }
                     }
                 }
                 CHECK(reached.size() == map.places.size());
                 for (const Place& place : map.places)
                 {
                     if (place.kind != PlaceKind::Boss)
                     {
                         CHECK_FALSE(place.below.empty());
                     }
                 }
             });
}

TEST_CASE("The same seed makes the same map, and other seeds others")
{
    CHECK(makeMap(42, PlaceWeights{}) == makeMap(42, PlaceWeights{}));
    std::vector<Map> maps;
    for (std::uint32_t seed = 1; seed <= 10; ++seed)
    {
        Map map = makeMap(seed, PlaceWeights{});
        bool seen = false;
        for (const Map& other : maps)
        {
            seen = seen || other == map;
        }
        if (!seen)
        {
            maps.push_back(map);
        }
    }
    CHECK(maps.size() > 1);
}

TEST_CASE("Weights decide how often each kind of place comes up")
{
    // With only discoveries weighted, every place the rules leave to
    // chance is a discovery
    PlaceWeights discoveries{.fight = 0, .hardFight = 0, .discovery = 1,
                             .trader = 0, .camp = 0};
    for (std::uint32_t seed = 1; seed <= 20; ++seed)
    {
        CAPTURE(seed);
        for (const Place& place : makeMap(seed, discoveries).places)
        {
            bool fixed = place.level == 1 || place.level == CACHE_LEVEL ||
                         place.level >= LEVELS;
            if (!fixed)
            {
                CHECK(place.kind == PlaceKind::Discovery);
            }
        }
    }
}

TEST_CASE("The zones are the upper caves, the flooded middle and the deep")
{
    CHECK(zoneOf(1) == Zone::Upper);
    CHECK(zoneOf(4) == Zone::Upper);
    CHECK(zoneOf(5) == Zone::Middle);
    CHECK(zoneOf(8) == Zone::Middle);
    CHECK(zoneOf(9) == Zone::Deep);
    CHECK(zoneOf(LEVELS + 1) == Zone::Deep);
}
