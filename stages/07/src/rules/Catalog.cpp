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

    CardDef trim;
    trim.id = "trim_the_wick";
    trim.name = "Trim the Wick";
    trim.text = "Gain 1 Light, then draw a card";
    trim.kind = CardKind::Skill;
    trim.rarity = Rarity::Starter;
    trim.cost = 0;
    trim.effects = {Effect{EffectKind::ChangeLight, 1, 1, Target::Self},
                    Effect{EffectKind::Draw, 1, 1, Target::Self}};
    catalog.cards[trim.id] = trim;

    MoveDef bite;
    bite.id = "bite";
    bite.name = "Bite";
    bite.kind = MoveKind::Attack;
    bite.effects = {Effect{EffectKind::Damage, 6, 1, Target::Hero}};

    MoveDef hunker;
    hunker.id = "hunker";
    hunker.name = "Hunker";
    hunker.kind = MoveKind::Guard;
    hunker.effects = {Effect{EffectKind::Guard, 8, 1, Target::Self}};

    EnemyDef crawler;
    crawler.id = "pale_crawler";
    crawler.name = "Pale Crawler";
    crawler.health = 24;
    crawler.moves = {bite, hunker};
    crawler.pattern = {"bite", "bite", "hunker"};
    catalog.enemies[crawler.id] = crawler;

    return catalog;
}

std::vector<std::string> starterDeck()
{
    std::vector<std::string> deck(4, "pick_swing");
    deck.insert(deck.end(), 4, "brace");
    deck.insert(deck.end(), 2, "trim_the_wick");
    return deck;
}

}
