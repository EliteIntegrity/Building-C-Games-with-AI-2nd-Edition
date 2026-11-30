#pragma once

namespace rules
{

// What an effect does. Chapter 7 adds drawing, Stamina and the Light, and a
// new kind is always a decision, recorded in DECISIONS.md
enum class EffectKind
{
    Damage,        // deals the amount, once for each of times
    Guard,         // gives the amount of Guard
};

// Who an effect lands on. Chapter 7 adds more
enum class Target
{
    Chosen,        // the enemy the player picked
    Self,          // whoever acts: the hero, for a card
};

// One thing a card does
struct Effect
{
    EffectKind kind = EffectKind::Damage;
    int amount = 0;
    int times = 1;
    Target target = Target::Chosen;
};

}
