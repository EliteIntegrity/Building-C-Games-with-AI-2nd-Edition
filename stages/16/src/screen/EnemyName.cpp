#include "EnemyName.h"
#include <cstddef>   // std::size_t, for places in the fight

namespace screen
{

std::string enemyName(const rules::FightView& view, int place,
                      const rules::Catalog& catalog)
{
    if (place < 0 || place >= static_cast<int>(view.enemies.size()))
    {
        return "Enemy " + std::to_string(place);
    }
    const std::string& id = view.enemies[static_cast<std::size_t>(place)].id;
    const rules::EnemyDef* def = catalog.findEnemy(id);
    const std::string name = def != nullptr ? def->name : id;

    // How many enemies have its id, and how many of those stand to its left
    int alike = 0;
    int before = 0;
    for (std::size_t other = 0; other < view.enemies.size(); ++other)
    {
        if (view.enemies[other].id == id)
        {
            ++alike;
            if (static_cast<int>(other) < place)
            {
                ++before;
            }
        }
    }

    if (alike == 1)
    {
        return name;
    }
    if (alike == 2)
    {
        return (before == 0 ? "left " : "right ") + name;
    }
    return name + " " + std::to_string(before + 1);
}

}
