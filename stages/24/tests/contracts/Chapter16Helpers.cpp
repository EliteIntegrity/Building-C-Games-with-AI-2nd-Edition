// The helpers for Chapter 16's tests, as Chapter16Helpers.h gives them.
#include "Chapter16Helpers.h"
#include <algorithm>   // std::sort, for a fight's cards
#include <cstddef>     // std::size_t and std::ptrdiff_t, for places in lists
#include "Chapter11Helpers.h"

using namespace rules;

namespace
{

// The names of the kinds of place, and of a run's phases, in their order
const char* const PLACE_NAMES[] = {"Fight", "HardFight", "Discovery",
                                   "Trader", "Camp", "Cache", "Boss"};
const char* const PHASE_NAMES[] = {"Map",    "Fight",     "Reward", "Camp",
                                   "Trader", "Discovery", "Won",    "Lost"};

// The name at this place among these, or the place itself
template <std::size_t Count>
std::string nameAt(int place, const char* const (&names)[Count])
{
    if (place >= 0 && place < static_cast<int>(Count))
    {
        return names[place];
    }
    return std::to_string(place);
}

// The zone a level is in, worked out here rather than with zoneOf(), so a
// map's zones are checked against the design itself
Zone zoneAt(int level)
{
    if (level <= ZONE_LEVELS)
    {
        return Zone::Upper;
    }
    return level <= 2 * ZONE_LEVELS ? Zone::Flooded : Zone::Deep;
}

// A place with its level, column and kind, leading to these columns, with
// encounterFor()'s encounter
Place placeOf(int level, int column, PlaceKind kind, std::vector<int> next)
{
    return Place{level, column, kind, next, encounterFor(kind, level)};
}

// The kind for this level from a test map's kinds, a Fight past their end
PlaceKind kindFor(const std::vector<PlaceKind>& kinds, int level)
{
    const std::size_t place = static_cast<std::size_t>(level - 1);
    return place < kinds.size() ? kinds[place] : PlaceKind::Fight;
}

// The boss's place, at the bottom of every map
Place bossPlace()
{
    return placeOf(BOSS_LEVEL, BOSS_COLUMN, PlaceKind::Boss, {});
}

// The choice the simple player makes in a fight: the first card in the
// hand it can play, at the first living enemy if it needs a target, or the
// end of the turn
Choice simpleFightChoice(const Fight& fight)
{
    const FightState& state = fight.state();
    int target = NO_TARGET;
    for (std::size_t place = 0; place < state.enemies.size(); ++place)
    {
        if (state.enemies[place].health > 0)
        {
            target = static_cast<int>(place);
            break;
        }
    }
    const int cards = static_cast<int>(state.hand.size());
    for (int card = 0; card < cards; ++card)
    {
        for (const Choice choice :
             {Choice::play(card, target), Choice::play(card, NO_TARGET)})
        {
            if (fight.canApply(choice))
            {
                return choice;
            }
        }
    }
    return Choice::endTurn();
}

// The first of a discovery's options the run allows, with the first card
// it can be taken with, or nothing allowed, as Choice::option(-1)
Choice simpleOption(const Run& run)
{
    const int deck = static_cast<int>(run.state().deck.size());
    for (int option = 0; option < 3; ++option)
    {
        for (int card = NO_CARD; card < deck; ++card)
        {
            if (run.canApply(Choice::option(option, card)))
            {
                return Choice::option(option, card);
            }
        }
    }
    return Choice::option(-1);
}

// The choice the simple player makes in a run now, as playRunSimply() says
Choice simpleRunChoice(const Run& run)
{
    switch (run.state().phase)
    {
    case RunPhase::Map:
        for (int column = 0; column < COLUMNS; ++column)
        {
            if (run.canApply(Choice::path(column)))
            {
                return Choice::path(column);
            }
        }
        return Choice::path(-1);
    case RunPhase::Fight:
        return run.fight() != nullptr ? simpleFightChoice(*run.fight())
                                      : Choice::endTurn();
    case RunPhase::Reward:
        return Choice::skipCards();
    case RunPhase::Camp:
        return Choice::rest();
    case RunPhase::Trader:
        return Choice::moveOn();
    case RunPhase::Discovery:
        return simpleOption(run);
    default:
        return Choice::endTurn();
    }
}

// The run's own event as runEventText() writes it, from its kind's name
std::string runEventText(const Event& event)
{
    const std::string amount = std::to_string(event.amount);
    switch (event.kind)
    {
    case EventKind::RunStarted:
        return "RunStarted";
    case EventKind::Moved:
        return "Moved " + amount;
    case EventKind::SilverChanged:
        return "SilverChanged " + amount;
    case EventKind::FindGained:
        return "FindGained " + event.id;
    case EventKind::CardGained:
        return "CardGained " + event.id;
    case EventKind::CardLeftBehind:
        return "CardLeftBehind " + amount + " " + event.id;
    case EventKind::CardMended:
        return "CardMended " + amount + " " + event.id;
    case EventKind::HealthChanged:
        return "HealthChanged " + amount;
    case EventKind::LampChanged:
        return "LampChanged " + amount;
    case EventKind::CardsOffered:
        return "CardsOffered " + amount;
    case EventKind::Discovered:
        return "Discovered " + event.id;
    case EventKind::RunWon:
        return "RunWon";
    case EventKind::RunLost:
        return "RunLost";
    default:
        return eventText(event);
    }
}

}

std::string encounterFor(PlaceKind kind, int level)
{
    const char* const zones[] = {"upper", "flooded", "deep"};
    const std::string zone = zones[static_cast<int>(zoneAt(level))];
    switch (kind)
    {
    case PlaceKind::Fight:
        return zone + "_husk";
    case PlaceKind::HardFight:
        return zone + "_pair";
    case PlaceKind::Boss:
        return "boss_dummy";
    default:
        return "";
    }
}

Map lineMap(const std::vector<PlaceKind>& kinds)
{
    Map map;
    for (int level = 1; level <= LEVELS; ++level)
    {
        map.places.push_back(placeOf(level, BOSS_COLUMN,
                                     kindFor(kinds, level), {BOSS_COLUMN}));
    }
    map.places.push_back(bossPlace());
    return map;
}

Map forkMap(const std::vector<PlaceKind>& kinds)
{
    Map map = lineMap(kinds);
    map.places.erase(map.places.begin());
    for (int column = 3; column >= 1; --column)
    {
        map.places.insert(map.places.begin(),
                          placeOf(1, column, PlaceKind::Fight,
                                  {BOSS_COLUMN}));
    }
    return map;
}

Map gridMap()
{
    Map map;
    for (int level = 1; level <= LEVELS; ++level)
    {
        for (int column = 0; column < COLUMNS; ++column)
        {
            const int next = level == LEVELS ? BOSS_COLUMN : column;
            map.places.push_back(
                placeOf(level, column, PlaceKind::Fight, {next}));
        }
    }
    map.places.push_back(bossPlace());
    return map;
}

RunSetup runSetupWith(const Map& map)
{
    RunSetup setup;
    setup.seed = RUN_SEED;
    setup.map = map;
    setup.deck = starterDeck();
    setup.health = 50;
    setup.maxHealth = 50;
    setup.lamp = 6;
    setup.silver = setup.tuning.startingSilver;
    setup.shuffleDeck = false;
    return setup;
}

std::vector<std::string> runEventTexts(const std::vector<Event>& events,
                                       bool fights)
{
    std::vector<std::string> texts;
    for (const Event& event : events)
    {
        if (event.kind >= EventKind::RunStarted || fights)
        {
            texts.push_back(runEventText(event));
        }
    }
    return texts;
}

std::vector<Event> choose(Run& run, const Choice& choice)
{
    const auto before = static_cast<std::ptrdiff_t>(run.events().size());
    REQUIRE(run.canApply(choice));
    REQUIRE(run.apply(choice));
    return std::vector<Event>(run.events().begin() + before,
                              run.events().end());
}

std::vector<std::string> chosen(Run& run, const Choice& choice)
{
    return runEventTexts(choose(run, choice));
}

bool refuses(Run& run, const Choice& choice)
{
    const std::string before = run.state().describe();
    const std::size_t events = run.events().size();
    const std::size_t choices = run.choices().size();
    const std::uint64_t hash = run.hash();
    const bool refused = !run.canApply(choice) && !run.apply(choice);
    return refused && run.state().describe() == before &&
           run.events().size() == events &&
           run.choices().size() == choices && run.hash() == hash;
}

void winFight(Run& run)
{
    REQUIRE(run.state().phase == RunPhase::Fight);
    REQUIRE(run.fight() != nullptr);
    for (int made = 0; made < 1000; ++made)
    {
        if (run.state().phase != RunPhase::Fight)
        {
            return;
        }
        REQUIRE(run.apply(simpleFightChoice(*run.fight())));
    }
    FAIL("The run's fight didn't end in 1,000 choices");
}

void playRunSimply(Run& run)
{
    for (int made = 0; made < 5000; ++made)
    {
        const RunPhase phase = run.state().phase;
        if (phase == RunPhase::Won || phase == RunPhase::Lost)
        {
            return;
        }
        const Choice choice = simpleRunChoice(run);
        REQUIRE_MESSAGE(run.apply(choice), "The simple player is stuck in ",
                        nameAt(static_cast<int>(phase), PHASE_NAMES));
    }
    FAIL("The run didn't end in 5,000 choices");
}

std::vector<std::string> fightDeck(const Fight& fight)
{
    const FightState& state = fight.state();
    std::vector<Card> cards;
    for (const std::vector<Card>* pile :
         {&state.drawPile, &state.hand, &state.discardPile,
          &state.usedUpPile, &state.inPlay})
    {
        cards.insert(cards.end(), pile->begin(), pile->end());
    }
    std::sort(cards.begin(), cards.end(),
              [](const Card& a, const Card& b)
              {
                  return a.number < b.number;
              });
    return idsOf(cards);
}

std::string mapText(const Map& map)
{
    std::string text;
    for (const Place& place : map.places)
    {
        text += std::to_string(place.level) + " " +
                std::to_string(place.column) + " " +
                nameAt(static_cast<int>(place.kind), PLACE_NAMES) + " [";
        for (const int next : place.next)
        {
            text += " " + std::to_string(next);
        }
        text += " ] " + place.encounter + "\n";
    }
    return text;
}

std::vector<PlaceKind> kindsOn(const Map& map, int level)
{
    std::vector<PlaceKind> kinds;
    for (const Place& place : map.places)
    {
        if (place.level == level)
        {
            kinds.push_back(place.kind);
        }
    }
    return kinds;
}

namespace doctest
{

String StringMaker<PlaceKind>::convert(PlaceKind kind)
{
    return String(nameAt(static_cast<int>(kind), PLACE_NAMES).c_str());
}

String StringMaker<RunPhase>::convert(RunPhase phase)
{
    return String(nameAt(static_cast<int>(phase), PHASE_NAMES).c_str());
}

}
