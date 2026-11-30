#pragma once
#include <string>    // std::string, for ids and names
#include <vector>    // std::vector, for the moves and the pattern
#include "Effect.h"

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

// An enemy's definition: what it's called, its health, its moves and the
// order it makes them in
struct EnemyDef
{
    std::string id;
    std::string name;
    int health = 1;
    std::vector<MoveDef> moves;

    // The ids of its moves, in the order it makes them, one in each of the
    // enemies' turns, starting again from the first after the last. Each
    // must be the id of one of its moves, and an enemy with none never
    // moves. Patterns that follow a rule, such as "guard when below half
    // health", come later
    std::vector<std::string> pattern;

    // The move with this id, or nullptr if there isn't one
    const MoveDef* findMove(const std::string& moveId) const;
};

}
