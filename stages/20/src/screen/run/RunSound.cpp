#include "RunSound.h"
#include <optional>   // std::optional, for an event that plays nothing
#include <vector>     // std::vector, for the run's events
#include "rules/Map.h"
#include "screen/EventCue.h"

namespace screen::run
{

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
    for (; heard_ < events.size(); ++heard_)
    {
        const rules::Event& event = events[heard_];
        if (event.kind < rules::EventKind::RunStarted)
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
