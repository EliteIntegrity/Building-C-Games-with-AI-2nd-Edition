#include "Catalog.h"

namespace rules
{

const EnemyDef* Catalog::findEnemy(const std::string& id) const
{
    const auto found = enemies.find(id);
    if (found == enemies.end())
    {
        return nullptr;
    }
    return &found->second;
}

Catalog starterCatalog()
{
    Catalog catalog;

    EnemyDef crawler;
    crawler.id = "pale_crawler";
    crawler.name = "Pale Crawler";
    crawler.health = 24;
    catalog.enemies[crawler.id] = crawler;

    return catalog;
}

}
