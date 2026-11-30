#pragma once
#include <vector>    // std::vector, for a trigger's effects
#include "Effect.h"

namespace rules
{

// The moments a find, a Gear card or an enemy can hook into. For a find
// or Gear, Hurt means the hero was hurt and EnemyDied means any enemy died.
// For an enemy, Hurt means that enemy was hurt, and EnemyDied means
// another enemy died
enum class Moment
{
    FightStart,     // once, after the first turn's cards are drawn
    TurnStart,      // after each of the hero's turns' cards are drawn
    TurnEnd,        // as the hero ends a turn, once the hand is discarded
    CardPlayed,     // after a card's effects, once it's in its pile or
                    // in play. Gear isn't woken by its own play
    LightChanged,   // after the Light changes
    Hurt,           // after someone loses health and lives
    EnemyDied,      // after an enemy dies, unless it was the last, as
                    // the fight is then won
    FightEnd,       // when the fight is won, just before it's over
    PlaceEntered,   // when the run reaches a place, from Chapter 16
};

// What happens at one moment
struct Trigger
{
    Moment moment = Moment::FightStart;
    std::vector<Effect> effects;
};

}
