#pragma once

namespace rules
{

// The kinds of effect a card can have. The design's fixed list of effects
// arrives a few at a time, and Chapter 6 brings these two
enum class EffectKind
{
    // Deals the amount in damage to the target, once for each of the
    // effect's times. Each hit is taken by the target's Guard first and
    // then by its health, which never goes below 0. Any hits left once the
    // target is dead are lost
    Damage,

    // The target gains the amount in Guard
    Guard,
};

// Who an effect is aimed at
enum class Target
{
    Chosen,   // the enemy the card was played at
    Self,     // whoever plays it: the hero, for a card
};

// One thing a card does: what, how much, how many times and at whom
struct Effect
{
    EffectKind kind = EffectKind::Damage;
    int amount = 0;
    int times = 1;                    // each time on its own, as in "Deal 3
                                      // damage twice"
    Target target = Target::Chosen;
};

}
