// The fight's log as entries: everything that's happened, the oldest first,
// with every hit's and Guard's number explained.
#pragma once
#include <string>    // std::string, for an entry's text
#include <vector>    // std::vector, for the events and the entries
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/View.h"

namespace screen
{

// One entry in the fight's log: what it says, and whether it's a heading,
// as the start and the end of the fight are, and the start of each turn
struct LogEntry
{
    std::string text;
    bool heading = false;
};

// Everything that's happened in the fight, as its log lists it, the oldest
// first: an entry for each event, as eventText() says it, but a hit's or a
// Guard's, whose number explainedText() explains from its parts. A run of
// cards drawn is one entry, as in "You draw Pick Swing, Brace and Brace",
// and so is a run of cards going on the discard pile. The View names
// everyone, as it is now, and the catalog says what each card, move and
// find is called
std::vector<LogEntry> logEntries(const std::vector<rules::Event>& events,
                                 const rules::FightView& view,
                                 const rules::Catalog& catalog);

}
