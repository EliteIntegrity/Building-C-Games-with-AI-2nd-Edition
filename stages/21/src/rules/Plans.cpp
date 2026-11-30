// How each enemy plans its move as the hero's turn starts, as Fight.h says:
// the parts of FightSteps that ask an enemy's rules, follow its pattern and
// pick its chances' moves. Planning makes no event, and draws a number from
// the fight stream only where a chance is named
#include <algorithm>   // std::find, to tell whether a rule has acted
#include <cassert>     // assert, for a chance's weights
#include <cstddef>     // std::size_t, for places in the fight
#include <vector>      // std::vector, for a chance's weights
#include "FightSteps.h"

namespace rules
{

void FightSteps::planMoves(std::size_t present)
{
    for (std::size_t place = 0; place < present; ++place)
    {
        if (state_.enemies[place].health > 0)
        {
            plan(static_cast<int>(place));
        }
    }
}

void FightSteps::plan(int enemy)
{
    const auto place = static_cast<std::size_t>(enemy);
    state_.enemies[place].planned.clear();
    const EnemyDef* def = catalog_.findEnemy(state_.enemies[place].id);
    if (def == nullptr)
    {
        return;
    }

    // Its rules are asked in their order. The first that hasn't acted and
    // holds now acts, and never acts again
    for (std::size_t rule = 0; rule < def->rules.size(); ++rule)
    {
        const int number = static_cast<int>(rule);
        const std::vector<int>& used = state_.enemies[place].rulesUsed;
        const bool acted =
            std::find(used.begin(), used.end(), number) != used.end();
        if (acted || !ruleHolds(def->rules[rule].when, enemy))
        {
            continue;
        }
        state_.enemies[place].rulesUsed.push_back(number);
        state_.enemies[place].planned = moveNamed(*def, def->rules[rule].move);
        return;
    }

    // If none acts, what its pattern names at its place plans the move. Its
    // place moves on only as it makes the move
    if (def->pattern.empty())
    {
        return;
    }
    const std::size_t at =
        static_cast<std::size_t>(state_.enemies[place].patternPlace) %
        def->pattern.size();
    state_.enemies[place].planned = moveNamed(*def, def->pattern[at]);
}

bool FightSteps::ruleHolds(When when, int enemy) const
{
    const Enemy& planner = state_.enemies[static_cast<std::size_t>(enemy)];
    switch (when)
    {
    case When::HealthBelowHalf:
        // Half its most is rounded down, as every half is
        return planner.health < planner.maxHealth / 2;
    case When::Alone:
        for (std::size_t other = 0; other < state_.enemies.size(); ++other)
        {
            if (static_cast<int>(other) != enemy &&
                state_.enemies[other].health > 0)
            {
                return false;
            }
        }
        return true;
    case When::InDark:
        return state_.light == 0;
    }
    return false;
}

std::string FightSteps::moveNamed(const EnemyDef& enemy, const std::string& id)
{
    if (enemy.findMove(id) != nullptr)
    {
        return id;
    }
    for (const ChanceDef& chance : enemy.chances)
    {
        if (chance.id != id)
        {
            continue;
        }

        // The move is picked here and nowhere else, with the picks' weights
        // in their order. The data gives a chance at least one pick, each
        // with a weight of at least 1, as pick() needs. If a chance breaks
        // that, Debug builds stop here, and Release builds plan nothing
        std::vector<int> weights;
        for (const Pick& pick : chance.picks)
        {
            assert(pick.weight >= 1);
            if (pick.weight < 1)
            {
                return "";
            }
            weights.push_back(pick.weight);
        }
        assert(!weights.empty());
        if (weights.empty())
        {
            return "";
        }
        const int picked = state_.fightStream.pick(weights);
        return chance.picks[static_cast<std::size_t>(picked)].move;
    }
    return "";
}

}
