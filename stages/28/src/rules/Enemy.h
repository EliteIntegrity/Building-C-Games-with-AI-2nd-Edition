// The vocabulary's enemies: an enemy's definition, its moves, and the
// chances and rules it plans them by.
#pragma once
#include <string>    // std::string, for ids and names
#include <vector>    // std::vector, for the moves, chances, rules and pattern
#include "Effect.h"
#include "Trigger.h"

namespace rules
{

// The kinds of move. The Dim shows the player only this much of an enemy's
// next move. An Attack deals damage, a Guard move gives Guard, and a Trick
// does anything else
enum class MoveKind
{
    Attack,
    Guard,
    Trick,
};

// One of an enemy's moves: what it's called, its kind, and what it does
struct MoveDef
{
    std::string id;                // unique among its enemy's moves
    std::string name;              // as the player sees it, such as "Bite"
    MoveKind kind = MoveKind::Attack;
    std::vector<Effect> effects;   // carried out in order, by the enemy
};

// From Chapter 12: one of the moves a chance may pick, and how likely it is
// to be picked
struct Pick
{
    std::string move;   // the id of one of its enemy's moves

    // From 1 to 99. A pick is as likely as its weight's share of its
    // chance's weights, so with the weights 2 and 1, the first is picked
    // twice as often as the second
    int weight = 1;

    bool operator==(const Pick&) const = default;
};

// A chance: some of an enemy's moves, one of which it picks by chance. Its
// pattern and its rules name a chance just as they name a move, and the
// move is picked as the enemy plans, as Fight.h says. It has at least two
// picks, since a chance with one would always make the same move, which
// the move itself says more simply
struct ChanceDef
{
    std::string id;            // unique among its enemy's moves and chances
    std::vector<Pick> picks;   // at least two, in the order their weights
                               // are counted in

    bool operator==(const ChanceDef&) const = default;
};

// What must hold, as an enemy plans its move, for one of its rules to act
enum class When
{
    HealthBelowHalf,   // its health is less than half its most health,
                       // rounded down, as every half is: at 12 of 25, it
                       // isn't, and at 11 it is
    Alone,             // no other enemy is alive
    InDark,            // the Light is 0
};

// A rule: a special move an enemy makes once, the first time the rule's
// condition holds as it plans, in place of the move its pattern names
struct RuleDef
{
    When when = When::HealthBelowHalf;
    std::string move;   // the id of one of its moves, or of one of its
                        // chances, to pick the move from

    bool operator==(const RuleDef&) const = default;
};

// An enemy's definition: what it's called, its health, its moves, the
// order it makes them in, the chances and rules that choose some of them,
// and what it does at moments
struct EnemyDef
{
    std::string id;
    std::string name;
    int health = 1;
    std::vector<MoveDef> moves;

    // The ids of its moves and chances, in the order its turns go through
    // them, starting again from the first after the last. Each must be the
    // id of one of its moves or chances, and the same one may be there more
    // than once. Fight.h says how an enemy plans from it. One with no
    // pattern makes only the moves its rules make
    std::vector<std::string> pattern;

    // What it does at moments, with itself as Self, while it's alive, such
    // as the Drip Bats' frenzy: when another enemy dies, it gains 2 Might
    std::vector<Trigger> triggers;

    // From Chapter 12: its chances, which its pattern and rules name as
    // they name moves. The tougher enemies have them
    std::vector<ChanceDef> chances;

    // From Chapter 12: its rules, in the order it asks them as it plans,
    // such as "guard when below half health". Each acts only once a fight
    std::vector<RuleDef> rules;

    // The move with this id, or nullptr if there isn't one
    const MoveDef* findMove(const std::string& moveId) const;
};

}
