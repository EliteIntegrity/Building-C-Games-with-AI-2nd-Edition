// The moments of a fight, and the triggers that act at them, as Fight.h
// says: the parts of FightSteps that decide whose triggers act at each
// moment, in what order, and when one passes a trigger by. Each moment comes
// from one place in the steps: FightStart in start(), TurnStart in
// startTurn(), TurnEnd and CardPlayed in endTurn() and play(), LightChanged
// and LightFell in setLight(), Hurt and EnemyDied in loseHealth(), and
// FightEnd in ended()
#include <algorithm>   // std::find, to tell whether a trigger is acting
#include <cstddef>     // std::size_t, for places in the fight
#include <string>      // std::string, for the id of a trigger's holder
#include "Amounts.h"
#include "FightSteps.h"

namespace rules
{

void FightSteps::moment(Moment moment, int who)
{
    // Only the enemies in the fight as the moment comes act at it, so one
    // called in while it's dealt with doesn't
    const std::size_t present = state_.enemies.size();

    // Hurt is only for the hurt one's triggers: the hero's finds' and
    // Gear's, or the enemy's own. EnemyDied is for every other holder. The
    // rest are for everyone, and PlaceEntered never comes in a fight
    const bool heroActs = moment != Moment::Hurt || who == HERO;
    if (heroActs)
    {
        for (std::size_t find = 0; find < state_.finds.size(); ++find)
        {
            const FindDef* def = catalog_.findFind(state_.finds[find].id);
            if (def != nullptr)
            {
                actAt(moment,
                      Holder{Holder::Kind::Find, static_cast<int>(find)},
                      def->triggers);
            }
        }
        for (std::size_t gear = 0; gear < state_.inPlay.size(); ++gear)
        {
            const CardDef* def = catalog_.findCard(state_.inPlay[gear].id);
            if (def != nullptr)
            {
                actAt(moment,
                      Holder{Holder::Kind::Gear, static_cast<int>(gear)},
                      def->triggers);
            }
        }
    }

    for (std::size_t enemy = 0; enemy < present; ++enemy)
    {
        const int place = static_cast<int>(enemy);
        const bool hurtOther = moment == Moment::Hurt && place != who;
        const bool ownDeath = moment == Moment::EnemyDied && place == who;
        const EnemyDef* def = catalog_.findEnemy(state_.enemies[enemy].id);
        if (def != nullptr && !hurtOther && !ownDeath)
        {
            actAt(moment, Holder{Holder::Kind::Enemy, place}, def->triggers);
        }
    }
}

void FightSteps::actAt(Moment moment, const Holder& holder,
                       const std::vector<Trigger>& triggers)
{
    // Whether the holder can act is asked as each trigger's turn comes, and
    // a trigger that's acting already lets the moment pass it by
    for (std::size_t place = 0; place < triggers.size() && !beaten_; ++place)
    {
        const Acting trigger{holder, static_cast<int>(place)};
        const bool acting =
            std::find(acting_.begin(), acting_.end(), trigger) !=
            acting_.end();
        if (triggers[place].moment == moment && canAct(holder) && !acting)
        {
            act(holder, static_cast<int>(place), triggers[place]);
        }
    }
}

bool FightSteps::canAct(const Holder& holder) const
{
    const auto place = static_cast<std::size_t>(holder.place);
    switch (holder.kind)
    {
    case Holder::Kind::Find:
        return !state_.finds[place].broken;
    case Holder::Kind::Gear:
        return true;
    case Holder::Kind::Enemy:
        return state_.enemies[place].health > 0;
    }
    return false;
}

std::string FightSteps::sourceOf(const Holder& holder) const
{
    const auto place = static_cast<std::size_t>(holder.place);
    switch (holder.kind)
    {
    case Holder::Kind::Find:
        return state_.finds[place].id;
    case Holder::Kind::Gear:
        return state_.inPlay[place].id;
    case Holder::Kind::Enemy:
        return "";
    }
    return "";
}

void FightSteps::act(const Holder& holder, int place, const Trigger& trigger)
{
    acting_.push_back(Acting{holder, place});

    // A find's FindWoke comes just before the first of its effects whose
    // condition holds, so a trigger none of whose effects can act makes no
    // event. Its numbers come from the find or the Gear card, which is kept
    // here, apart from the state, which its effects can change
    const bool enemy = holder.kind == Holder::Kind::Enemy;
    const int self = enemy ? holder.place : HERO;
    const std::string source = sourceOf(holder);
    bool woke = false;
    for (const Effect& effect : trigger.effects)
    {
        if (beaten_)
        {
            break;
        }
        if (!conditionHolds(effect, state_.light))
        {
            continue;
        }
        if (holder.kind == Holder::Kind::Find && !woke)
        {
            events_.push_back(Event{EventKind::FindWoke, HERO, holder.place});
            woke = true;
        }
        carryOutTimes(effect, self, NO_TARGET, source);
    }
    acting_.pop_back();
}

}
