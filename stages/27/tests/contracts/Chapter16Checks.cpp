// The checks of Chapter16Helpers.h that follow a run's events, and that
// hold a map to Map.h's rules and the design's
#include <cstddef>   // std::size_t and std::ptrdiff_t, for places in lists
#include "Chapter16Helpers.h"

using namespace rules;

namespace
{

// The zone a level is in, by the design, as the map's encounters must be
Zone designZone(int level)
{
    if (level <= ZONE_LEVELS)
    {
        return Zone::Upper;
    }
    return level <= 2 * ZONE_LEVELS ? Zone::Flooded : Zone::Deep;
}

// Where a place is, as a problem with it starts: "level 3, column 2: "
std::string at(const Place& place)
{
    return "level " + std::to_string(place.level) + ", column " +
           std::to_string(place.column) + ": ";
}

// The place at this level and column, found without Map::placeAt(), or
// nullptr if there's none
const Place* placeIn(const Map& map, int level, int column)
{
    for (const Place& place : map.places)
    {
        if (place.level == level && place.column == column)
        {
            return &place;
        }
    }
    return nullptr;
}

// Adds what's wrong with the order of the map's places, its levels and its
// boss
void checkLayout(const Map& map, std::vector<std::string>& problems)
{
    for (std::size_t place = 1; place < map.places.size(); ++place)
    {
        const Place& before = map.places[place - 1];
        const Place& here = map.places[place];
        if (before.level > here.level ||
            (before.level == here.level && before.column >= here.column))
        {
            problems.push_back(at(here) + "out of order, or twice");
        }
    }
    for (int level = 1; level <= LEVELS; ++level)
    {
        if (kindsOn(map, level).empty())
        {
            problems.push_back("level " + std::to_string(level) +
                               " has no place");
        }
    }
    if (map.places.empty() || map.places.back().level != BOSS_LEVEL ||
        map.places.back().column != BOSS_COLUMN ||
        map.places.back().kind != PlaceKind::Boss ||
        !map.places.back().next.empty())
    {
        problems.push_back("the boss isn't last, alone, in the middle");
    }
    if (kindsOn(map, 1).size() < 2)
    {
        problems.push_back("level 1 has only one place");
    }
}

// Adds what's wrong with where a place leads, and whether it's led to
void checkPassages(const Map& map, const Place& place,
                   std::vector<std::string>& problems)
{
    if (place.column < 0 || place.column >= COLUMNS)
    {
        problems.push_back(at(place) + "outside the columns");
    }
    if (place.level == LEVELS && place.next != std::vector<int>{BOSS_COLUMN})
    {
        problems.push_back(at(place) + "doesn't lead to the boss alone");
    }
    if (place.level < LEVELS && place.next.empty())
    {
        problems.push_back(at(place) + "leads nowhere");
    }
    for (std::size_t one = 0; place.level < LEVELS && one < place.next.size();
         ++one)
    {
        const int next = place.next[one];
        if (next < place.column - 1 || next > place.column + 1 ||
            placeIn(map, place.level + 1, next) == nullptr ||
            (one > 0 && next <= place.next[one - 1]))
        {
            problems.push_back(at(place) + "leads to " +
                               std::to_string(next) + ", which it can't");
        }
    }
    bool ledTo = place.level == 1;
    for (const Place& above : map.places)
    {
        for (const int next : above.next)
        {
            ledTo = ledTo || (above.level == place.level - 1 &&
                              next == place.column);
        }
    }
    if (!ledTo)
    {
        problems.push_back(at(place) + "is led to from nowhere");
    }
}

// Adds a problem for each pair of passages that cross between a level and
// the next: one going down from a column to the one beside it, and another
// from that one back across it
void checkCrossing(const Map& map, std::vector<std::string>& problems)
{
    for (const Place& left : map.places)
    {
        for (const Place& right : map.places)
        {
            if (left.level != right.level || left.column >= right.column ||
                left.level >= LEVELS)
            {
                continue;
            }
            for (const int leftNext : left.next)
            {
                for (const int rightNext : right.next)
                {
                    if (leftNext > rightNext)
                    {
                        problems.push_back(at(left) + "crosses column " +
                                           std::to_string(right.column));
                    }
                }
            }
        }
    }
}

// Adds what's wrong with a place's kind, by the design's map rules, and
// with its encounter
void checkKind(const Map& map, const Place& place, const Catalog& catalog,
               std::vector<std::string>& problems)
{
    const PlaceKind kind = place.kind;
    if ((place.level == 1 && kind != PlaceKind::Fight) ||
        (place.level == CACHE_LEVEL && kind != PlaceKind::Cache) ||
        (place.level == CAMP_LEVEL && kind != PlaceKind::Camp) ||
        (place.level < FIRST_HARD_LEVEL && kind == PlaceKind::HardFight) ||
        (place.level <= LEVELS && kind == PlaceKind::Boss))
    {
        problems.push_back(at(place) + "has a kind its level can't have");
    }
    for (const int next : place.next)
    {
        const Place* below = placeIn(map, place.level + 1, next);
        if (below != nullptr && below->kind == kind &&
            (kind == PlaceKind::Camp || kind == PlaceKind::Trader))
        {
            problems.push_back(at(place) + "leads to another of its kind");
        }
    }

    const bool fights = kind == PlaceKind::Fight ||
                        kind == PlaceKind::HardFight ||
                        kind == PlaceKind::Boss;
    const EncounterDef* encounter = nullptr;
    const auto found = catalog.encounters.find(place.encounter);
    if (found != catalog.encounters.end())
    {
        encounter = &found->second;
    }
    if (fights && (encounter == nullptr || encounter->kind != kind ||
                   encounter->zone != designZone(place.level)))
    {
        problems.push_back(at(place) + "has no encounter of its own");
    }
    if (!fights && !place.encounter.empty())
    {
        problems.push_back(at(place) + "has an encounter, but no fight");
    }
}

}

std::vector<std::string> mapProblems(const Map& map, const Catalog& catalog)
{
    std::vector<std::string> problems;
    checkLayout(map, problems);
    for (const Place& place : map.places)
    {
        if (place.level <= LEVELS)
        {
            checkPassages(map, place, problems);
        }
        checkKind(map, place, catalog, problems);
    }
    checkCrossing(map, problems);
    return problems;
}

void checkRunEventsAddUp(const Run& run, const RunSetup& setup)
{
    int health = setup.health;
    int silver = setup.silver;
    int lamp = setup.lamp;
    int level = setup.level;
    int column = setup.column;
    std::vector<std::string> deck = setup.deck;
    std::vector<Find> finds;
    for (const std::string& id : setup.finds)
    {
        finds.push_back(Find{id});
    }
    std::vector<std::size_t> inFight;   // the run's places of a fight's finds
    bool won = false;
    bool lost = false;

    for (const Event& event : run.events())
    {
        const bool hero = event.who == HERO;
        const auto place = static_cast<std::size_t>(event.amount);
        switch (event.kind)
        {
        case EventKind::FightStarted:
            inFight.clear();
            for (std::size_t find = 0; find < finds.size(); ++find)
            {
                if (!finds[find].broken)
                {
                    inFight.push_back(find);
                }
            }
            break;
        case EventKind::Damaged:
            health -= hero ? event.amount : 0;
            break;
        case EventKind::Healed:
            health += hero ? event.amount : 0;
            break;
        case EventKind::HealthSet:
            health = hero ? event.amount : health;
            break;
        case EventKind::FindBroke:
            REQUIRE(place < inFight.size());
            finds[inFight[place]].broken = true;
            break;
        case EventKind::Moved:
            ++level;
            column = event.amount;
            break;
        case EventKind::SilverChanged:
            CHECK(event.amount != 0);
            silver += event.amount;
            break;
        case EventKind::FindGained:
            finds.push_back(Find{event.id});
            break;
        case EventKind::CardGained:
            deck.push_back(event.id);
            break;
        case EventKind::CardLeftBehind:
            REQUIRE(place < deck.size());
            CHECK(deck[place] == event.id);
            deck.erase(deck.begin() + static_cast<std::ptrdiff_t>(place));
            break;
        case EventKind::CardMended:
            REQUIRE(place < deck.size());
            deck[place] = event.id;
            break;
        case EventKind::HealthChanged:
            CHECK(event.amount != 0);
            health += event.amount;
            break;
        case EventKind::LampChanged:
            CHECK(event.amount != 0);
            lamp += event.amount;
            break;
        case EventKind::CardsOffered:
            CHECK(event.amount > 0);
            break;
        case EventKind::RunWon:
            won = true;
            break;
        case EventKind::RunLost:
            lost = true;
            break;
        default:
            break;
        }
        CHECK(health >= 0);
        CHECK(health <= setup.maxHealth);
        CHECK(silver >= 0);
    }

    const RunState& state = run.state();
    if (state.phase == RunPhase::Fight)
    {
        REQUIRE(run.fight() != nullptr);
        CHECK(run.fight()->state().health == health);
    }
    else
    {
        CHECK(state.health == health);
    }
    CHECK(state.maxHealth == setup.maxHealth);
    CHECK(state.silver == silver);
    CHECK(state.lamp == lamp);
    CHECK(state.lamp >= 0);
    CHECK(state.lamp <= MAX_LIGHT);
    CHECK(state.deck == deck);
    CHECK(state.finds == finds);
    CHECK(state.level == level);
    CHECK(state.column == column);
    CHECK((state.phase == RunPhase::Won) == won);
    CHECK((state.phase == RunPhase::Lost) == lost);
}
