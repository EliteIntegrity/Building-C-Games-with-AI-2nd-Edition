// EnemyDef::findMove(), which finds one of an enemy's moves by its id, as
// Enemy.h says.
#include "Enemy.h"

namespace rules
{

const MoveDef* EnemyDef::findMove(const std::string& moveId) const
{
    for (const MoveDef& move : moves)
    {
        if (move.id == moveId)
        {
            return &move;
        }
    }
    return nullptr;
}

}
