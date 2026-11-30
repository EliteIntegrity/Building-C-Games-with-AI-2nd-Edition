// The vocabulary's effects: the design's fixed list of what a card, a
// find or an enemy can do, with their targets, conditions and piles.
#pragma once
#include <string>    // std::string, for the ids of the card an effect adds
                     // and the enemy it calls
#include "Status.h"

namespace rules
{

// The most Light there can be. The Light runs from 0 to this. It's here, in
// the vocabulary, because the Light's effects are made in its terms, so
// content can check them against it without reaching the View
constexpr int MAX_LIGHT = 10;

// The most enemies that can be alive in a fight at once, from Chapter 12.
// A setup may name no more than this, and calling stops once this many are
// alive. The dead don't count, though they keep their places. It's here, in
// the vocabulary, because Summon is made in its terms, so content can check
// one against it
constexpr int MOST_ENEMIES = 5;

// The kinds of effect a card, an enemy's move or a trigger can have. The
// design's fixed list of effects arrives a few at a time: Chapter 6 brought
// Damage and Guard, Chapter 7 the four after them, Chapter 11 the three
// after those, and Chapter 12 Summon, which calls enemies into the fight.
//
// Draw, GainStamina, ChangeLight, SetLight, AddCard and Summon aren't aimed
// at anyone: the hero draws the cards, gains the Stamina and gets the cards
// added, the Light is the lamp's, and the fight is everyone's, whoever
// acts. So their target is ignored, though on a card they're aimed at Self,
// as Trim the Wick's are, so that needsTarget() asks for no enemy
enum class EffectKind
{
    // Deals the amount in damage to the target, as one hit for each of its
    // times. Fight.h says what a hit comes to. Each hit is taken by the
    // target's Guard first and then by its health, which never goes below
    // 0. Any hits left once the target is dead are lost
    Damage,

    // The target gains the amount in Guard, and more with Footing, as
    // Fight.h says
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

    // The target gains the amount in points of the effect's status
    ApplyStatus,

    // The amount in new copies of the effect's card go to the hero's pile
    // that the effect names, whoever acts. Fight.h says what numbers they
    // get
    AddCard,

    // The target gains the amount in health, but never more than takes it
    // to its most health
    Heal,

    // The amount in new enemies, each the effect's enemy, join the fight
    // one at a time, at the right-hand end, while fewer than MOST_ENEMIES
    // are alive, whoever acts. Fight.h says how they arrive, and when they
    // first move
    Summon,
};

// Where an AddCard effect puts its new cards
enum class Pile
{
    Hand,          // at the end of the hand
    DiscardPile,   // on top of the discard pile, the latest last
};

// When an effect is carried out, by the Light. An effect's condition is
// checked once, as the effect starts, against the Light then. If it holds,
// all of the effect's times are carried out, even if the Light changes on
// the way. If it doesn't, the effect does nothing at all: no times, no
// events, and no random numbers drawn
enum class Condition
{
    Always,         // always
    InDark,         // the Light is 0
    NotDark,        // the Light is above 0
    LightAtLeast,   // the Light is at least the effect's conditionAmount
    LightAtMost,    // the Light is at most the effect's conditionAmount
    LightIs,        // the Light is the effect's conditionAmount
};

// Who an effect is aimed at. Nothing lands on someone with no health left
enum class Target
{
    Chosen,        // the enemy the card was played at. An enemy's move and
                   // a trigger have none, so their Chosen effects land on
                   // no one
    Self,          // whoever acts: the hero, for a card, a find or Gear,
                   // and the enemy itself, for its move or its trigger
    AllEnemies,    // every living enemy, from left to right
    RandomEnemy,   // a living enemy picked at random, afresh each time, as
                   // Fight.h says
    Hero,          // the hero, whoever acts
};

// One thing a card, an enemy's move or a trigger does: what, how much, how
// many times and at whom, and when. It's carried out once for each of its
// times, each time on its own, as in "Deal 3 damage twice"
struct Effect
{
    EffectKind kind = EffectKind::Damage;
    int amount = 0;
    int times = 1;
    Target target = Target::Chosen;

    // For ApplyStatus: the status the target gains
    Status status = Status::Might;

    // For AddCard: the id of the card it adds copies of
    std::string card;

    // For AddCard: where the new cards go
    Pile pile = Pile::Hand;

    // For Summon, from Chapter 12: the id of the enemy it calls
    std::string enemy;

    // When it's carried out, and for LightAtLeast, LightAtMost and LightIs,
    // the Light the condition goes by, from 0 to MAX_LIGHT
    Condition condition = Condition::Always;
    int conditionAmount = 0;

    bool operator==(const Effect&) const = default;
};

}
