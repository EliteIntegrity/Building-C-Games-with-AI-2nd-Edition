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
    setup.shuffleDeck = false;
    return setup;
}

FightSetup firstFight()
{
    FightSetup setup;
    setup.deck = starterDeck();
    setup.enemies = {"pale_crawler"};
    setup.seed = 42;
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

// The place of the first living enemy, or NO_TARGET if there isn't one
static int firstLivingEnemy(const Fight& fight)
{
    const std::vector<Enemy>& enemies = fight.state().enemies;
    for (int i = 0; i < static_cast<int>(enemies.size()); ++i)
    {
        if (enemies[i].health > 0)
        {
            return i;
        }
    }
    return NO_TARGET;
}

void playSimply(Fight& fight)
{
    for (int step = 0; step < 200 && !fight.state().over; ++step)
    {
        int target = firstLivingEnemy(fight);
        int handSize = static_cast<int>(fight.state().hand.size());
        bool played = false;
        for (int card = 0; card < handSize && !played; ++card)
        {
            played = fight.apply(Choice::play(card, target)) ||
                     fight.apply(Choice::play(card));
        }
        if (!played)
        {
            fight.apply(Choice::endTurn());
        }
    }
}
