#include "TestHelpers.h"
#include <cstddef>   // std::size_t, for the size of a deck

using namespace rules;

Catalog testCatalog()
{
    Catalog catalog = starterCatalog();
    EnemyDef dummy;
    dummy.id = "dummy";
    dummy.name = "Dummy";
    dummy.health = 20;
    catalog.enemies[dummy.id] = dummy;
    return catalog;
}

std::vector<std::string> copies(const std::string& id, int count)
{
    return std::vector<std::string>(static_cast<std::size_t>(count), id);
}

FightSetup setupWith(const std::vector<std::string>& deck,
                     const std::vector<std::string>& enemies)
{
    FightSetup setup;
    setup.deck = deck;
    setup.enemies = enemies;
    return setup;
}

std::vector<std::string> idsOf(const std::vector<Card>& pile)
{
    std::vector<std::string> ids;
    for (const Card& card : pile)
    {
        ids.push_back(card.id);
    }
    return ids;
}

const Event* lastEvent(const Fight& fight, EventKind kind)
{
    const std::vector<Event>& events = fight.events();
    for (auto event = events.rbegin(); event != events.rend(); ++event)
    {
        if (event->kind == kind)
        {
            return &*event;
        }
    }
    return nullptr;
}
