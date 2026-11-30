// Chapter 16's tests of the map: the zones, every place's own seed, and the
// maps makeMap() makes, held to Map.h's rules and the design's over a
// thousand seeds: five columns, four passages that never cross, level 1 all
// fights, level 6 all caches and level 12 all camps, no hard fight above
// level 4, no camp or trader after another, the weights each kind comes up
// by, and each fight's encounter, from its zone. mapProblems(), in
// Chapter16Checks.cpp, says what's wrong with a map
#include <cstdint>   // std::uint32_t, for seeds
#include <map>       // std::map, for counting kinds and encounters
#include <set>       // std::set, for telling seeds and maps apart
#include <string>    // std::string, for maps as text
#include <vector>    // std::vector, for maps, kinds and seeds
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;

// How many seeds each test of many maps makes a map from
constexpr std::uint32_t SEEDS = 1000;

// Weights that are all 0 but this one, which is 1
static PlaceWeights onlyWeight(int PlaceWeights::*kind)
{
    PlaceWeights weights{0, 0, 0, 0, 0, 0};
    weights.*kind = 1;
    return weights;
}

// How many places of each kind the maps of seeds 1 to SEEDS have on the
// levels the design leaves to chance, with these weights
static std::map<PlaceKind, int> chanceKinds(const Catalog& catalog,
                                            const PlaceWeights& weights)
{
    std::map<PlaceKind, int> counts;
    for (std::uint32_t seed = 1; seed <= SEEDS; ++seed)
    {
        for (const Place& place : makeMap(catalog, weights, seed).places)
        {
            if (place.level > 1 && place.level != CACHE_LEVEL &&
                place.level < CAMP_LEVEL)
            {
                ++counts[place.kind];
            }
        }
    }
    return counts;
}

// Checks that every map of seeds 1 to 100 with these weights has places of
// these kinds, from level 1 down to level 12, each of a level's places
// being of its level's kind
static void checkLevels(const PlaceWeights& weights,
                        const std::vector<PlaceKind>& levels)
{
    const Catalog catalog = chapter16Catalog();
    for (std::uint32_t seed = 1; seed <= 100; ++seed)
    {
        CAPTURE(seed);
        const Map map = makeMap(catalog, weights, seed);
        CHECK(mapProblems(map, catalog) == std::vector<std::string>{});
        for (int level = 1; level <= LEVELS; ++level)
        {
            CAPTURE(level);
            const std::vector<PlaceKind> kinds = kindsOn(map, level);
            REQUIRE_FALSE(kinds.empty());
            CHECK(kinds == std::vector<PlaceKind>(
                               kinds.size(), levels[level - 1]));
        }
    }
}

TEST_CASE("The cave is twelve levels down, five columns across, in three zones")
{
    CHECK(LEVELS == 12);
    CHECK(COLUMNS == 5);
    CHECK(PASSAGES == 4);
    CHECK(BOSS_LEVEL == 13);
    CHECK(BOSS_COLUMN == 2);
    CHECK(CACHE_LEVEL == 6);
    CHECK(CAMP_LEVEL == 12);
    CHECK(FIRST_HARD_LEVEL == 4);
    for (int level = 1; level <= BOSS_LEVEL; ++level)
    {
        CAPTURE(level);
        const Zone zone = level <= 4   ? Zone::Upper
                          : level <= 8 ? Zone::Flooded
                                       : Zone::Deep;
        CHECK(zoneOf(level) == zone);
    }
}

TEST_CASE("Every place of a run has a seed of its own, the same every time")
{
    std::set<std::uint32_t> seeds;
    std::vector<std::uint32_t> others;
    for (int level = 1; level <= LEVELS; ++level)
    {
        for (int column = 0; column < COLUMNS; ++column)
        {
            seeds.insert(placeSeed(RUN_SEED, level, column));
            others.push_back(placeSeed(RUN_SEED + 1, level, column));
            CHECK(placeSeed(RUN_SEED, level, column) ==
                  placeSeed(RUN_SEED, level, column));
        }
    }
    seeds.insert(placeSeed(RUN_SEED, BOSS_LEVEL, BOSS_COLUMN));
    CHECK(seeds.size() == LEVELS * COLUMNS + 1);

    // Another run's places have others
    int same = 0;
    for (const std::uint32_t other : others)
    {
        same += seeds.count(other) > 0 ? 1 : 0;
    }
    CHECK(same < 3);
}

TEST_CASE("makeMap() makes the same map from a seed, and others from others")
{
    const Catalog catalog = chapter16Catalog();
    const PlaceWeights weights;
    CHECK(makeMap(catalog, weights, RUN_SEED) ==
          makeMap(catalog, weights, RUN_SEED));
    std::set<std::string> maps;
    for (std::uint32_t seed = 1; seed <= SEEDS; ++seed)
    {
        maps.insert(mapText(makeMap(catalog, weights, seed)));
    }
    CHECK(maps.size() >= 990);
}

TEST_CASE("Every map from a thousand seeds keeps the map's rules")
{
    // Its layout, its passages, which never cross, its kinds and its
    // encounters, as mapProblems() checks them
    const Catalog catalog = chapter16Catalog();
    for (std::uint32_t seed = 1; seed <= SEEDS; ++seed)
    {
        CAPTURE(seed);
        const Map map = makeMap(catalog, PlaceWeights{}, seed);
        CHECK(mapProblems(map, catalog) == std::vector<std::string>{});
        for (const Place& place : map.places)
        {
            CHECK(map.placeAt(place.level, place.column) == &place);
        }
        CHECK(map.placeAt(1, -1) == nullptr);
        CHECK(map.placeAt(BOSS_LEVEL, 0) == nullptr);

        // Four passages make no more than four places on a level, and the
        // second starts in another column than the first
        CHECK(kindsOn(map, 1).size() >= 2);
        for (int level = 1; level <= LEVELS; ++level)
        {
            CHECK(kindsOn(map, level).size() <= PASSAGES);
        }
    }
}

TEST_CASE("With the design's weights, every kind comes up where it may")
{
    // Caches have no weight of their own, so they're all on level 6
    const std::map<PlaceKind, int> counts =
        chanceKinds(chapter16Catalog(), PlaceWeights{});
    for (const PlaceKind kind :
         {PlaceKind::Fight, PlaceKind::HardFight, PlaceKind::Discovery,
          PlaceKind::Trader, PlaceKind::Camp})
    {
        CAPTURE(kind);
        CHECK(counts.count(kind) == 1);
    }
    CHECK(counts.count(PlaceKind::Cache) == 0);
    CHECK(counts.count(PlaceKind::Boss) == 0);
}

TEST_CASE("Each kind comes up as often as its share of the weights")
{
    // A fight and a discovery may go anywhere left to chance, so with the
    // weights 3 and 1, a quarter of those places are discoveries
    PlaceWeights weights{0, 0, 0, 0, 0, 0};
    weights.fight = 3;
    weights.discovery = 1;
    std::map<PlaceKind, int> counts =
        chanceKinds(chapter16Catalog(), weights);
    REQUIRE(counts.size() == 2);
    const int all = counts[PlaceKind::Fight] + counts[PlaceKind::Discovery];
    CHECK(all >= static_cast<int>(SEEDS) * 9);
    CHECK(counts[PlaceKind::Discovery] * 100 >= all * 22);
    CHECK(counts[PlaceKind::Discovery] * 100 <= all * 28);

    // and with 1 and 1, half
    weights.fight = 1;
    counts = chanceKinds(chapter16Catalog(), weights);
    REQUIRE(counts.size() == 2);
    const int both = counts[PlaceKind::Fight] + counts[PlaceKind::Discovery];
    CHECK(counts[PlaceKind::Discovery] * 100 >= both * 46);
    CHECK(counts[PlaceKind::Discovery] * 100 <= both * 54);
}

TEST_CASE("With one kind weighted, it's wherever it may go, fights elsewhere")
{
    using P = PlaceKind;
    const P f = P::Fight;
    const P cache = P::Cache;
    const P camp = P::Camp;

    // No hard fight above level 4
    const P h = P::HardFight;
    checkLevels(onlyWeight(&PlaceWeights::hardFight),
                {f, f, f, h, h, cache, h, h, h, h, h, camp});

    // No trader after a trader, so each level of them has fights below it
    const P t = P::Trader;
    checkLevels(onlyWeight(&PlaceWeights::trader),
                {f, t, f, t, f, cache, t, f, t, f, t, camp});

    // No camp after a camp, nor before the camps on level 12
    checkLevels(onlyWeight(&PlaceWeights::camp),
                {f, camp, f, camp, f, cache, camp, f, camp, f, f, camp});

    // Discoveries and caches may follow their own kind
    const P d = P::Discovery;
    checkLevels(onlyWeight(&PlaceWeights::discovery),
                {f, d, d, d, d, cache, d, d, d, d, d, camp});
    checkLevels(onlyWeight(&PlaceWeights::cache),
                {f, cache, cache, cache, cache, cache, cache, cache, cache,
                 cache, cache, camp});

    // and with no weight at all, every place left to chance is a fight
    checkLevels(PlaceWeights{0, 0, 0, 0, 0, 0},
                {f, f, f, f, f, cache, f, f, f, f, f, camp});
}

TEST_CASE("Each fight's encounter is one of its zone's, each as likely")
{
    // The upper caves have two fights, and here the deep has two bosses
    Catalog catalog = chapter16Catalog();
    EncounterDef brute;
    brute.id = "boss_brute";
    brute.zone = Zone::Deep;
    brute.kind = PlaceKind::Boss;
    brute.enemies = {"brute"};
    catalog.encounters[brute.id] = brute;

    std::map<std::string, int> upper;
    std::map<std::string, int> bosses;
    for (std::uint32_t seed = 1; seed <= SEEDS; ++seed)
    {
        CAPTURE(seed);
        const Map map = makeMap(catalog, PlaceWeights{}, seed);
        CHECK(mapProblems(map, catalog) == std::vector<std::string>{});
        for (const Place& place : map.places)
        {
            if (place.kind == PlaceKind::Fight && place.level <= 4)
            {
                ++upper[place.encounter];
            }
            if (place.kind == PlaceKind::Boss)
            {
                ++bosses[place.encounter];
            }
        }
    }
    REQUIRE(upper.size() == 2);
    const int fights = upper["upper_husk"] + upper["upper_moth"];
    CHECK(upper["upper_husk"] * 100 >= fights * 45);
    CHECK(upper["upper_husk"] * 100 <= fights * 55);
    REQUIRE(bosses.size() == 2);
    CHECK(bosses["boss_dummy"] >= 400);
    CHECK(bosses["boss_brute"] >= 400);
}

TEST_CASE("A zone with no encounter of a place's kind leaves it none")
{
    // With no hard fight in the deep, the deep's hard fights have no
    // encounter, which checkRunSetup() refuses
    Catalog catalog = chapter16Catalog();
    catalog.encounters.erase("deep_pair");
    const Map map =
        makeMap(catalog, onlyWeight(&PlaceWeights::hardFight), RUN_SEED);
    int without = 0;
    for (const Place& place : map.places)
    {
        if (place.kind == PlaceKind::HardFight)
        {
            CHECK(place.encounter.empty() == (place.level > 8));
            without += place.encounter.empty() ? 1 : 0;
        }
    }
    CHECK(without > 0);
    CHECK_FALSE(checkRunSetup(catalog, runSetupWith(map)).empty());
}

TEST_CASE("The run's map is made first, and nothing the run does changes it")
{
    const Catalog catalog = chapter16Catalog();
    const RunTuning tuning;
    const RunSetup setup =
        newRun(catalog, tuning, starterDeck(), 50, RUN_SEED, 0);
    CHECK(setup.map == makeMap(catalog, tuning.places, RUN_SEED));

    // The map's weights are the tuning's
    RunTuning others;
    others.places = onlyWeight(&PlaceWeights::discovery);
    CHECK(newRun(catalog, others, starterDeck(), 50, RUN_SEED, 0).map ==
          makeMap(catalog, others.places, RUN_SEED));

    Run run(catalog, setup);
    CHECK(run.state().map == setup.map);
    playRunSimply(run);
    CHECK(run.state().map == setup.map);
}
