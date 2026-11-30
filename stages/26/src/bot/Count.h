// How the bot counts, as "How It Counts" in docs/BOT.md says: only what the
// View and the catalog show, with the design's numbers, and no more.
#pragma once
#include "rules/Card.h"
#include "rules/Catalog.h"
#include "rules/Effect.h"
#include "rules/Enemy.h"
#include "rules/View.h"

namespace bot
{

// The place an enemy has when there's none, as nearestDeath() gives it
constexpr int NO_ENEMY = -1;

// Whether the effect's condition holds at this Light: in a fight the View's
// light, and in a run the lamp's level
bool holds(const rules::Effect& effect, int light);

// Whether the enemy is living, with health above 0
bool living(const rules::EnemyView& enemy);

// The place of the enemy nearest death: the living one with the least
// health and Guard added together, the leftmost of those tied. NO_ENEMY if
// none is living
int nearestDeath(const rules::FightView& view);

// The card's hit on the enemy at this place, played with this target, an
// enemy's place or NO_TARGET: what its Damage effects that hold and reach
// that enemy deal it, with the hero's Might and Shaken and its Exposed
int hitOn(const rules::CardDef& card, int target, int enemy,
          const rules::FightView& view);

// The card's harm on the enemy at this place, played with this target: its
// hit on it, and the points of Bleed it would give it
int harmOn(const rules::CardDef& card, int target, int enemy,
           const rules::FightView& view);

// The card's Guard in a fight: what its Guard effects that hold and are
// aimed at Self or the Hero give, with the hero's Footing
int fightGuard(const rules::CardDef& card, const rules::FightView& view);

// The card's Guard in a run, outside a fight: as in one, at the lamp's
// level, without Footing
int runGuard(const rules::CardDef& card, int lamp);

// The card's damage in a run: what its Damage effects that hold at the
// lamp's level deal, whatever they're aimed at
int runDamage(const rules::CardDef& card, int lamp);

// Whether the card raises the Light from this Light: a ChangeLight that
// holds with an amount above 0, or a SetLight that holds above the Light
bool raisesLight(const rules::CardDef& card, int light);

// What's coming: what the living enemies that will move would deal the
// hero, by what their intentions show, or their strongest attacks where
// the lamp hides the number
int coming(const rules::FightView& view, const rules::Catalog& catalog);

// The enemy's strongest attack: the most that any one of its Attack moves
// deals, its Damage effects' amounts times their times, with the Dark's
// extra damage for each hit when it's dark
int strongestAttack(const rules::EnemyDef& enemy, bool dark);

// Whether the hero is hurt: health at most half the most health
bool hurt(int health, int maxHealth);

// Whether the hero is hurt at a camp: health below two thirds of the most
bool hurtAtCamp(int health, int maxHealth);

}
