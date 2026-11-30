#pragma once

namespace rules
{

// The most Light there can be. The Light runs from 0 to this. It's here, in
// the vocabulary, because the Light's effects are made in its terms, so
// content can check them against it without reaching the View
constexpr int MAX_LIGHT = 10;

// The kinds of effect a card or an enemy's move can have. The design's fixed
// list of effects arrives a few at a time: Chapter 6 brought Damage and
// Guard, and Chapter 7 brings the four after them.
//
// Draw, GainStamina, ChangeLight and SetLight aren't aimed at anyone: the
// hero draws the cards and gains the Stamina, and the Light is the lamp's,
// whoever acts. So their target is ignored, though on a card they're aimed
// at Self, as Trim the Wick's are, so that needsTarget() asks for no enemy
enum class EffectKind
{
    // Deals the amount in damage to the target. Each hit is taken by the
    // target's Guard first and then by its health, which never goes below
    // 0. Any hits left once the target is dead are lost
    Damage,

    // The target gains the amount in Guard
    Guard,

    // The hero draws the amount in cards, as the start of a turn draws
    // them: from the top of the draw pile, which the discard pile refills
    // when it's empty. When both piles are empty, the drawing stops
    Draw,

    // The hero gains the amount in Stamina
    GainStamina,

    // The Light changes by the amount, up for an amount above 0 and down for
    // one below, but never goes below 0 or above MAX_LIGHT
    ChangeLight,

    // The Light becomes the amount, but never below 0 or above MAX_LIGHT
    SetLight,
};

// Who an effect is aimed at. Nothing lands on someone with no health left
enum class Target
{
    Chosen,        // the enemy the card was played at. An enemy's move has
                   // none, so its Chosen effects land on no one
    Self,          // whoever acts: the hero, for a card, and the enemy
                   // itself, for an enemy's move
    AllEnemies,    // every living enemy, from left to right
    RandomEnemy,   // a living enemy picked at random, afresh each time, as
                   // Fight.h says
    Hero,          // the hero, whoever acts
};

// One thing a card or an enemy's move does: what, how much, how many times
// and at whom. It's carried out once for each of its times, each time on
// its own, as in "Deal 3 damage twice"
struct Effect
{
    EffectKind kind = EffectKind::Damage;
    int amount = 0;
    int times = 1;
    Target target = Target::Chosen;
};

}
