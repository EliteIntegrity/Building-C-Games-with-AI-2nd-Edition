// Which place's music plays where the hero is, its mood, and the cues of
// the run's own events, as RunSound.h says.
#include "RunSound.h"
#include <optional>   // std::optional, for an event that plays nothing
#include <vector>     // std::vector, for the run's events
#include "rules/Map.h"
#include "screen/EventCue.h"

namespace screen::run
{

bool inFight(const std::vector<rules::Event>& events, std::size_t count)
{
    for (std::size_t event = count; event > 0; --event)
    {
        const rules::EventKind kind = events[event - 1].kind;
        if (kind == rules::EventKind::FightStarted)
        {
            return true;
        }
        if (kind == rules::EventKind::FightWon ||
            kind == rules::EventKind::FightLost)
        {
            return false;
        }
    }
    return false;
}

sound::Place placeOf(const rules::RunView& view)
{
    if (view.level >= rules::BOSS_LEVEL)
    {
        return sound::Place::Boss;
    }
    switch (rules::zoneOf(view.level))
    {
    case rules::Zone::Upper:
        return sound::Place::Upper;
    case rules::Zone::Flooded:
        return sound::Place::Middle;
    case rules::Zone::Deep:
        break;
    }
    return sound::Place::Deep;
}

sound::Mood runMood(const rules::RunView& view, int light)
{
    return sound::moodAt(placeOf(view), light);
}

void RunCues::catchUp(const rules::Run& run)
{
    heard_ = run.events().size();
}

void RunCues::hear(const rules::Run& run, const rules::Catalog& catalog)
{
    const std::vector<rules::Event>& events = run.events();
    if (heard_ > events.size())
    {
        heard_ = events.size();
    }

    // From Chapter 22's review, an event is passed over by where it came
    // from, not by its kind: a fight's run from its FightStarted to its
    // FightWon or FightLost, and the rest are the run's own, such as the
    // FindWoke of a find that wakes as the hero arrives at a place
    bool fighting = inFight(events, heard_);
    for (; heard_ < events.size(); ++heard_)
    {
        const rules::Event& event = events[heard_];
        const bool starts = event.kind == rules::EventKind::FightStarted;
        const bool ends = event.kind == rules::EventKind::FightWon ||
                          event.kind == rules::EventKind::FightLost;
        const bool fights = fighting || starts;
        fighting = fights && !ends;
        if (fights)
        {
            continue;
        }
        const std::optional<sound::Cue> cue = eventCue(event, catalog);
        if (cue.has_value())
        {
            sound().play(*cue);
        }
    }
}

}
