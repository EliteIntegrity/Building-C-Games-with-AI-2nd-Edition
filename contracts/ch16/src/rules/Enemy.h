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

// One move a chance can pick, and its weight: a move with a weight of 2 is
// picked twice as often as one with a weight of 1
struct Pick
{
    std::string move;   // the move's id
    int weight = 1;
};

// A chance between moves. A pattern names it as it names a move, and each
// time the pattern reaches it, the Fights stream picks one of its moves
struct ChanceDef
{
    std::string id;   // unique among the enemy's moves and chances
    std::vector<Pick> picks;
};

// What an enemy's rule waits for, as the enemy plans its move
enum class When
{
    HealthBelowHalf,   // its health is below half its most, rounded down
    Alone,             // no other enemy is alive
    InDark,            // the Light is 0
};

// A move an enemy makes once in a fight, instead of its pattern's next
// step, the first time the rule's condition holds as it plans. Its pattern
// then carries on where it left off
struct RuleDef
{
    When when = When::HealthBelowHalf;
    std::string move;   // a move's id, or a chance's
};

// An enemy's definition. Once the cards of each of the hero's turns are
// drawn, and before the turn's triggers act, every living enemy plans its
// next move, from left to right. It plans the move of the first rule it
// hasn't used whose condition holds, or else its pattern's next step. The
// pattern names moves and chances, in order, and starts again from the
// first after the last. An enemy with no pattern and no rules does
// nothing. Its triggers act at moments, as a find's do
struct EnemyDef
{
    std::string id;
    std::string name;
    int health = 1;
    std::vector<MoveDef> moves;
    std::vector<std::string> pattern;   // move and chance ids
    std::vector<Trigger> triggers;
    std::vector<ChanceDef> chances;
    std::vector<RuleDef> rules;         // checked in order
};

// The enemy's move with this id, or nullptr if it has none
const MoveDef* findMove(const EnemyDef& enemy, const std::string& id);

// The enemy's chance with this id, or nullptr if it has none
const ChanceDef* findChance(const EnemyDef& enemy, const std::string& id);

}
