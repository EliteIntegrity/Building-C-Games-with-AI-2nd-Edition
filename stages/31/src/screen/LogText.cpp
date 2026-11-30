// How logEntries() makes the fight's log from its events, as LogText.h
// says.
#include "LogText.h"
#include <cstddef>   // std::size_t, for places in the events
#include "EventText.h"
#include "PartText.h"

namespace screen
{

namespace
{

// A card's name, from the catalog, or its id when the catalog doesn't
// have it
std::string cardName(const rules::Card& card, const rules::Catalog& catalog)
{
    const rules::CardDef* def = catalog.findCard(card.id);
    return def != nullptr ? def->name : card.id;
}

// Names as a list in a sentence: "A", "A and B", or "A, B and C"
std::string joined(const std::vector<std::string>& names)
{
    std::string text;
    for (std::size_t place = 0; place < names.size(); ++place)
    {
        if (place > 0)
        {
            text += place + 1 == names.size() ? " and " : ", ";
        }
        text += names[place];
    }
    return text;
}

// What a run of draws, or of cards going on the discard pile, says, from
// these events, all of that one kind
std::string runText(const std::vector<rules::Event>& run,
                    const rules::Catalog& catalog)
{
    std::vector<std::string> names;
    for (const rules::Event& event : run)
    {
        names.push_back(cardName(event.card, catalog));
    }
    if (run.front().kind == rules::EventKind::Drew)
    {
        return "You draw " + joined(names);
    }
    return joined(names) +
           (names.size() == 1 ? " goes" : " go") + " on the discard pile";
}

// Whether the log shows this event as a heading: the fight's start and
// end, and each turn's start
bool isHeading(rules::EventKind kind)
{
    return kind == rules::EventKind::FightStarted ||
           kind == rules::EventKind::TurnStarted ||
           kind == rules::EventKind::FightWon ||
           kind == rules::EventKind::FightLost;
}

}

std::vector<LogEntry> logEntries(const std::vector<rules::Event>& events,
                                 const rules::FightView& view,
                                 const rules::Catalog& catalog)
{
    std::vector<LogEntry> entries;
    std::size_t at = 0;
    while (at < events.size())
    {
        const rules::Event& event = events[at];
        const rules::EventKind kind = event.kind;
        if (kind == rules::EventKind::Drew ||
            kind == rules::EventKind::Discarded)
        {
            std::vector<rules::Event> run;
            while (at < events.size() && events[at].kind == kind)
            {
                run.push_back(events[at]);
                ++at;
            }
            entries.push_back(LogEntry{runText(run, catalog)});
            continue;
        }

        // A find keeps the hero at 1 just as a hit or a Bleed would take
        // the last, and it breaks just after the event that says so
        if (kind == rules::EventKind::Damaged ||
            kind == rules::EventKind::GuardGained)
        {
            const bool saved = kind == rules::EventKind::Damaged &&
                               event.who == rules::HERO &&
                               at + 1 < events.size() &&
                               events[at + 1].kind ==
                                   rules::EventKind::FindBroke;
            entries.push_back(
                LogEntry{explainedText(event, saved, view, catalog)});
        }
        else
        {
            entries.push_back(LogEntry{eventText(event, view, catalog),
                                       isHeading(kind)});
        }
        ++at;
    }
    return entries;
}

}
