#include "FightSteps.h"
#include <algorithm>   // std::min, std::max and std::clamp, for hits and
                       // the Light
#include <cassert>     // assert, for an enemy's pattern
#include <cstddef>     // std::size_t, for places in the fight
#include "Card.h"
#include "Enemy.h"
#include "View.h"

namespace rules
{

FightSteps::FightSteps(const Catalog& catalog, FightState& state,
                       std::vector<Event>& events, bool shuffles)
    : catalog_(catalog), state_(state), events_(events), shuffles_(shuffles)
{
}

void FightSteps::start()
{
    events_.push_back(Event{EventKind::FightStarted});
    if (shuffles_ && !state_.drawPile.empty())
    {
        shuffleDrawPile();
    }
    startTurn();
}

void FightSteps::play(const Choice& choice)
{
    // The card leaves the hand, and the cards after it move up a place
    const auto place = state_.hand.begin() + choice.card;
    const Card card = *place;
    state_.hand.erase(place);

    // The fight allowed the choice, so the catalog has the card
    const CardDef& def = *catalog_.findCard(card.id);
    const bool aimed = needsTarget(def);
    const int chosen = aimed ? choice.target : NO_TARGET;
    events_.push_back(
        Event{EventKind::Played, aimed ? chosen : HERO, 0, 0, card});
    changeStamina(-def.cost);
    for (const Effect& effect : def.effects)
    {
        if (beaten_)
        {
            break;
        }
        carryOut(effect, HERO, chosen);
    }

    // Even a card that beats the hero goes on the discard pile
    state_.discardPile.push_back(card);
    events_.push_back(Event{EventKind::Discarded, HERO, 0, 0, card});
    if (beaten_)
    {
        lose();
    }
    else if (livingEnemies().empty())
    {
        win();
    }
}

void FightSteps::endTurn()
{
    // The rest of the hand goes on the discard pile, in order, and the
    // Stamina left unspent is lost
    events_.push_back(Event{EventKind::TurnEnded});
    for (const Card& card : state_.hand)
    {
        state_.discardPile.push_back(card);
        events_.push_back(Event{EventKind::Discarded, HERO, 0, 0, card});
    }
    state_.hand.clear();
    changeStamina(-state_.stamina);

    enemiesTurn();
    if (beaten_)
    {
        lose();
    }
    else if (!state_.over)
    {
        startTurn();
    }
}

void FightSteps::startTurn()
{
    ++state_.turn;
    events_.push_back(Event{EventKind::TurnStarted, HERO, state_.turn});

    if (state_.guard > 0)
    {
        events_.push_back(Event{EventKind::GuardLost, HERO, state_.guard});
        state_.guard = 0;
    }

    // The lamp burns down, which at 0 changes nothing
    if (state_.turn > 1)
    {
        setLight(state_.light - 1);
    }

    changeStamina(STAMINA_PER_TURN - state_.stamina);
    draw(HAND_SIZE);
}

void FightSteps::enemiesTurn()
{
    // Every living enemy's Guard runs out before any of them moves
    const int count = static_cast<int>(state_.enemies.size());
    for (int enemy = 0; enemy < count; ++enemy)
    {
        int& guard = guardOf(enemy);
        if (healthOf(enemy) > 0 && guard > 0)
        {
            events_.push_back(Event{EventKind::GuardLost, enemy, guard});
            guard = 0;
        }
    }

    // Then each living one moves. Once the hero is beaten, or the last
    // enemy is dead, nothing more happens
    for (int enemy = 0; enemy < count; ++enemy)
    {
        if (healthOf(enemy) == 0)
        {
            continue;
        }
        move(enemy);
        if (beaten_)
        {
            return;
        }
        if (livingEnemies().empty())
        {
            win();
            return;
        }
    }
}

void FightSteps::move(int enemy)
{
    const Enemy& mover = state_.enemies[static_cast<std::size_t>(enemy)];
    const EnemyDef* def = catalog_.findEnemy(mover.id);
    if (def == nullptr || def->pattern.empty())
    {
        return;
    }
    const std::size_t at =
        static_cast<std::size_t>(mover.patternPlace) % def->pattern.size();

    // The pattern must name one of the enemy's moves. If it names another,
    // Debug builds stop here, and Release builds skip it
    const MoveDef* next = def->findMove(def->pattern[at]);
    assert(next != nullptr);
    if (next != nullptr)
    {
        // EnemyMoved gives the move's place in the definition's moves
        const auto number = static_cast<int>(next - def->moves.data());
        events_.push_back(Event{EventKind::EnemyMoved, enemy, number});
        for (const Effect& effect : next->effects)
        {
            carryOut(effect, enemy, NO_TARGET);
            if (beaten_)
            {
                return;   // not even its place moves on
            }
        }
    }

    const std::size_t after = (at + 1) % def->pattern.size();
    state_.enemies[static_cast<std::size_t>(enemy)].patternPlace =
        static_cast<int>(after);
}

void FightSteps::carryOut(const Effect& effect, int actor, int chosen)
{
    for (int done = 0; done < effect.times && !beaten_; ++done)
    {
        switch (effect.kind)
        {
        case EffectKind::Damage:
        case EffectKind::Guard:
            // Nothing lands on someone with no health left, such as an
            // enemy the first of two hits killed
            for (const int who : targets(effect.target, actor, chosen))
            {
                if (healthOf(who) == 0)
                {
                    continue;
                }
                if (effect.kind == EffectKind::Damage)
                {
                    hit(who, effect.amount);
                }
                else
                {
                    gainGuard(who, effect.amount);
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
            setLight(state_.light + effect.amount);
            break;
        case EffectKind::SetLight:
            setLight(effect.amount);
            break;
        }
    }
}

std::vector<int> FightSteps::targets(Target target, int actor, int chosen)
{
    switch (target)
    {
    case Target::Chosen:
        // An enemy's move has no chosen enemy, so this lands on no one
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

void FightSteps::hit(int who, int damage)
{
    int& guard = guardOf(who);
    int& health = healthOf(who);
    const int dealt = std::max(damage, 0);
    const int blocked = std::min(guard, dealt);
    const int lost = std::min(health, dealt - blocked);
    guard -= blocked;
    health -= lost;
    events_.push_back(Event{EventKind::Damaged, who, lost, blocked});
    if (health > 0)
    {
        return;
    }

    // The hero has no Died event: FightLost comes once the choice stops
    if (who == HERO)
    {
        beaten_ = true;
    }
    else
    {
        events_.push_back(Event{EventKind::Died, who});
    }
}

void FightSteps::gainGuard(int who, int amount)
{
    if (amount <= 0)
    {
        return;
    }
    guardOf(who) += amount;
    events_.push_back(Event{EventKind::GuardGained, who, amount});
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

void FightSteps::setLight(int light)
{
    const int kept = std::clamp(light, 0, MAX_LIGHT);
    const int change = kept - state_.light;
    if (change == 0)
    {
        return;
    }
    state_.light = kept;
    events_.push_back(Event{EventKind::LightChanged, HERO, change});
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

void FightSteps::win()
{
    state_.over = true;
    state_.won = true;
    events_.push_back(Event{EventKind::FightWon});
}

void FightSteps::lose()
{
    state_.over = true;
    state_.won = false;
    events_.push_back(Event{EventKind::FightLost});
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
