// The steps a fight is made of, as FightSteps.h says: its start, playing a
// card, the turns, the enemies' moves, and the dev screen's commands.
#include "FightSteps.h"
#include <algorithm>   // std::find, for a supply among the hand's cards
#include <cassert>     // assert, for an enemy's plan
#include <cstddef>     // std::size_t, for places in the fight
#include <string>      // std::string, for the move an enemy planned
#include <utility>     // std::move, to hand a Bleed's event on
#include "Amounts.h"
#include "Enemy.h"
#include "StatusRules.h"

namespace rules
{

FightSteps::FightSteps(const Catalog& catalog, FightState& state,
                       std::vector<Event>& events, bool shuffles,
                       int& nextNumber)
    : catalog_(catalog), state_(state), events_(events), shuffles_(shuffles),
      nextNumber_(nextNumber)
{
}

void FightSteps::start(const std::vector<std::string>& supplies)
{
    events_.push_back(Event{EventKind::FightStarted});
    if (shuffles_ && !state_.drawPile.empty())
    {
        shuffleDrawPile();
    }

    // From Chapter 31, each supply comes into the hand, in order, as a card
    // an AddCard effect adds to it, but with no effect carried out, so no
    // moment comes, and its number is kept, so the hand can mark it
    for (const std::string& id : supplies)
    {
        state_.supplies.push_back(nextNumber_);
        Effect supply{EffectKind::AddCard, 1};
        supply.card = id;
        supply.pile = Pile::Hand;
        addCards(supply);
    }

    // The FightStart moment is a step of its own, so it can win the fight
    // before the first turn starts
    moment(Moment::FightStart);
    if (!ended())
    {
        startTurn();
    }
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
        carryOut(effect, HERO, chosen, card.id);
    }

    // A card that beats the hero has no CardPlayed moment, but it still
    // goes where a played card goes. Gear isn't in play until it's put
    // there, so it doesn't see its own play
    if (!beaten_)
    {
        moment(Moment::CardPlayed);
    }
    putAway(card, def);
    ended();
}

void FightSteps::endTurn()
{
    // The rest of the hand goes on the discard pile, in order, but for Kept
    // cards and from Chapter 31 the supplies, which stay in it, and the
    // Stamina left unspent is lost
    events_.push_back(Event{EventKind::TurnEnded});
    std::vector<Card> kept;
    for (const Card& card : state_.hand)
    {
        const CardDef* def = catalog_.findCard(card.id);
        const bool supply =
            std::find(state_.supplies.begin(), state_.supplies.end(),
                      card.number) != state_.supplies.end();
        if (supply || (def != nullptr && def->kept))
        {
            kept.push_back(card);
            continue;
        }
        state_.discardPile.push_back(card);
        events_.push_back(Event{EventKind::Discarded, HERO, 0, 0, card});
    }
    state_.hand = kept;
    changeStamina(-state_.stamina);

    // The hero's statuses tick, and then the TurnEnd moment comes, each a
    // step of its own
    tick(HERO);
    if (ended())
    {
        return;
    }
    moment(Moment::TurnEnd);
    if (ended())
    {
        return;
    }

    enemiesTurn();
    if (!state_.over)
    {
        startTurn();
    }
}

void FightSteps::giveCard(const Choice& choice)
{
    // It's made just as an AddCard effect of 1 makes a card in the hand, but
    // no effect is carried out, so no moment comes
    Effect given{EffectKind::AddCard, 1};
    given.card = choice.id;
    given.pile = Pile::Hand;
    addCards(given);
}

void FightSteps::setHealth(const Choice& choice)
{
    // It isn't a hit or a heal, so no one is hurt and nothing answers it.
    // The health it sets is never 0, so it can't end the fight
    const int who = choice.target == NO_TARGET ? HERO : choice.target;
    healthOf(who) = choice.amount;
    events_.push_back(Event{EventKind::HealthSet, who, choice.amount});
}

void FightSteps::startTurn()
{
    // Only the enemies in the fight as the turn starts plan in it, so one
    // called in from here on first plans as the next turn starts
    ++state_.turn;
    events_.push_back(Event{EventKind::TurnStarted, HERO, state_.turn});
    const std::size_t present = state_.enemies.size();

    // From the second turn on, the Guard left is lost, and then the lamp
    // burns down, which at 0 changes nothing. That's a step, since the
    // Light's moments can end the fight
    if (state_.turn > 1)
    {
        if (state_.guard > 0)
        {
            events_.push_back(Event{EventKind::GuardLost, HERO, state_.guard});
            state_.guard = 0;
        }
        setLight(state_.light - 1, HERO, "");
        if (ended())
        {
            return;
        }
        cold();
        if (ended())
        {
            return;
        }
    }

    // Once the TurnStart moment is done, the enemies plan, which makes no
    // event, so it isn't a step of its own
    changeStamina(STAMINA_PER_TURN - state_.stamina);
    draw(HAND_SIZE);
    moment(Moment::TurnStart);
    if (!ended())
    {
        planMoves(present);
    }
}

void FightSteps::cold()
{
    // Its one part is the cold's, and it comes from no card, move or find,
    // so it's by the hero, with no id, as the hero's own Bleed is
    const int loss = coldLoss(state_.turn);
    if (loss <= 0)
    {
        return;
    }
    Event chilled{EventKind::Damaged, HERO};
    chilled.parts = {Part{PartKind::Cold, loss}};
    loseHealth(HERO, loss, std::move(chilled));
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

    // Then each living one with a move planned makes it, and then each
    // living one's statuses tick. Each move and each tick is a step, after
    // which the fight may be over. The enemies are counted again each time,
    // since a move can call more in. Those have no plan, so they don't
    // move, but their statuses tick with the rest
    for (int enemy = 0; enemy < static_cast<int>(state_.enemies.size());
         ++enemy)
    {
        if (healthOf(enemy) > 0)
        {
            move(enemy);
            if (ended())
            {
                return;
            }
        }
    }
    for (int enemy = 0; enemy < static_cast<int>(state_.enemies.size());
         ++enemy)
    {
        if (healthOf(enemy) > 0)
        {
            tick(enemy);
            if (ended())
            {
                return;
            }
        }
    }
}

void FightSteps::move(int enemy)
{
    const auto place = static_cast<std::size_t>(enemy);
    const std::string planned = state_.enemies[place].planned;
    const EnemyDef* def = catalog_.findEnemy(state_.enemies[place].id);
    if (planned.empty() || def == nullptr)
    {
        return;   // with no move planned, its place stays
    }

    // The plan names one of the enemy's moves, as planning makes sure. If
    // it names another, Debug builds stop here, and Release builds skip it.
    // The plan is spent from EnemyMoved on
    const MoveDef* next = def->findMove(planned);
    assert(next != nullptr);
    state_.enemies[place].planned.clear();
    if (next != nullptr)
    {
        // EnemyMoved gives the move's place in the definition's moves
        const auto number = static_cast<int>(next - def->moves.data());
        events_.push_back(Event{EventKind::EnemyMoved, enemy, number});
        for (const Effect& effect : next->effects)
        {
            carryOut(effect, enemy, NO_TARGET, next->id);
            if (beaten_)
            {
                return;   // not even its place moves on
            }
        }
    }

    // Its place moves on whether its pattern or a rule planned the move
    if (!def->pattern.empty())
    {
        int& at = state_.enemies[place].patternPlace;
        const std::size_t size = def->pattern.size();
        at = static_cast<int>((static_cast<std::size_t>(at) % size + 1) %
                              size);
    }
}

void FightSteps::tick(int who)
{
    // Bleed takes health first. One it kills, or the hero it beats, keeps
    // the statuses it died with. Its one part is its Bleed, and it comes
    // from its holder, with no id, since no card, move or find made it
    if (statusesOf(who).bleed > 0)
    {
        Event bled{EventKind::Damaged, who};
        bled.parts = bleedParts(statusesOf(who));
        bled.by = who;
        const int loss = partsTotal(bled.parts);
        loseHealth(who, loss, std::move(bled));
        if (beaten_ || healthOf(who) == 0)
        {
            return;
        }
    }

    // Then, in the order of STATUSES, each status that drops, with an event
    const StatusPoints before = statusesOf(who);
    const StatusPoints after = afterTurnEnd(before);
    for (const Status status : STATUSES)
    {
        const int change = after[status] - before[status];
        if (change != 0)
        {
            statusesOf(who)[status] = after[status];
            Event changed{EventKind::StatusChanged, who, change};
            changed.status = status;
            events_.push_back(changed);
        }
    }
}

void FightSteps::putAway(const Card& card, const CardDef& def)
{
    if (def.kind == CardKind::Gear)
    {
        state_.inPlay.push_back(card);
        events_.push_back(Event{EventKind::PutInPlay, HERO, 0, 0, card});
    }
    else if (def.usedUp)
    {
        state_.usedUpPile.push_back(card);
        events_.push_back(Event{EventKind::UsedUp, HERO, 0, 0, card});
    }
    else
    {
        state_.discardPile.push_back(card);
        events_.push_back(Event{EventKind::Discarded, HERO, 0, 0, card});
    }
}

bool FightSteps::ended()
{
    if (state_.over)
    {
        return true;
    }
    if (beaten_)
    {
        lose();
        return true;
    }
    if (!livingEnemies().empty())
    {
        return false;
    }

    // The last enemy is dead and its step is done. The FightEnd moment can
    // still beat the hero, and then the fight is lost instead, but it calls
    // no one in
    ending_ = true;
    moment(Moment::FightEnd);
    ending_ = false;
    if (beaten_)
    {
        lose();
    }
    else
    {
        win();
    }
    return true;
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

}
