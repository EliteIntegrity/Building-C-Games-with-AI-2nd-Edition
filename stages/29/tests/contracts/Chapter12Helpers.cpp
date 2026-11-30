// The helpers for Chapter 12's tests, as Chapter12Helpers.h gives them.
#include "Chapter12Helpers.h"
#include <cstddef>   // std::size_t, for places in lists
#include "rules/Rng.h"

using namespace rules;

namespace
{

// The data's words for a rule's when, in the order the rules list them
const char* const WHEN_WORDS[] = {"health_below_half", "alone", "in_dark"};

}

std::vector<std::string> plansOf(const Fight& fight)
{
    std::vector<std::string> plans;
    for (const Enemy& enemy : fight.state().enemies)
    {
        plans.push_back(enemy.planned);
    }
    return plans;
}

std::vector<std::string> movesOf(const Catalog& catalog, const Fight& fight,
                                 const std::vector<Event>& events)
{
    std::vector<std::string> moves;
    for (const Event& event : events)
    {
        if (event.kind != EventKind::EnemyMoved)
        {
            continue;
        }
        const Enemy& enemy =
            fight.state().enemies.at(static_cast<std::size_t>(event.who));
        const EnemyDef* def = catalog.findEnemy(enemy.id);
        REQUIRE(def != nullptr);
        const MoveDef& move =
            def->moves.at(static_cast<std::size_t>(event.amount));
        moves.push_back(std::to_string(event.who) + ":" + move.id);
    }
    return moves;
}

std::vector<int> picksFrom(std::uint32_t seed, const std::vector<int>& weights,
                           int count)
{
    Rng rng(seed);
    std::vector<int> places;
    for (int made = 0; made < count; ++made)
    {
        places.push_back(rng.pick(weights));
    }
    return places;
}

void endTurns(Fight& fight, int count)
{
    for (int ended = 0; ended < count; ++ended)
    {
        REQUIRE(fight.apply(Choice::endTurn()));
    }
}

const ChanceDef* chanceOf(const EnemyDef& enemy, const std::string& id)
{
    for (const ChanceDef& chance : enemy.chances)
    {
        if (chance.id == id)
        {
            return &chance;
        }
    }
    return nullptr;
}

std::string chancesText(const std::vector<ChanceDef>& chances)
{
    std::string text;
    for (const ChanceDef& chance : chances)
    {
        if (!text.empty())
        {
            text += " | ";
        }
        text += chance.id + ":";
        for (std::size_t place = 0; place < chance.picks.size(); ++place)
        {
            text += (place == 0 ? " " : ", ") + chance.picks[place].move +
                    " " + std::to_string(chance.picks[place].weight);
        }
    }
    return text;
}

std::string rulesText(const std::vector<RuleDef>& rules)
{
    std::string text;
    for (const RuleDef& rule : rules)
    {
        if (!text.empty())
        {
            text += "; ";
        }
        const auto when = static_cast<std::size_t>(rule.when);
        text += (when < 3 ? std::string(WHEN_WORDS[when])
                          : "when " + std::to_string(when)) +
                " " + rule.move;
    }
    return text;
}
