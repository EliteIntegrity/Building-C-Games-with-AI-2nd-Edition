// How the screens name an enemy, alone and in a sentence, as EnemyName.h
// says.
#include "EnemyName.h"
#include <cstddef>   // std::size_t, for places in the fight

namespace screen
{

namespace
{

// The word a name may bring with it, with its space, as The Unlit's does
const std::string THE = "The ";

// Whether a name brings its own "The"
bool hasThe(const std::string& name)
{
    return name.size() > THE.size() && name.compare(0, THE.size(), THE) == 0;
}

}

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

    // Which one it is takes the place of a "The" the name brings
    const std::string bare = hasThe(name) ? name.substr(THE.size()) : name;
    if (alike == 2)
    {
        return (before == 0 ? "left " : "right ") + bare;
    }
    return bare + " " + std::to_string(before + 1);
}

std::string theEnemy(const rules::FightView& view, int place,
                     const rules::Catalog& catalog, bool startsSentence)
{
    const std::string name = enemyName(view, place, catalog);
    const std::string bare = hasThe(name) ? name.substr(THE.size()) : name;
    return (startsSentence ? "The " : "the ") + bare;
}

}
