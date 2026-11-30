// The helpers for Chapter 11's tests, as Chapter11Helpers.h gives them.
#include "Chapter11Helpers.h"
#include <cstddef>   // std::size_t, for how many names a list has

using namespace rules;

namespace
{

// The words eventText() writes for a status and a pile
const char* const STATUS_NAMES[] = {"might", "footing", "bleed", "shaken",
                                    "exposed"};
const char* const PILE_NAMES[] = {"hand", "discard_pile"};

// The names eventText() writes for the kinds of event, in their order, with
// Chapter 12's Arrived and then Chapter 14's HealthSet last
const char* const EVENT_NAMES[] = {
    "FightStarted",  "TurnStarted",    "TurnEnded",   "Drew",
    "Played",        "Discarded",      "DrawPileRefilled",
    "Shuffled",      "StaminaChanged", "LightChanged", "GuardGained",
    "GuardLost",     "Damaged",        "Died",        "EnemyMoved",
    "FightWon",      "FightLost",      "UsedUp",      "PutInPlay",
    "CardAdded",     "Healed",         "StatusChanged", "FindWoke",
    "FindBroke",     "Arrived",        "HealthSet"};

// The name of the word at this place among these, or the place itself
template <std::size_t Count>
std::string nameAt(int place, const char* const (&names)[Count])
{
    if (place >= 0 && place < static_cast<int>(Count))
    {
        return names[place];
    }
    return std::to_string(place);
}

// A card as eventText() writes it, as in brace#3
std::string cardText(const Card& card)
{
    return card.id + "#" + std::to_string(card.number);
}

}

FightSetup setupWithFinds(const std::vector<std::string>& deck,
                          const std::vector<std::string>& enemies,
                          const std::vector<std::string>& finds)
{
    FightSetup setup = setupWith(deck, enemies);
    setup.finds = finds;
    return setup;
}

std::vector<Event> eventsOf(const std::vector<Event>& events, EventKind kind)
{
    std::vector<Event> found;
    for (const Event& event : events)
    {
        if (event.kind == kind)
        {
            found.push_back(event);
        }
    }
    return found;
}

std::vector<int> whosOf(const std::vector<Event>& events, EventKind kind)
{
    std::vector<int> whos;
    for (const Event& event : eventsOf(events, kind))
    {
        whos.push_back(event.who);
    }
    return whos;
}

std::vector<StatusChange> statusChanges(const std::vector<Event>& events)
{
    std::vector<StatusChange> changes;
    for (const Event& event : eventsOf(events, EventKind::StatusChanged))
    {
        changes.push_back(StatusChange{event.who, event.status, event.amount});
    }
    return changes;
}

std::string eventText(const Event& event)
{
    std::string text = nameAt(static_cast<int>(event.kind), EVENT_NAMES);
    if (event.who != HERO)
    {
        text += " @" + std::to_string(event.who);
    }
    switch (event.kind)
    {
    case EventKind::FightStarted:
    case EventKind::TurnEnded:
    case EventKind::Died:
    case EventKind::FightWon:
    case EventKind::FightLost:
        return text;
    case EventKind::Drew:
    case EventKind::Played:
    case EventKind::Discarded:
    case EventKind::UsedUp:
    case EventKind::PutInPlay:
        return text + " " + cardText(event.card);
    case EventKind::CardAdded:
        return text + " " + cardText(event.card) + " " +
               nameAt(static_cast<int>(event.pile), PILE_NAMES);
    case EventKind::StatusChanged:
        return text + " " +
               nameAt(static_cast<int>(event.status), STATUS_NAMES) + " " +
               std::to_string(event.amount);
    case EventKind::Damaged:
        text += " " + std::to_string(event.amount);
        if (event.blocked != 0)
        {
            text += " blocked " + std::to_string(event.blocked);
        }
        return text;
    default:
        return text + " " + std::to_string(event.amount);
    }
}

std::vector<std::string> eventTexts(const std::vector<Event>& events,
                                    const std::vector<EventKind>& only)
{
    std::vector<std::string> texts;
    for (const Event& event : events)
    {
        bool wanted = only.empty();
        for (const EventKind kind : only)
        {
            wanted = wanted || event.kind == kind;
        }
        if (wanted)
        {
            texts.push_back(eventText(event));
        }
    }
    return texts;
}

namespace doctest
{

String StringMaker<StatusChange>::convert(const StatusChange& change)
{
    const std::string text =
        "{" + std::to_string(change.who) + " " +
        nameAt(static_cast<int>(change.status), STATUS_NAMES) + " " +
        std::to_string(change.amount) + "}";
    return String(text.c_str());
}

String StringMaker<StatusPoints>::convert(const StatusPoints& points)
{
    // The fields one by one, so a broken operator[] can't hide a status
    const int each[] = {points.might, points.footing, points.bleed,
                        points.shaken, points.exposed};
    std::string text;
    for (int place = 0; place < 5; ++place)
    {
        if (each[place] != 0)
        {
            text += (text.empty() ? "" : ", ") +
                    nameAt(place, STATUS_NAMES) + " " +
                    std::to_string(each[place]);
        }
    }
    return String(("{" + text + "}").c_str());
}

}
