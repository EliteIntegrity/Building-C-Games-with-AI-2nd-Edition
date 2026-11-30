#include "Catalog.h"

namespace rules
{

const CardDef* Catalog::findCard(const std::string& id) const
{
    const auto found = cards.find(id);
    if (found == cards.end())
    {
        return nullptr;
    }
    return &found->second;
}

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

    CardDef swing;
    swing.id = "pick_swing";
    swing.name = "Pick Swing";
    swing.text = "Deal 5 damage";
    swing.kind = CardKind::Attack;
    swing.rarity = Rarity::Starter;
    swing.cost = 1;
    swing.effects = {Effect{EffectKind::Damage, 5, 1, Target::Chosen}};
    catalog.cards[swing.id] = swing;

    CardDef brace;
    brace.id = "brace";
    brace.name = "Brace";
    brace.text = "Gain 4 Guard";
    brace.kind = CardKind::Skill;
    brace.rarity = Rarity::Starter;
    brace.cost = 1;
    brace.effects = {Effect{EffectKind::Guard, 4, 1, Target::Self}};
    catalog.cards[brace.id] = brace;

    EnemyDef crawler;
    crawler.id = "pale_crawler";
    crawler.name = "Pale Crawler";
    crawler.health = 24;
    catalog.enemies[crawler.id] = crawler;

    return catalog;
}

}
