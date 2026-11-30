#include "Fight.h"
#include <cassert>   // assert, for what the constructor requires

namespace rules
{

namespace
{

// Starts the next turn: its number goes up by 1, and an event says so
void startTurn(FightState& state, std::vector<Event>& events)
{
    ++state.turn;
    events.push_back(Event{EventKind::TurnStarted, HERO, state.turn});
}

// Ends the hero's turn and starts the next one. Chapter 7 puts the
// enemies' turn in between
void endTurn(FightState& state, std::vector<Event>& events)
{
    events.push_back(Event{EventKind::TurnEnded, HERO, 0});
    startTurn(state, events);
}

}

Fight::Fight(const Catalog& catalog, const FightSetup& setup)
    : catalog_(&catalog)
{
    state_.health = setup.health;
    state_.maxHealth = setup.maxHealth;
    for (const std::string& id : setup.enemies)
    {
        // The setup must only name enemies the catalog has, as
        // checkSetup() makes sure. If it names another, Debug builds stop
        // here and Release builds leave it out
        const EnemyDef* def = catalog.findEnemy(id);
        assert(def != nullptr);
        if (def == nullptr)
        {
            continue;
        }

        Enemy enemy;
        enemy.id = id;
        enemy.health = def->health;
        enemy.maxHealth = def->health;
        state_.enemies.push_back(enemy);
    }

    events_.push_back(Event{EventKind::FightStarted, HERO, 0});
    startTurn(state_, events_);
}

bool Fight::canApply(const Choice& choice) const
{
    if (state_.over)
    {
        return false;
    }
    switch (choice.kind)
    {
    case ChoiceKind::EndTurn:
        return true;
    }
    return false;
}

bool Fight::apply(const Choice& choice)
{
    if (!canApply(choice))
    {
        return false;
    }

    choices_.push_back(choice);
    switch (choice.kind)
    {
    case ChoiceKind::EndTurn:
        endTurn(state_, events_);
        break;
    }
    return true;
}

const FightState& Fight::state() const
{
    return state_;
}

const std::vector<Event>& Fight::events() const
{
    return events_;
}

const std::vector<Choice>& Fight::choices() const
{
    return choices_;
}

std::string checkSetup(const Catalog& catalog, const FightSetup& setup)
{
    if (setup.enemies.empty())
    {
        return "The setup names no enemies";
    }
    for (const std::string& id : setup.enemies)
    {
        if (catalog.findEnemy(id) == nullptr)
        {
            return "The setup names \"" + id +
                   "\", which isn't an enemy in the catalog";
        }
    }
    return "";
}

}
