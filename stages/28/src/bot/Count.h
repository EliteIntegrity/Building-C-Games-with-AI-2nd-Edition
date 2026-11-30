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

// From Part 5's review: the Light the card leaves from this Light, counting
// what it does to the Light all together, in its order: each ChangeLight
// that holds adds its amount, and each SetLight that holds sets it, with
// no bounds, so a card that gains 1 Light and loses 1 leaves it as it was
int lightAfter(const rules::CardDef& card, int light);

// Whether the card raises the Light from this Light: whether lightAfter()
// is above it
bool raisesLight(const rules::CardDef& card, int light);

// From Chapter 28: whether the card lowers the Light from this Light, and
// from Part 5's review all together: whether lightAfter() is below it
bool lowersLight(const rules::CardDef& card, int light);

// From Chapter 28: whether the card puts the lamp out at this Light, and
// from Part 5's review all together: whether it has a ChangeLight or a
// SetLight that holds, and lightAfter() is at most 0
bool putsLampOut(const rules::CardDef& card, int light);

// From Chapter 28: whether the card is stronger in the Dark, with an effect
// whose condition is InDark, whatever the Light now
bool strongerInDark(const rules::CardDef& card);

// From Chapter 28: whether the card draws at this Light, with a Draw effect
// that holds and an amount above 0
bool draws(const rules::CardDef& card, int light);

// From Chapter 28: whether there's a card to draw, with at least one card
// in the draw pile, or from the third balance round one in the discard
// pile that doesn't draw at the Light now, as the catalog gives it, so a
// card that draws is never played only to draw back another that does
bool cardToDraw(const rules::FightView& view, const rules::Catalog& catalog);

// From Chapter 28: whether the card is Gear that acts as each turn starts,
// with a trigger at the moment TurnStart, whatever its effects
bool actsAsTurnStarts(const rules::CardDef& card);

// From Chapter 28: how rare a card is, for the camp: 1 for Common, 2 for
// Uncommon and 3 for Rare, so the rarest is the one with the most, and 0
// for a starting card or a mended one, which nothing offers
int rareness(const rules::CardDef& card);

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
