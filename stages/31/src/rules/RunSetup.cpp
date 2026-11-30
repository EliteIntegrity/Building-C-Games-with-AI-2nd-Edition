// The setups a run starts from, from Chapter 16, the checks they must pass,
// and a run's state as text.
#include "Run.h"
#include <algorithm>   // std::find, for where places lead
#include <cstddef>     // std::size_t, for places in the map

// From Chapter 16: the setups a run starts from, as Run.h says, the one the
// game starts and the checks every setup must pass, and a run's state as
// text, for its tests and its hash
namespace rules
{

namespace
{

// Text in double quotes, so an empty id still shows
std::string quoted(const std::string& text)
{
    return "\"" + text + "\"";
}

// A list of ids as text, in order
std::string idsText(const std::vector<std::string>& ids)
{
    std::string text = "[";
    for (const std::string& id : ids)
    {
        text += " " + quoted(id);
    }
    return text + " ]";
}

// A trader's wares as text, in order, each with its price, and whether
// it's sold
std::string waresText(const std::vector<Ware>& wares)
{
    std::string text = "[";
    for (const Ware& ware : wares)
    {
        text += " " + quoted(ware.id) + " " + std::to_string(ware.price) +
                (ware.sold ? " sold" : "");
    }
    return text + " ]";
}

// The map as text, a place to a line
std::string mapText(const Map& map)
{
    std::string text = "map (" + std::to_string(map.places.size()) + "):\n";
    for (const Place& place : map.places)
    {
        text += "  " + std::to_string(place.level) + " " +
                std::to_string(place.column) + " kind " +
                std::to_string(static_cast<int>(place.kind)) + " next [";
        for (const int next : place.next)
        {
            text += " " + std::to_string(next);
        }
        text += " ] " + quoted(place.encounter) + "\n";
    }
    return text;
}

// What's wrong with where a place on the map leads, or ""
std::string passagesProblem(const Map& map, const Place& place)
{
    const std::string at = "the place at level " +
                           std::to_string(place.level) + ", column " +
                           std::to_string(place.column);
    if (place.level == LEVELS)
    {
        return place.next == std::vector<int>{BOSS_COLUMN}
                   ? ""
                   : at + " doesn't lead to the boss alone";
    }
    if (place.next.empty())
    {
        return at + " leads nowhere";
    }
    for (std::size_t one = 0; one < place.next.size(); ++one)
    {
        const int next = place.next[one];
        if (next < place.column - 1 || next > place.column + 1 ||
            (one > 0 && next <= place.next[one - 1]) ||
            map.placeAt(place.level + 1, next) == nullptr)
        {
            return at + " leads to column " + std::to_string(next) +
                   ", which it can't";
        }
    }
    return "";
}

// What's wrong with the map's layout and passages, as Map says, or ""
std::string mapProblem(const Map& map)
{
    const std::vector<Place>& places = map.places;
    if (places.empty() || places.back().level != BOSS_LEVEL ||
        places.back().column != BOSS_COLUMN ||
        places.back().kind != PlaceKind::Boss || !places.back().next.empty())
    {
        return "the map doesn't end with the boss, in the middle below it";
    }
    for (std::size_t place = 0; place < places.size(); ++place)
    {
        const Place& here = places[place];
        if (place > 0 && (places[place - 1].level > here.level ||
                          (places[place - 1].level == here.level &&
                           places[place - 1].column >= here.column)))
        {
            return "the map's places are out of order, or one is twice";
        }
        if (here.column < 0 || here.column >= COLUMNS ||
            (here.level != BOSS_LEVEL &&
             (here.level < 1 || here.level > LEVELS)) ||
            (here.kind == PlaceKind::Boss) != (place + 1 == places.size()))
        {
            return "the map has a place where none can be";
        }
    }
    for (int level = 1; level <= LEVELS; ++level)
    {
        bool found = false;
        for (const Place& place : places)
        {
            found = found || place.level == level;
        }
        if (!found)
        {
            return "level " + std::to_string(level) + " has no place";
        }
    }
    for (const Place& place : places)
    {
        if (place.level > LEVELS)
        {
            continue;
        }
        const std::string problem = passagesProblem(map, place);
        if (!problem.empty())
        {
            return problem;
        }
        bool ledTo = place.level == 1;
        for (const Place& above : places)
        {
            ledTo = ledTo ||
                    (above.level == place.level - 1 &&
                     std::find(above.next.begin(), above.next.end(),
                               place.column) != above.next.end());
        }
        if (!ledTo)
        {
            return "the place at level " + std::to_string(place.level) +
                   ", column " + std::to_string(place.column) +
                   " is led to from nowhere";
        }
    }
    return "";
}

// What's wrong with the encounters the map's fights are against, or ""
std::string encountersProblem(const Catalog& catalog, const Map& map)
{
    for (const Place& place : map.places)
    {
        if (place.kind != PlaceKind::Fight &&
            place.kind != PlaceKind::HardFight &&
            place.kind != PlaceKind::Boss)
        {
            continue;
        }
        const EncounterDef* encounter =
            catalog.findEncounter(place.encounter);
        const std::string at = "the fight at level " +
                               std::to_string(place.level) + ", column " +
                               std::to_string(place.column);
        if (encounter == nullptr || encounter->kind != place.kind)
        {
            return at + " has no encounter of its kind";
        }
        if (encounter->enemies.empty() ||
            encounter->enemies.size() > static_cast<std::size_t>(MOST_ENEMIES))
        {
            return at + " has too few or too many enemies";
        }
        for (const std::string& enemy : encounter->enemies)
        {
            if (catalog.findEnemy(enemy) == nullptr)
            {
                return at + " names " + quoted(enemy) +
                       ", which isn't an enemy";
            }
        }
    }
    return "";
}

}

std::string RunState::describe() const
{
    std::string text = "phase " + std::to_string(static_cast<int>(phase)) +
                       "\nhealth " + std::to_string(health) + " of " +
                       std::to_string(maxHealth) + "\nsilver " +
                       std::to_string(silver) + "\nlamp " +
                       std::to_string(lamp) + "\ndeck " + idsText(deck) +
                       "\nfinds [";
    for (const Find& find : finds)
    {
        text += " " + quoted(find.id) + (find.broken ? " broken" : "");
    }
    text += " ]\n" + mapText(map) + "at " + std::to_string(level) + " " +
            std::to_string(column) + "\noffer " + idsText(offer) +
            "\nstock cards " + waresText(stock.cards) + " finds " +
            waresText(stock.finds) + " leave " +
            std::to_string(stock.leavePrice) + (stock.left ? " left" : "") +
            "\ndiscovery " + quoted(discovery) + "\ndiscoveries " +
            idsText(discoveries) + "\nseed " + std::to_string(seed) +
            ", stream used " + std::to_string(stream.used()) + "\n";

    // From Chapter 31, the pack, only when it holds something
    if (!pack.empty())
    {
        text += "pack " + idsText(pack) + "\n";
    }
    return text;
}

std::string checkRunSetup(const Catalog& catalog, const RunSetup& setup)
{
    for (const std::string& id : setup.deck)
    {
        if (catalog.findCard(id) == nullptr)
        {
            return "the deck names " + quoted(id) + ", which isn't a card";
        }
    }
    for (const std::string& id : setup.finds)
    {
        if (catalog.findFind(id) == nullptr)
        {
            return "the finds name " + quoted(id) + ", which isn't a find";
        }
    }
    if (setup.pack.size() > static_cast<std::size_t>(PACK_SIZE))
    {
        return "the pack holds more than " + std::to_string(PACK_SIZE) +
               " cards";
    }
    for (const std::string& id : setup.pack)
    {
        const CardDef* card = catalog.findCard(id);
        if (card == nullptr || !card->usedUp)
        {
            return "the pack names " + quoted(id) +
                   ", which isn't a card marked Used up";
        }
    }
    if (setup.maxHealth < 1 || setup.health < 1 ||
        setup.health > setup.maxHealth)
    {
        return "the health must be from 1 to the most health, at least 1";
    }
    if (setup.lamp < 0 || setup.lamp > MAX_LIGHT)
    {
        return "the lamp must be from 0 to " + std::to_string(MAX_LIGHT);
    }
    if (setup.silver < 0)
    {
        return "the silver must be at least 0";
    }
    const std::string map = mapProblem(setup.map);
    if (!map.empty())
    {
        return map;
    }
    const std::string encounters = encountersProblem(catalog, setup.map);
    if (!encounters.empty())
    {
        return encounters;
    }
    for (const Place& place : setup.map.places)
    {
        if (place.kind == PlaceKind::Discovery &&
            catalog.discoveries.empty())
        {
            return "the map has a discovery, but the catalog has none";
        }
    }
    const Place* start = setup.map.placeAt(setup.level, setup.column);
    if (setup.level != 0 &&
        (start == nullptr || start->kind == PlaceKind::Boss))
    {
        return "the run must start above the map, or at a place on it "
               "other than the boss";
    }
    return "";
}

RunSetup newRun(const Catalog& catalog, const RunTuning& tuning,
                const std::vector<std::string>& startingDeck, int health,
                std::uint32_t seed, std::uint64_t fingerprint)
{
    RunSetup setup;
    setup.seed = seed;
    setup.fingerprint = fingerprint;
    setup.tuning = tuning;
    setup.map = makeMap(catalog, tuning.places, seed);
    setup.deck = startingDeck;
    setup.health = health;
    setup.maxHealth = health;
    setup.lamp = tuning.lamp;
    setup.silver = tuning.startingSilver;
    setup.finds = tuning.startingFinds;
    setup.level = 0;
    setup.column = 0;
    setup.shuffleDeck = true;
    return setup;
}

}
