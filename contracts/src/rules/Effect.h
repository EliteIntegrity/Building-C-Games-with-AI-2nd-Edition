#pragma once

namespace rules
{

// What an effect does. Chapter 11 adds statuses and conditions, and a new
// kind is always a decision, recorded in DECISIONS.md
enum class EffectKind
{
    Damage,        // deals the amount, once for each of times
    Guard,         // gives the amount of Guard
    Draw,          // draws the amount of cards
    GainStamina,   // gives the amount of Stamina
    ChangeLight,   // raises the Light by the amount, or lowers it
    SetLight,      // sets the Light to the amount
};

// Who an effect lands on. Draw, GainStamina, ChangeLight and SetLight
// always act on the hero and the lamp, whatever their target
enum class Target
{
    Chosen,        // the enemy the player picked
    AllEnemies,    // every living enemy, from left to right
    RandomEnemy,   // one living enemy, picked by the Fights stream
    Self,          // whoever acts: the hero for a card, the enemy for a move
    Hero,          // the hero, for an enemy's move
};

// One thing a card or an enemy's move does
struct Effect
{
    EffectKind kind = EffectKind::Damage;
    int amount = 0;
    int times = 1;
    Target target = Target::Chosen;
};

}
