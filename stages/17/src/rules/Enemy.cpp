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
