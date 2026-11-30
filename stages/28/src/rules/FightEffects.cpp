// What each effect does in a fight, as Effect.h and Fight.h say: the parts
// of FightSteps that carry effects out, and the changes they make. From
// Chapter 14, a hit and a Guard come with their parts, by and id
#include <algorithm>   // std::min, std::max and std::clamp, for hits, health
                       // and the Light
#include <cassert>     // assert, for the enemy a Summon calls
#include <cstddef>     // std::size_t, for places in the fight
#include <string>      // std::string, for the id of what made a number
#include <utility>     // std::move, to hand an event on
#include "Amounts.h"
#include "FightSteps.h"
#include "PerkRules.h"

namespace rules
{

void FightSteps::carryOut(const Effect& effect, int actor, int chosen,
                          const std::string& source)
{
    // The condition is checked once, as the effect starts
    if (conditionHolds(effect, state_.light))
    {
        carryOutTimes(effect, actor, chosen, source);
    }
}

void FightSteps::carryOutTimes(const Effect& effect, int actor, int chosen,
                               const std::string& source)
{
    for (int done = 0; done < effect.times && !beaten_; ++done)
    {
        switch (effect.kind)
        {
        case EffectKind::Damage:
        case EffectKind::Guard:
        case EffectKind::Heal:
        case EffectKind::ApplyStatus:
            // Nothing lands on someone with no health left, such as an
            // enemy the first of two hits killed
            for (const int who : targets(effect.target, actor, chosen))
            {
                if (beaten_)
                {
                    break;
                }
                if (healthOf(who) > 0)
                {
                    landOn(effect, actor, who, source);
                }
            }
            break;
        case EffectKind::Draw:
            draw(effect.amount);
            break;
        case EffectKind::GainStamina:
            changeStamina(effect.amount);
            break;
        case EffectKind::ChangeLight:
            setLight(state_.light + effect.amount, actor, source);
            break;
        case EffectKind::SetLight:
            setLight(effect.amount, actor, source);
            break;
        case EffectKind::AddCard:
            addCards(effect);
            break;
        case EffectKind::Summon:
            summon(effect);
            break;
        }
    }
}

std::vector<int> FightSteps::targets(Target target, int actor, int chosen)
{
    switch (target)
    {
    case Target::Chosen:
        // An enemy's move and a trigger have no chosen enemy, so this lands
        // on no one
        if (chosen == NO_TARGET)
        {
            return {};
        }
        return {chosen};
    case Target::Self:
        return {actor};
    case Target::Hero:
        return {HERO};
    case Target::AllEnemies:
        return livingEnemies();
    case Target::RandomEnemy:
    {
        // A number is drawn even when one enemy is alive, and none when
        // none is
        const std::vector<int> living = livingEnemies();
        if (living.empty())
        {
            return {};
        }
        const int last = static_cast<int>(living.size()) - 1;
        const int pick = state_.fightStream.range(0, last);
        return {living[static_cast<std::size_t>(pick)]};
    }
    }
    return {};
}

void FightSteps::landOn(const Effect& effect, int actor, int who,
                        const std::string& source)
{
    switch (effect.kind)
    {
    case EffectKind::Damage:
        hit(actor, who, effect.amount, source);
        break;
    case EffectKind::Guard:
        gainGuard(actor, who, effect.amount, source);
        break;
    case EffectKind::Heal:
        heal(who, effect.amount);
        break;
    case EffectKind::ApplyStatus:
        applyStatus(who, effect.status, effect.amount);
        break;
    default:
        break;
    }
}

void FightSteps::hit(int attacker, int who, int amount,
                     const std::string& source)
{
    // The parts are worked out once, here, as the hit lands, and what it
    // deals is what they add up to, before Guard takes any of it
    Event damaged{EventKind::Damaged, who};
    damaged.parts = hitParts(state_, catalog_, amount, attacker, who);
    damaged.by = attacker;
    damaged.id = source;
    const int dealt = partsTotal(damaged.parts);
    int& guard = guardOf(who);
    const int blocked = std::min(guard, dealt);
    guard -= blocked;
    damaged.blocked = blocked;
    loseHealth(who, dealt - blocked, std::move(damaged));
}

void FightSteps::loseHealth(int who, int loss, Event damaged)
{
    // A find with SurviveOnce keeps the hero at 1 health, once, when this
    // would take the last
    int& health = healthOf(who);
    int lost = std::min(health, std::max(loss, 0));
    int saving = -1;
    if (who == HERO && lost > 0 && lost == health)
    {
        saving = savingFind(state_, catalog_);
        if (saving >= 0)
        {
            lost = health - 1;
        }
    }
    health -= lost;
    damaged.amount = lost;
    events_.push_back(std::move(damaged));
    if (saving >= 0)
    {
        state_.finds[static_cast<std::size_t>(saving)].broken = true;
        events_.push_back(Event{EventKind::FindBroke, HERO, saving});
    }

    if (health > 0)
    {
        if (lost > 0)
        {
            moment(Moment::Hurt, who);
        }
        return;
    }

    // The hero has no Died event: FightLost comes once the choice stops. An
    // enemy that dies loses its plan, so it won't move
    if (who == HERO)
    {
        beaten_ = true;
        return;
    }
    state_.enemies[static_cast<std::size_t>(who)].planned.clear();
    events_.push_back(Event{EventKind::Died, who});
    moment(Moment::EnemyDied, who);
}

void FightSteps::gainGuard(int giver, int who, int amount,
                          const std::string& source)
{
    Event gained{EventKind::GuardGained, who};
    gained.parts = guardParts(state_, amount, giver);
    gained.by = giver;
    gained.id = source;
    const int given = partsTotal(gained.parts);
    if (given <= 0)
    {
        return;
    }
    guardOf(who) += given;
    gained.amount = given;
    events_.push_back(std::move(gained));
}

void FightSteps::heal(int who, int amount)
{
    int& health = healthOf(who);
    const int healed = std::clamp(maxHealthOf(who) - health, 0,
                                  std::max(amount, 0));
    if (healed == 0)
    {
        return;
    }
    health += healed;
    events_.push_back(Event{EventKind::Healed, who, healed});
}

void FightSteps::applyStatus(int who, Status status, int amount)
{
    if (amount == 0)
    {
        return;
    }
    statusesOf(who)[status] += amount;
    Event changed{EventKind::StatusChanged, who, amount};
    changed.status = status;
    events_.push_back(changed);
}

void FightSteps::addCards(const Effect& effect)
{
    for (int made = 0; made < effect.amount; ++made)
    {
        const Card card{effect.card, nextNumber_};
        ++nextNumber_;
        if (effect.pile == Pile::Hand)
        {
            state_.hand.push_back(card);
        }
        else
        {
            state_.discardPile.push_back(card);
        }
        Event added{EventKind::CardAdded, HERO, 0, 0, card};
        added.pile = effect.pile;
        events_.push_back(added);
    }
}

void FightSteps::summon(const Effect& effect)
{
    if (ending_)
    {
        return;   // nothing joins a fight that's won
    }

    // The data calls only enemies the catalog has. If an effect calls
    // another, Debug builds stop here, and Release builds call no one
    const EnemyDef* def = catalog_.findEnemy(effect.enemy);
    assert(def != nullptr);
    if (def == nullptr)
    {
        return;
    }

    // Each arrives as the setup's enemies start, at the right-hand end,
    // after the dead as well as the living. Once MOST_ENEMIES are alive,
    // the rest can't come, and make no event
    for (int called = 0; called < effect.amount; ++called)
    {
        if (static_cast<int>(livingEnemies().size()) >= MOST_ENEMIES)
        {
            return;
        }
        Enemy arrival;
        arrival.id = effect.enemy;
        arrival.health = def->health;
        arrival.maxHealth = def->health;
        state_.enemies.push_back(arrival);
        const int place = static_cast<int>(state_.enemies.size()) - 1;
        events_.push_back(Event{EventKind::Arrived, place, def->health});
    }
}

void FightSteps::changeStamina(int change)
{
    const int changed = std::max(change, -state_.stamina);
    if (changed == 0)
    {
        return;
    }
    state_.stamina += changed;
    events_.push_back(Event{EventKind::StaminaChanged, HERO, changed});
}

void FightSteps::setLight(int light, int by, const std::string& id)
{
    const int kept = std::clamp(light, 0, MAX_LIGHT);
    const int change = kept - state_.light;
    if (change == 0)
    {
        return;
    }
    state_.light = kept;
    Event changed{EventKind::LightChanged, HERO, change};
    changed.by = by;
    changed.id = id;
    events_.push_back(std::move(changed));

    // LightFell comes once LightChanged's triggers have acted, and only
    // when the Light went down
    moment(Moment::LightChanged);
    if (change < 0 && !beaten_)
    {
        moment(Moment::LightFell);
    }
}

void FightSteps::draw(int count)
{
    for (int drawn = 0; drawn < count; ++drawn)
    {
        if (!drawCard())
        {
            return;
        }
    }
}

bool FightSteps::drawCard()
{
    if (state_.drawPile.empty())
    {
        if (state_.discardPile.empty())
        {
            return false;
        }
        // The draw pile is empty, so swapping them empties the discard pile
        const int refilled = static_cast<int>(state_.discardPile.size());
        state_.drawPile.swap(state_.discardPile);
        events_.push_back(
            Event{EventKind::DrawPileRefilled, HERO, refilled});
        if (shuffles_)
        {
            shuffleDrawPile();
        }
    }

    const Card card = state_.drawPile.front();
    state_.drawPile.erase(state_.drawPile.begin());
    state_.hand.push_back(card);
    events_.push_back(Event{EventKind::Drew, HERO, 0, 0, card});
    return true;
}

void FightSteps::shuffleDrawPile()
{
    state_.shuffleStream.shuffle(state_.drawPile);
    const int cards = static_cast<int>(state_.drawPile.size());
    events_.push_back(Event{EventKind::Shuffled, HERO, cards});
}

int& FightSteps::guardOf(int who)
{
    if (who == HERO)
    {
        return state_.guard;
    }
    return state_.enemies[static_cast<std::size_t>(who)].guard;
}

int& FightSteps::healthOf(int who)
{
    if (who == HERO)
    {
        return state_.health;
    }
    return state_.enemies[static_cast<std::size_t>(who)].health;
}

int FightSteps::maxHealthOf(int who) const
{
    if (who == HERO)
    {
        return state_.maxHealth;
    }
    return state_.enemies[static_cast<std::size_t>(who)].maxHealth;
}

StatusPoints& FightSteps::statusesOf(int who)
{
    if (who == HERO)
    {
        return state_.statuses;
    }
    return state_.enemies[static_cast<std::size_t>(who)].statuses;
}

std::vector<int> FightSteps::livingEnemies() const
{
    std::vector<int> living;
    for (std::size_t place = 0; place < state_.enemies.size(); ++place)
    {
        if (state_.enemies[place].health > 0)
        {
            living.push_back(static_cast<int>(place));
        }
    }
    return living;
}

}
