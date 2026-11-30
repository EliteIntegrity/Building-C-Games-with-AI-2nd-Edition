#pragma once
#include <string>    // std::string, for ids and names
#include <vector>    // std::vector, for moves, effects and the pattern
#include "Effect.h"
#include "Trigger.h"

namespace rules
{

// The kind of a move, which is all the player can see of it in the Dim
enum class MoveKind
{
    Attack,
    Guard,
    Trick,
};

// One move an enemy can make
struct MoveDef
{
    std::string id;
    std::string name;
    MoveKind kind = MoveKind::Attack;
    std::vector<Effect> effects;
};

// An enemy's definition. It makes the moves its pattern names, in order,
// and starts again from the first after the last. An enemy with no
// pattern does nothing. Its triggers act at moments, as a find's do
struct EnemyDef
{
    std::string id;
    std::string name;
    int health = 1;
    std::vector<MoveDef> moves;
    std::vector<std::string> pattern;   // move ids
    std::vector<Trigger> triggers;
};

// The enemy's move with this id, or nullptr if it has none
const MoveDef* findMove(const EnemyDef& enemy, const std::string& id);

}
