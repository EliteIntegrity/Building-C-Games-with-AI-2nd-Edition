#pragma once
#include <vector>    // std::vector, for a trigger's effects
#include "Effect.h"

namespace rules
{

// The moments a find, a piece of Gear in play or an enemy can act at: the
// design's fixed list. Fight.h says just when each one comes in a fight,
// and whose triggers act at it
enum class Moment
{
    FightStart,     // the fight starts: after the deck's shuffle, before
                    // the first turn
    TurnStart,      // one of the hero's turns starts, once its cards are
                    // drawn
    TurnEnd,        // one of the hero's turns ends, once the hero's
                    // statuses have changed, before the enemies' turn
    CardPlayed,     // the hero plays a card, once its effects are done,
                    // before it goes where a played card goes
    LightChanged,   // the Light changes, up or down
    Hurt,           // the trigger's own holder loses health and lives
    EnemyDied,      // an enemy dies: any one, for the hero's finds and
                    // Gear, and another one, for an enemy
    FightEnd,       // the fight is won, just before FightWon
    PlaceEntered,   // the hero arrives at a place on the map. It never
                    // comes in a fight, and from Chapter 16, a run has
                    // nothing for it to do yet, so it never comes there
                    // either, as Run.h says
    LightFell,      // the Light falls: just after LightChanged, when the
                    // change was down. A rise has only LightChanged
};

// What a find, a piece of Gear or an enemy does at a moment: its effects,
// carried out in order, with its holder as Self. A trigger has no chosen
// enemy, so none of its effects is aimed at one
struct Trigger
{
    Moment moment = Moment::FightStart;
    std::vector<Effect> effects;

    bool operator==(const Trigger&) const = default;
};

}
