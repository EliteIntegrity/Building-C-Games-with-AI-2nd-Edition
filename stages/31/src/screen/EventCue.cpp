// How eventCue() picks each event's cue, as Cues.h says beside each cue.
#include "EventCue.h"
#include <cstddef>   // std::size_t, for places among enemies and moves

namespace screen
{

namespace
{

using rules::EventKind;
using sound::Cue;

// A Damaged event's cue. From Chapter 27's first balance round, the cold's,
// whose one part is a Cold part, hurts. A Bleed's damage, whose parts have
// no Base part, plays its tick for anyone. A hit on an enemy that cost it
// health is heavy when all its parts come to HEAVY_HIT or more, and one that
// cost none is blocked; a hit on the hero hurts, or is blocked by its Guard
Cue damagedCue(const rules::Event& event)
{
    int total = 0;
    bool base = false;
    bool cold = false;
    for (const rules::Part& part : event.parts)
    {
        total += part.amount;
        base = base || part.kind == rules::PartKind::Base;
        cold = cold || part.kind == rules::PartKind::Cold;
    }
    if (cold)
    {
        return Cue::CombatHurt;
    }
    if (!base)
    {
        return Cue::StatusBleedTick;
    }
    if (event.who == rules::HERO)
    {
        return event.amount > 0 ? Cue::CombatHurt : Cue::CombatBlocked;
    }
    if (event.amount <= 0)
    {
        return Cue::CombatHitBlocked;
    }
    return total >= sound::HEAVY_HIT ? Cue::CombatHitHeavy : Cue::CombatHit;
}

// A Played event's cue, by the card's kind: a Gear card's plays nothing,
// since its PutInPlay carries it
std::optional<Cue> playedCue(const rules::Event& event,
                             const rules::Catalog& catalog)
{
    const rules::CardDef* card = catalog.findCard(event.card.id);
    if (card == nullptr)
    {
        return std::nullopt;
    }
    switch (card->kind)
    {
    case rules::CardKind::Attack:
        return Cue::CardsPlayAttack;
    case rules::CardKind::Skill:
        return Cue::CardsPlaySkill;
    case rules::CardKind::Gear:
        break;
    }
    return std::nullopt;
}

// An EnemyMoved event's cue, by its move's kind
std::optional<Cue> movedCue(const rules::Event& event,
                            const rules::Catalog& catalog,
                            const CueFacts& facts)
{
    if (event.who < 0 ||
        static_cast<std::size_t>(event.who) >= facts.enemies.size())
    {
        return std::nullopt;
    }
    const rules::EnemyDef* enemy =
        catalog.findEnemy(facts.enemies[static_cast<std::size_t>(event.who)]);
    if (enemy == nullptr || event.amount < 0 ||
        static_cast<std::size_t>(event.amount) >= enemy->moves.size())
    {
        return std::nullopt;
    }
    switch (enemy->moves[static_cast<std::size_t>(event.amount)].kind)
    {
    case rules::MoveKind::Attack:
        return Cue::EnemiesAttack;
    case rules::MoveKind::Guard:
        return Cue::EnemiesGuard;
    case rules::MoveKind::Trick:
        return Cue::EnemiesTrick;
    }
    return std::nullopt;
}

// A status gained's cue: a StatusChanged with an amount above 0
std::optional<Cue> statusCue(const rules::Event& event)
{
    if (event.amount <= 0)
    {
        return std::nullopt;
    }
    switch (event.status)
    {
    case rules::Status::Might:
        return Cue::StatusMight;
    case rules::Status::Footing:
        return Cue::StatusFooting;
    case rules::Status::Bleed:
        return Cue::StatusBleed;
    case rules::Status::Shaken:
        return Cue::StatusShaken;
    case rules::Status::Exposed:
        return Cue::StatusExposed;
    }
    return std::nullopt;
}

// One of two cues, by which way an amount changes, or none for no change
std::optional<Cue> byWay(int amount, Cue up, Cue down)
{
    if (amount == 0)
    {
        return std::nullopt;
    }
    return amount > 0 ? up : down;
}

// The cue of one of the run's own events, or none
std::optional<Cue> runCue(const rules::Event& event)
{
    switch (event.kind)
    {
    case EventKind::Moved:
        return Cue::RunStep;
    case EventKind::SilverChanged:
        return byWay(event.amount, Cue::RunCoinsIn, Cue::RunCoinsOut);
    case EventKind::CardGained:
    case EventKind::CardPacked:   // from Chapter 31, as a card taken
        return Cue::RunCardGained;
    case EventKind::CardLeftBehind:
        return Cue::RunCardRemoved;
    case EventKind::CardMended:
        return Cue::RunMend;
    case EventKind::FindGained:
        return Cue::RunFind;
    case EventKind::LampChanged:
        return byWay(event.amount, Cue::RunTrim, Cue::LampDown);
    case EventKind::HealthChanged:
        return byWay(event.amount, Cue::RunRest, Cue::RunHurt);
    case EventKind::RunWon:
        return Cue::RunWon;
    case EventKind::RunLost:
        return Cue::RunLost;
    default:
        return std::nullopt;
    }
}

}

std::optional<Cue> eventCue(const rules::Event& event,
                            const rules::Catalog& catalog,
                            const CueFacts& facts)
{
    const bool hero = event.who == rules::HERO;
    switch (event.kind)
    {
    case EventKind::Drew:
        return Cue::CardsDraw;
    case EventKind::Shuffled:
        return Cue::CardsShuffle;
    case EventKind::Played:
        return playedCue(event, catalog);
    case EventKind::PutInPlay:
        return Cue::CardsGear;
    case EventKind::Discarded:
        return Cue::CardsDiscard;
    case EventKind::UsedUp:
        return Cue::CardsUsedUp;
    case EventKind::CardAdded:
        return Cue::CardsAdded;
    case EventKind::Damaged:
        return damagedCue(event);
    case EventKind::GuardGained:
        return hero ? std::optional<Cue>(Cue::CombatGuard) : std::nullopt;
    case EventKind::GuardLost:
        return hero ? std::optional<Cue>(Cue::CombatGuardLost) : std::nullopt;
    case EventKind::Healed:
        return Cue::CombatHeal;
    case EventKind::TurnStarted:
        return Cue::CombatTurn;
    case EventKind::TurnEnded:
        return Cue::CombatEnemiesTurn;
    case EventKind::FightWon:
        return Cue::CombatWon;
    case EventKind::FightLost:
        return Cue::CombatLost;
    case EventKind::StatusChanged:
        return statusCue(event);
    case EventKind::EnemyMoved:
        return movedCue(event, catalog, facts);
    case EventKind::Arrived:
        return Cue::EnemiesArrive;
    case EventKind::Died:
        return Cue::EnemiesDie;
    case EventKind::FindWoke:
        return Cue::FindsWake;
    case EventKind::FindBroke:
        return Cue::FindsBreak;
    case EventKind::LightChanged:
        return byWay(event.amount, Cue::LampUp,
                     facts.light <= 0 ? Cue::LampOut : Cue::LampDown);
    default:
        return runCue(event);
    }
}

}
