// The helpers for Chapter 12's tests of plans, chances, rules and calls:
// the made-up enemies in their catalog, and their plans as text.
#pragma once
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for ids and text
#include <vector>    // std::vector, for plans, places, moves and events
#include "doctest/doctest.h"
#include "rules/Catalog.h"
#include "rules/Enemy.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "Chapter11Helpers.h"

// The helpers for Chapter 12's tests.
//
// chapter12Catalog(), in Chapter12Catalog.cpp, is chapter11Catalog(), which
// holds the real data, the Tunnel Worm and the Swarm Mother among it, with
// these made up besides. Each enemy's moves are listed in their order. A
// move's damage is to the hero, and its Guard is for itself, unless it says.
//
// Enemies that call others into the fight: Piper (30 health: Pipe, a Trick
// that calls 2 Rats), where a Rat (6) does Nip (2 damage) every turn;
// Beacon (30, never moves: at TurnStart it calls a Rat); and Warren (30,
// never moves: at TurnEnd it calls a Lurker, which at TurnEnd lowers the
// Light by 1). And Brewer (30: Brew, a Trick that gives every enemy 2
// Bleed).
//
// An enemy with a chance: Gambler (30: Jab 3 damage, Cover 5 Guard and
// Taunt, which does nothing). Its pattern is Whim and then Jab, and its
// chance Whim picks Jab with the weight 2, Cover with 1 and Taunt with 1.
//
// Enemies with rules, all of them 20 health but the Drummer: Mole (Scratch
// 3, Dig 10 Guard: it scratches, and digs when below half health); Howler
// (Growl 2, Howl 9: it growls, and howls when alone); Shade (Brush 1,
// Smother 7: it brushes, and smothers in the Dark); Warlock (Zap 1, and Hex
// and Curse, which do nothing: it zaps, and its rules are Hex when alone,
// then Curse in the Dark); Brooder (Peck 1, Rage 8, Sulk 4 Guard: it pecks,
// and when alone, makes its chance Tantrum, which picks Rage or Sulk, each
// with the weight 1); and Drummer (40: One, Two and Three, 1, 2 and 3
// damage, in turn, and Roll, 9, when below half health).
//
// Cards, each costing 0: Lure (call a Rat) and Bait (an attack: deal 9
// damage, then call a Rat). Finds: Rat Bell (at FightStart, call a Rat),
// Funeral Bell (at FightEnd, call a Rat), Thorn Ring (at TurnStart, deal 11
// damage to every enemy) and Snuffer (at TurnStart, set the Light to 0)
rules::Catalog chapter12Catalog();

// What each enemy in the fight has planned, from left to right: the id of
// the move, or "" for none
std::vector<std::string> plansOf(const rules::Fight& fight);

// The moves these events' EnemyMoved name, in order, each as the enemy's
// place, a colon and the move's id, as in "0:bite". The move is found as the
// screen will find it, through the catalog, by its place in the enemy's
// moves
std::vector<std::string> movesOf(const rules::Catalog& catalog,
                                 const rules::Fight& fight,
                                 const std::vector<rules::Event>& events);

// The places that an Rng made from this seed gives for these weights, this
// many times over
std::vector<int> picksFrom(std::uint32_t seed, const std::vector<int>& weights,
                           int count);

// Ends the turn this many times, each of which the fight must allow
void endTurns(rules::Fight& fight, int count);

// The enemy's chance with this id, or nullptr if it hasn't one
const rules::ChanceDef* chanceOf(const rules::EnemyDef& enemy,
                                 const std::string& id);

// Chances as text: each one's id, a colon, and its picks' moves and
// weights, with " | " between them, as in "strike: crush 2, lash 1"
std::string chancesText(const std::vector<rules::ChanceDef>& chances);

// Rules as text: each one's when, in the data's words, and its move, with
// "; " between them, as in "health_below_half dig; alone howl"
std::string rulesText(const std::vector<rules::RuleDef>& rules);
