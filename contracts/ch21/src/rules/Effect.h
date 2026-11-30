#pragma once
#include <string>    // std::string, for the card or enemy an effect adds
#include "Status.h"

namespace rules
{

// What an effect does. A new kind is always a decision, recorded in
// DECISIONS.md
enum class EffectKind
{
    Damage,        // deals the amount, once for each of times
    Guard,         // gives the amount of Guard
    Draw,          // draws the amount of cards
    GainStamina,   // gives the amount of Stamina
    ChangeLight,   // raises the Light by the amount, or lowers it
    SetLight,      // sets the Light to the amount
    ApplyStatus,   // adds the amount of points of a status
    AddCard,       // puts a new copy of a card in the hand or discard pile
    Heal,          // gives back the amount of health, up to full
    Summon,        // calls the amount of an enemy into the fight
};

// Who an effect lands on. Draw, GainStamina, ChangeLight, SetLight and
// AddCard always act on the hero and the lamp, whatever their target, and
// Summon always adds its enemies at the right-hand end
enum class Target
{
    Chosen,        // the enemy the player picked
    AllEnemies,    // every living enemy, from left to right
    RandomEnemy,   // one living enemy, picked by the Fights stream
    Self,          // whoever acts: the hero, or the enemy whose move or
                   // trigger it is
    Hero,          // the hero, for an enemy's move or trigger
};

// When an effect happens at all. A card's conditions are all checked as
// it's played, a move's as it's made and a trigger's as it wakes, before
// any of their effects happen. So an "or" pair, two effects with
// opposite conditions, gives one of them, never both
enum class Condition
{
    Always,
    InDark,        // only at 0 Light
    NotDark,       // only above 0 Light
    LightAtLeast,  // only with at least conditionAmount Light
    LightAtMost,   // only with at most conditionAmount Light
    LightIs,       // only with exactly conditionAmount Light
};

// Where AddCard puts the new card
enum class Pile
{
    Hand,
    DiscardPile,
};

// One thing a card, an enemy's move, a Gear card or a find does
struct Effect
{
    EffectKind kind = EffectKind::Damage;
    int amount = 0;
    int times = 1;
    Target target = Target::Chosen;
    Status status = Status::Might;      // for ApplyStatus
    std::string card;                   // for AddCard: the card's id
    Pile pile = Pile::Hand;             // for AddCard
    Condition condition = Condition::Always;
    int conditionAmount = 0;            // for the three Light conditions
    std::string enemy;                  // for Summon: the enemy's id
};

}
