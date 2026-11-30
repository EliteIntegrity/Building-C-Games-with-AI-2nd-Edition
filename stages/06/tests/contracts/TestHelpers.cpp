#include "TestHelpers.h"
#include <cstddef>   // std::size_t and std::ptrdiff_t, for places in lists

using namespace rules;

namespace
{

// The fight as its events tell it, for checkEventsAddUp()
struct Told
{
    int health = 0;
    int guard = 0;
    int stamina = 0;
    std::vector<int> enemyHealth;
    std::vector<int> enemyGuard;
    std::vector<int> deaths;     // how many times each enemy died
    std::vector<Card> drawPile;
    std::vector<Card> hand;
    std::vector<Card> discardPile;
    bool won = false;
};

// Adds a made-up enemy that never moves
void addEnemy(Catalog& catalog, const std::string& id,
              const std::string& name, int health)
{
    EnemyDef enemy;
    enemy.id = id;
    enemy.name = name;
    enemy.health = health;
    catalog.enemies[id] = enemy;
}

// Adds a made-up card with one effect
void addCard(Catalog& catalog, const std::string& id, const std::string& name,
             const std::string& text, CardKind kind, int cost,
             const Effect& effect)
{
    CardDef card;
    card.id = id;
    card.name = name;
    card.text = text;
    card.kind = kind;
    card.cost = cost;
    card.effects = {effect};
    catalog.cards[id] = card;
}

// Takes a card out of a pile, if it's there
void takeOut(std::vector<Card>& pile, const Card& card)
{
    for (auto place = pile.begin(); place != pile.end(); ++place)
    {
        if (*place == card)
        {
            pile.erase(place);
            return;
        }
    }
}

// The Guard the events have given the hero, or the enemy at this place
int& guardOf(Told& told, int who)
{
    if (who == HERO)
    {
        return told.guard;
    }
    return told.enemyGuard.at(static_cast<std::size_t>(who));
}

// The health the events have left the hero, or the enemy at this place
int& healthOf(Told& told, int who)
{
    if (who == HERO)
    {
        return told.health;
    }
    return told.enemyHealth.at(static_cast<std::size_t>(who));
}

// Changes what the event says changed
void follow(Told& told, const Event& event)
{
    switch (event.kind)
    {
    case EventKind::Drew:
        takeOut(told.drawPile, event.card);
        told.hand.push_back(event.card);
        break;
    case EventKind::Played:
        takeOut(told.hand, event.card);
        break;
    case EventKind::Discarded:
        takeOut(told.hand, event.card);
        told.discardPile.push_back(event.card);
        break;
    case EventKind::DrawPileRefilled:
        // Only an empty draw pile is refilled, with the whole discard pile
        CHECK(told.drawPile.empty());
        CHECK(event.amount == static_cast<int>(told.discardPile.size()));
        told.drawPile = told.discardPile;
        told.discardPile.clear();
        break;
    case EventKind::StaminaChanged:
        told.stamina += event.amount;
        break;
    case EventKind::GuardGained:
        guardOf(told, event.who) += event.amount;
        break;
    case EventKind::GuardLost:
        guardOf(told, event.who) -= event.amount;
        break;
    case EventKind::Damaged:
        guardOf(told, event.who) -= event.blocked;
        healthOf(told, event.who) -= event.amount;
        break;
    case EventKind::Died:
        told.deaths.at(static_cast<std::size_t>(event.who)) += 1;
        break;
    case EventKind::FightWon:
        told.won = true;
        break;
    default:
        break;
    }
}

}

Catalog testCatalog()
{
    Catalog catalog = starterCatalog();
    addEnemy(catalog, "dummy", "Dummy", 20);
    addEnemy(catalog, "husk", "Husk", 3);
    addCard(catalog, "shield_enemy", "Shield Enemy",
            "An enemy you choose gains 6 Guard", CardKind::Skill, 0,
            Effect{EffectKind::Guard, 6, 1, Target::Chosen});
    addCard(catalog, "double_hit", "Double Hit", "Deal 3 damage twice",
            CardKind::Attack, 1,
            Effect{EffectKind::Damage, 3, 2, Target::Chosen});
    addCard(catalog, "heavy_hit", "Heavy Hit", "Deal 9 damage",
            CardKind::Attack, 2,
            Effect{EffectKind::Damage, 9, 1, Target::Chosen});
    return catalog;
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

std::vector<std::string> copies(const std::string& id, int count)
{
    return std::vector<std::string>(
        static_cast<std::size_t>(count > 0 ? count : 0), id);
}

std::vector<std::string> mixedDeck()
{
    return {"pick_swing", "brace", "pick_swing", "brace", "pick_swing",
            "brace", "brace", "pick_swing", "pick_swing", "brace",
            "pick_swing", "brace"};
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

bool refuses(Fight& fight, const Choice& choice)
{
    const std::string before = fight.state().describe();
    const std::size_t events = fight.events().size();
    const std::size_t choices = fight.choices().size();

    const bool allowed = fight.canApply(choice);
    const bool made = fight.apply(choice);
    return !allowed && !made && fight.state().describe() == before &&
           fight.events().size() == events &&
           fight.choices().size() == choices;
}

std::vector<Event> choose(Fight& fight, const Choice& choice)
{
    const auto first = static_cast<std::ptrdiff_t>(fight.events().size());
    REQUIRE_MESSAGE(fight.apply(choice), "the fight refused card ",
                    choice.card, " at target ", choice.target);
    return std::vector<Event>(fight.events().begin() + first,
                              fight.events().end());
}

std::vector<EventKind> kindsOf(const std::vector<Event>& events)
{
    std::vector<EventKind> kinds;
    for (const Event& event : events)
    {
        kinds.push_back(event.kind);
    }
    return kinds;
}

std::vector<int> amountsOf(const std::vector<Event>& events, EventKind kind)
{
    std::vector<int> amounts;
    for (const Event& event : events)
    {
        if (event.kind == kind)
        {
            amounts.push_back(event.amount);
        }
    }
    return amounts;
}

std::vector<Card> cardsOf(const std::vector<Event>& events, EventKind kind)
{
    std::vector<Card> cards;
    for (const Event& event : events)
    {
        if (event.kind == kind)
        {
            cards.push_back(event.card);
        }
    }
    return cards;
}

std::pair<std::vector<Event>, std::vector<Event>> splitAt(
    const std::vector<Event>& events, EventKind kind)
{
    std::size_t at = 0;
    while (at < events.size() && events[at].kind != kind)
    {
        ++at;
    }
    const auto middle = events.begin() + static_cast<std::ptrdiff_t>(at);
    return {std::vector<Event>(events.begin(), middle),
            std::vector<Event>(middle, events.end())};
}

void checkEventsAddUp(const Fight& fight, const FightSetup& setup)
{
    // Before any event: the setup's health, the enemies unhurt, and the
    // deck as the draw pile
    const FightState& state = fight.state();
    Told told;
    told.health = setup.health;
    for (const Enemy& enemy : state.enemies)
    {
        told.enemyHealth.push_back(enemy.maxHealth);
        told.enemyGuard.push_back(0);
        told.deaths.push_back(0);
    }
    for (std::size_t place = 0; place < setup.deck.size(); ++place)
    {
        told.drawPile.push_back(
            Card{setup.deck[place], static_cast<int>(place)});
    }

    for (const Event& event : fight.events())
    {
        follow(told, event);
    }

    CHECK(told.health == state.health);
    CHECK(told.guard == state.guard);
    CHECK(told.stamina == state.stamina);
    for (std::size_t place = 0; place < state.enemies.size(); ++place)
    {
        CAPTURE(place);
        const Enemy& enemy = state.enemies[place];
        CHECK(told.enemyHealth[place] == enemy.health);
        CHECK(told.enemyGuard[place] == enemy.guard);
        CHECK(told.deaths[place] == (enemy.health == 0 ? 1 : 0));
    }
    CHECK(told.drawPile == state.drawPile);
    CHECK(told.hand == state.hand);
    CHECK(told.discardPile == state.discardPile);
    CHECK(told.won == state.won);
}

namespace doctest
{

String StringMaker<Card>::convert(const Card& card)
{
    const std::string text = card.id + "#" + std::to_string(card.number);
    return String(text.c_str());
}

}
