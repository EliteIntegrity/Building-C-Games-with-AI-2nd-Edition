// Chapter 16's tests of the map: the design's rules hold on a thousand
// seeds, whatever way an implementation draws its passages
#include <cstddef>   // std::size_t, for places in the map's list
#include <cstdint>   // std::uint32_t, for seeds
#include <cstdlib>   // std::abs, for how far a passage moves across
#include <set>       // std::set, for the places reached
#include <vector>    // std::vector, for places and levels
#include "doctest/doctest.h"
#include "rules/Map.h"
#include "TestHelpers.h"

using namespace rules;

// Our makeMap() picks each fight's encounter as it makes the map, so it
// takes a catalog, the real data's here, and the seed last, and our
// Place lists where its passages lead in next, as columns on the next level,
// where the book's lists them in below, as places in the map's list, which
// below(), in TestHelpers.h, makes from ours. Ours names the first level
// with hard fights FIRST_HARD_LEVEL, for the book's HARD_FROM, and the
// flooded middle Zone::Flooded, for the book's Zone::Middle

// Calls check with the map of each of the first thousand seeds
template <typename Check>
static void everyMap(Check check)
{
    const Catalog catalog = starterCatalog();
    for (std::uint32_t seed = 1; seed <= 1000; ++seed)
    {
        CAPTURE(seed);
        check(makeMap(catalog, PlaceWeights{}, seed));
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
                 CHECK(below(map, boss).empty());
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
                     // Our PlaceKind has no Unknown, which only its View
                     // says, by leaving a kind out, so this checks the kind
                     // is one of a place's
                     CHECK(place.kind <= PlaceKind::Boss);
                     if (place.kind == PlaceKind::HardFight)
                     {
                         CHECK(place.level >= FIRST_HARD_LEVEL);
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
                     for (int next : below(map, place))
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
                         for (int fromA : below(map, a))
                         {
                             for (int fromB : below(map, b))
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
                     for (int next : below(map, place))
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
                         for (int next : below(
                                  map,
                                  map.places[static_cast<std::size_t>(at)]))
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
                         CHECK_FALSE(below(map, place).empty());
                     }
                 }
             });
}

TEST_CASE("The same seed makes the same map, and other seeds others")
{
    const Catalog catalog = starterCatalog();
    CHECK(makeMap(catalog, PlaceWeights{}, 42) ==
          makeMap(catalog, PlaceWeights{}, 42));
    std::vector<Map> maps;
    for (std::uint32_t seed = 1; seed <= 10; ++seed)
    {
        Map map = makeMap(catalog, PlaceWeights{}, seed);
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
    const Catalog catalog = starterCatalog();
    for (std::uint32_t seed = 1; seed <= 20; ++seed)
    {
        CAPTURE(seed);
        for (const Place& place : makeMap(catalog, discoveries, seed).places)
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
    CHECK(zoneOf(5) == Zone::Flooded);
    CHECK(zoneOf(8) == Zone::Flooded);
    CHECK(zoneOf(9) == Zone::Deep);
    CHECK(zoneOf(LEVELS + 1) == Zone::Deep);
}
