// How makeMap() makes a run's map, from Chapter 16, as Map.h says.
#include "Map.h"
#include <algorithm>   // std::find and std::stable_sort, for where places
                       // lead
#include <array>       // std::array, for a passage's columns
#include <cstddef>     // std::size_t, for places in lists
#include <utility>     // std::pair, for the steps passages take
#include "Catalog.h"
#include "Rng.h"

// From Chapter 16, the map, as Map.h says: the passages first, then each
// place's kind, then each fight's encounter, all from the map's own stream
namespace rules
{

namespace
{

// One passage's columns, from level 1, at its first place, to LEVELS
using Passage = std::array<int, LEVELS>;

// A step a passage takes from one level to the next: from a column to one
// on the level below
using Step = std::pair<int, int>;

// Whether a step from this column to the one beside it would cross one of
// the steps already taken between the same two levels, which it would if
// another goes from that one back across it
bool crosses(const std::vector<Step>& steps, int from, int to)
{
    if (from == to)
    {
        return false;
    }
    return std::find(steps.begin(), steps.end(), Step{to, from}) !=
           steps.end();
}

// Draws PASSAGES passages down through the columns, each step to the
// column below or one beside it, never crossing a step already taken. The
// second starts in another column than the first's
std::vector<Passage> drawPassages(Rng& stream)
{
    // The steps taken between each level and the next, for every passage
    std::vector<std::vector<Step>> steps(LEVELS);
    std::vector<Passage> passages(PASSAGES);
    for (std::size_t one = 0; one < passages.size(); ++one)
    {
        Passage& passage = passages[one];
        if (one == 1)
        {
            // Another column than the first's, each as likely
            const int first = passages[0][0];
            const int column = stream.range(0, COLUMNS - 2);
            passage[0] = column >= first ? column + 1 : column;
        }
        else
        {
            passage[0] = stream.range(0, COLUMNS - 1);
        }
        for (int level = 1; level < LEVELS; ++level)
        {
            const int from = passage[static_cast<std::size_t>(level - 1)];
            std::vector<int> ways;
            for (int to = from - 1; to <= from + 1; ++to)
            {
                const auto between = static_cast<std::size_t>(level - 1);
                if (to >= 0 && to < COLUMNS &&
                    !crosses(steps[between], from, to))
                {
                    ways.push_back(to);
                }
            }
            const int to = ways[static_cast<std::size_t>(
                stream.range(0, static_cast<int>(ways.size()) - 1))];
            passage[static_cast<std::size_t>(level)] = to;
            steps[static_cast<std::size_t>(level - 1)].push_back(
                Step{from, to});
        }
    }
    return passages;
}

// The places the passages pass through, level by level and from left to
// right, each leading wherever a passage goes on from it, with the boss
// last. Each place is a Fight until its kind is drawn
std::vector<Place> placesOf(const std::vector<Passage>& passages)
{
    std::vector<Place> places;
    for (int level = 1; level <= LEVELS; ++level)
    {
        const auto at = static_cast<std::size_t>(level - 1);
        for (int column = 0; column < COLUMNS; ++column)
        {
            Place place{level, column, PlaceKind::Fight, {}, ""};
            bool passed = false;
            for (const Passage& passage : passages)
            {
                if (passage[at] != column)
                {
                    continue;
                }
                passed = true;
                const int next =
                    level == LEVELS ? BOSS_COLUMN : passage[at + 1];
                if (std::find(place.next.begin(), place.next.end(), next) ==
                    place.next.end())
                {
                    place.next.push_back(next);
                }
            }
            if (passed)
            {
                // From Chapter 25, a stable sort, which orders them the same
                // in every standard library, as docs/SAME.md says
                std::stable_sort(place.next.begin(), place.next.end());
                places.push_back(place);
            }
        }
    }
    places.push_back(
        Place{BOSS_LEVEL, BOSS_COLUMN, PlaceKind::Boss, {}, ""});
    return places;
}

// Whether any place on the level above this one leads to it and is of
// this kind
bool ledToFrom(const std::vector<Place>& places, const Place& place,
               PlaceKind kind)
{
    for (const Place& above : places)
    {
        if (above.level == place.level - 1 && above.kind == kind &&
            std::find(above.next.begin(), above.next.end(), place.column) !=
                above.next.end())
        {
            return true;
        }
    }
    return false;
}

// The kind drawn for a place the design leaves to chance, from the weights
// of the kinds that may go there, or a Fight when none of them has a weight
// above 0
PlaceKind drawKind(const std::vector<Place>& places, const Place& place,
                   const PlaceWeights& weights, Rng& stream)
{
    const std::pair<PlaceKind, int> all[] = {
        {PlaceKind::Fight, weights.fight},
        {PlaceKind::HardFight, weights.hardFight},
        {PlaceKind::Discovery, weights.discovery},
        {PlaceKind::Trader, weights.trader},
        {PlaceKind::Camp, weights.camp},
        {PlaceKind::Cache, weights.cache}};
    std::vector<PlaceKind> kinds;
    std::vector<int> shares;
    for (const auto& [kind, weight] : all)
    {
        const bool barred =
            (kind == PlaceKind::HardFight &&
             place.level < FIRST_HARD_LEVEL) ||
            (kind == PlaceKind::Camp &&
             (place.level == CAMP_LEVEL - 1 ||
              ledToFrom(places, place, PlaceKind::Camp))) ||
            (kind == PlaceKind::Trader &&
             ledToFrom(places, place, PlaceKind::Trader));
        if (!barred && weight > 0)
        {
            kinds.push_back(kind);
            shares.push_back(weight);
        }
    }
    if (kinds.empty())
    {
        return PlaceKind::Fight;
    }
    return kinds[static_cast<std::size_t>(stream.pick(shares))];
}

// Gives each place its kind, level by level from the top: the design's on
// the levels it fixes, and the others drawn
void drawKinds(std::vector<Place>& places, const PlaceWeights& weights,
               Rng& stream)
{
    for (Place& place : places)
    {
        if (place.kind == PlaceKind::Boss)
        {
            continue;
        }
        if (place.level == 1)
        {
            place.kind = PlaceKind::Fight;
        }
        else if (place.level == CACHE_LEVEL)
        {
            place.kind = PlaceKind::Cache;
        }
        else if (place.level == CAMP_LEVEL)
        {
            place.kind = PlaceKind::Camp;
        }
        else
        {
            place.kind = drawKind(places, place, weights, stream);
        }
    }
}

// Gives each fight, hard fight and the boss an encounter of its kind from
// its zone, each as likely, in the catalog's order, or none when its zone
// has none, which draws no number
void drawEncounters(std::vector<Place>& places, const Catalog& catalog,
                    Rng& stream)
{
    for (Place& place : places)
    {
        if (place.kind != PlaceKind::Fight &&
            place.kind != PlaceKind::HardFight &&
            place.kind != PlaceKind::Boss)
        {
            continue;
        }
        const Zone zone =
            place.kind == PlaceKind::Boss ? Zone::Deep : zoneOf(place.level);
        std::vector<std::string> ids;
        for (const auto& [id, encounter] : catalog.encounters)
        {
            if (encounter.kind == place.kind && encounter.zone == zone)
            {
                ids.push_back(id);
            }
        }
        if (!ids.empty())
        {
            const int last = static_cast<int>(ids.size()) - 1;
            place.encounter =
                ids[static_cast<std::size_t>(stream.range(0, last))];
        }
    }
}

}

Zone zoneOf(int level)
{
    if (level <= ZONE_LEVELS)
    {
        return Zone::Upper;
    }
    return level <= 2 * ZONE_LEVELS ? Zone::Flooded : Zone::Deep;
}

const Place* Map::placeAt(int level, int column) const
{
    for (const Place& place : places)
    {
        if (place.level == level && place.column == column)
        {
            return &place;
        }
    }
    return nullptr;
}

std::uint32_t placeSeed(std::uint32_t runSeed, int level, int column)
{
    // Each place's number, from 1, moves the run's seed by an odd step of
    // its own, so no two places of a run start from the same number, and
    // then the bits are mixed, as streamSeed() mixes them, by steps that
    // each give every number a different one, so their seeds differ too
    const auto number =
        static_cast<std::uint32_t>(level * COLUMNS + column + 1);
    std::uint32_t x = (runSeed ^ 0x5BD1E995u) + 0x632BE5ABu * number;
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

Map makeMap(const Catalog& catalog, const PlaceWeights& weights,
            std::uint32_t seed)
{
    Rng stream(streamSeed(seed, Stream::Map));
    Map map;
    map.places = placesOf(drawPassages(stream));
    drawKinds(map.places, weights, stream);
    drawEncounters(map.places, catalog, stream);
    return map;
}

}
