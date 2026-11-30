// The front of a run, from Chapter 16, as Run.h says: its choices, handed
// to RunSteps, and its state, View and fight.
#include "Run.h"
#include <cstddef>   // std::size_t, for places in the events
#include "Describe.h"
#include "Hash.h"
#include "RunSteps.h"

// From Chapter 16, a whole run, as Run.h says. A choice is handed to
// RunSteps, which makes it in the run's state, its events and its fight.
// The setups a run starts from, and the run as text, are in RunSetup.cpp
namespace rules
{

namespace
{

// How many levels below the hero's the lamplight shows: the tuning's
// mapSight, and every MapSight perk of the finds that aren't broken
int sightOf(const Catalog& catalog, const RunTuning& tuning,
            const std::vector<Find>& finds)
{
    int sight = tuning.mapSight;
    for (const Find& find : finds)
    {
        const FindDef* def = catalog.findFind(find.id);
        if (find.broken || def == nullptr)
        {
            continue;
        }
        for (const Perk& perk : def->perks)
        {
            sight += perk.kind == PerkKind::MapSight ? perk.amount : 0;
        }
    }
    return sight;
}

// The ids of the run's own events, a line each with its place among all
// the events, which the fight's text of events leaves out, so the run's
// hash takes them in too
std::string runIdsText(const std::vector<Event>& events)
{
    std::string text = "run ids:\n";
    for (std::size_t event = 0; event < events.size(); ++event)
    {
        if (events[event].kind >= EventKind::RunStarted)
        {
            text += "  " + std::to_string(event) + " \"" + events[event].id +
                    "\"\n";
        }
    }
    return text;
}

}

Run::Run(const Catalog& catalog, const RunSetup& setup)
    : catalog_(&catalog), setup_(setup)
{
    state_.phase = RunPhase::Map;
    state_.health = setup.health;
    state_.maxHealth = setup.maxHealth;
    state_.silver = setup.silver;
    state_.lamp = setup.lamp;
    state_.deck = setup.deck;
    for (const std::string& id : setup.finds)
    {
        state_.finds.push_back(Find{id, false});
    }
    state_.pack = setup.pack;
    state_.map = setup.map;
    state_.level = setup.level;
    state_.column = setup.column;
    state_.seed = setup.seed;

    Event started;
    started.kind = EventKind::RunStarted;
    events_.push_back(started);
}

bool Run::canApply(const Choice& choice) const
{
    return RunAllows(*catalog_, state_, fight_).allows(choice);
}

bool Run::apply(const Choice& choice)
{
    if (!canApply(choice))
    {
        return false;
    }
    choices_.push_back(choice);
    RunSteps(*catalog_, setup_, state_, events_, fight_).make(choice);
    return true;
}

const RunState& Run::state() const
{
    return state_;
}

RunView Run::view() const
{
    RunView view;
    view.phase = state_.phase;
    view.health = state_.health;
    view.maxHealth = state_.maxHealth;
    view.silver = state_.silver;
    view.lamp = state_.lamp;
    view.deck = state_.deck;
    view.finds = state_.finds;
    view.level = state_.level;
    view.column = state_.column;
    view.sight = sightOf(*catalog_, setup_.tuning, state_.finds);
    for (const Place& place : state_.map.places)
    {
        PlaceView seen{place.level, place.column, std::nullopt, place.next};
        if (place.level <= state_.level + view.sight ||
            place.kind == PlaceKind::Boss)
        {
            seen.kind = place.kind;
        }
        view.map.push_back(seen);
    }
    view.offer = state_.offer;
    view.stock = state_.stock;
    view.discovery = state_.discovery;
    view.pack = state_.pack;
    return view;
}

const Fight* Run::fight() const
{
    return fight_.has_value() ? &*fight_ : nullptr;
}

const std::vector<Event>& Run::events() const
{
    return events_;
}

const std::vector<Choice>& Run::choices() const
{
    return choices_;
}

std::uint32_t Run::seed() const
{
    return setup_.seed;
}

Record Run::record() const
{
    Record record;
    record.version = RULES_VERSION;
    record.seed = setup_.seed;
    record.choices = choices_;
    record.run = true;
    record.fingerprint = setup_.fingerprint;
    return record;
}

std::uint64_t Run::hash() const
{
    const std::string fight = fight_.has_value()
                                  ? "fight:\n" + fight_->state().describe()
                                  : "no fight\n";
    return fnv1a(state_.describe() + fight + eventsText(events_) +
                 runIdsText(events_));
}

bool replay(Run& run, const Record& record)
{
    if (!record.run || record.version != RULES_VERSION ||
        record.seed != run.seed() ||
        record.fingerprint != run.record().fingerprint ||
        !run.choices().empty())
    {
        return false;
    }
    for (const Choice& choice : record.choices)
    {
        if (!run.apply(choice))
        {
            return false;
        }
    }
    return true;
}

}
