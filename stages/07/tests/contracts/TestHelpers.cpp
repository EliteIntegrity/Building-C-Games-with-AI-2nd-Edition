#include "TestHelpers.h"
#include <algorithm>   // std::sort, for piles whose order is a secret
#include <cstddef>     // std::size_t and std::ptrdiff_t, for places in lists

using namespace rules;

namespace
{

// The fight as its events tell it, for checkEventsAddUp()
struct Told
{
    int health = 0;
    int guard = 0;
    int stamina = 0;
    int light = 0;
    std::vector<int> enemyHealth;
    std::vector<int> enemyGuard;
    std::vector<int> deaths;     // how many times each enemy died
    std::vector<Card> drawPile;
    std::vector<Card> hand;
    std::vector<Card> discardPile;
    bool shuffled = false;       // whether the draw pile's order is unknown
    bool won = false;
    bool lost = false;
};

// Adds a made-up enemy, with its moves and its pattern if it has any
void addEnemy(Catalog& catalog, const std::string& id,
              const std::string& name, int health,
              const std::vector<MoveDef>& moves = {},
              const std::vector<std::string>& pattern = {})
{
    EnemyDef enemy;
    enemy.id = id;
    enemy.name = name;
    enemy.health = health;
    enemy.moves = moves;
    enemy.pattern = pattern;
    catalog.enemies[id] = enemy;
}

// Adds a made-up card with these effects
void addCard(Catalog& catalog, const std::string& id, const std::string& name,
             const std::string& text, CardKind kind, int cost,
             const std::vector<Effect>& effects)
{
    CardDef card;
    card.id = id;
    card.name = name;
    card.text = text;
    card.kind = kind;
    card.cost = cost;
    card.effects = effects;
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

// The cards of a pile, sorted by number, for a pile whose order is a secret
std::vector<Card> sortedByNumber(std::vector<Card> pile)
{
    std::sort(pile.begin(), pile.end(), [](const Card& a, const Card& b)
              { return a.number < b.number; });
    return pile;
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
        told.shuffled = false;
        break;
    case EventKind::Shuffled:
        // The whole draw pile is shuffled, into an order no event tells
        CHECK(event.amount == static_cast<int>(told.drawPile.size()));
        told.shuffled = true;
        break;
    case EventKind::StaminaChanged:
        told.stamina += event.amount;
        break;
    case EventKind::LightChanged:
        told.light += event.amount;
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
        // Only enemies die. The hero's end is FightLost
        CHECK_MESSAGE(event.who != HERO, "the hero has no Died event");
        if (event.who != HERO)
        {
            told.deaths.at(static_cast<std::size_t>(event.who)) += 1;
        }
        break;
    case EventKind::EnemyMoved:
        CHECK(event.who >= 0);
        CHECK(event.who < static_cast<int>(told.enemyHealth.size()));
        break;
    case EventKind::FightWon:
        told.won = true;
        break;
    case EventKind::FightLost:
        told.lost = true;
        break;
    default:
        break;
    }
}

// The choice the simple player makes now: the first card in the hand that
// it can play, at the first living enemy if it needs a target, or the end
// of the turn if it can play none
Choice simpleChoice(const Fight& fight)
{
    const FightState& state = fight.state();
    int target = NO_TARGET;
    for (std::size_t place = 0; place < state.enemies.size(); ++place)
    {
        if (state.enemies[place].health > 0)
        {
            target = static_cast<int>(place);
            break;
        }
    }

    const int cards = static_cast<int>(state.hand.size());
    for (int card = 0; card < cards; ++card)
    {
        if (fight.canApply(Choice::play(card, target)))
        {
            return Choice::play(card, target);
        }
        if (fight.canApply(Choice::play(card, NO_TARGET)))
        {
            return Choice::play(card, NO_TARGET);
        }
    }
    return Choice::endTurn();
}

}

Catalog testCatalog()
{
    Catalog catalog = starterCatalog();
    addEnemy(catalog, "dummy", "Dummy", 20);
    addEnemy(catalog, "husk", "Husk", 3);

    MoveDef smash;
    smash.id = "smash";
    smash.name = "Smash";
    smash.kind = MoveKind::Attack;
    smash.effects = {Effect{EffectKind::Damage, 10, 1, Target::Hero},
                     Effect{EffectKind::Guard, 5, 1, Target::Self}};
    addEnemy(catalog, "brute", "Brute", 30, {smash}, {"smash"});

    MoveDef dive;
    dive.id = "dive";
    dive.name = "Dive";
    dive.kind = MoveKind::Attack;
    dive.effects = {Effect{EffectKind::ChangeLight, -1, 1, Target::Self},
                    Effect{EffectKind::Damage, 4, 1, Target::Hero}};
    MoveDef dust;
    dust.id = "dust";
    dust.name = "Dust";
    dust.kind = MoveKind::Trick;
    dust.effects = {Effect{EffectKind::ChangeLight, -2, 1, Target::Self}};
    addEnemy(catalog, "moth", "Moth", 8, {dive, dust}, {"dive", "dust"});

    addCard(catalog, "shield_enemy", "Shield Enemy",
            "An enemy you choose gains 6 Guard", CardKind::Skill, 0,
            {Effect{EffectKind::Guard, 6, 1, Target::Chosen}});
    addCard(catalog, "double_hit", "Double Hit", "Deal 3 damage twice",
            CardKind::Attack, 1,
            {Effect{EffectKind::Damage, 3, 2, Target::Chosen}});
    addCard(catalog, "heavy_hit", "Heavy Hit", "Deal 9 damage",
            CardKind::Attack, 2,
            {Effect{EffectKind::Damage, 9, 1, Target::Chosen}});
    addCard(catalog, "sweep", "Sweep", "Deal 4 damage to every enemy",
            CardKind::Attack, 1,
            {Effect{EffectKind::Damage, 4, 1, Target::AllEnemies}});
    addCard(catalog, "wild_throw", "Wild Throw",
            "Deal 3 damage to a random enemy, twice", CardKind::Attack, 0,
            {Effect{EffectKind::Damage, 3, 2, Target::RandomEnemy}});
    addCard(catalog, "rummage", "Rummage", "Draw 2 cards", CardKind::Skill,
            0, {Effect{EffectKind::Draw, 2, 1, Target::Self}});
    addCard(catalog, "second_wind", "Second Wind", "Gain 2 Stamina",
            CardKind::Skill, 0,
            {Effect{EffectKind::GainStamina, 2, 1, Target::Self}});
    addCard(catalog, "brighten", "Brighten", "Gain 3 Light", CardKind::Skill,
            0, {Effect{EffectKind::ChangeLight, 3, 1, Target::Self}});
    addCard(catalog, "snuff", "Snuff", "Lose 2 Light", CardKind::Skill, 0,
            {Effect{EffectKind::ChangeLight, -2, 1, Target::Self}});
    addCard(catalog, "blackout", "Blackout", "Set the Light to 0",
            CardKind::Skill, 0,
            {Effect{EffectKind::SetLight, 0, 1, Target::Self}});
    addCard(catalog, "floodlight", "Floodlight", "Set the Light to 10",
            CardKind::Skill, 0,
            {Effect{EffectKind::SetLight, 10, 1, Target::Self}});
    addCard(catalog, "backfire", "Backfire",
            "Deal 10 damage to yourself, then gain 4 Guard", CardKind::Skill,
            0,
            {Effect{EffectKind::Damage, 10, 1, Target::Self},
             Effect{EffectKind::Guard, 4, 1, Target::Hero}});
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
    setup.shuffleDeck = false;
    return setup;
}

FightSetup firstFight()
{
    FightSetup setup;
    setup.enemies = {"pale_crawler"};
    setup.deck = starterDeck();
    setup.health = 50;
    setup.maxHealth = 50;
    setup.light = 6;
    setup.seed = FIRST_FIGHT_SEED;
    setup.shuffleDeck = true;
    return setup;
}

void playSimply(Fight& fight)
{
    constexpr int MOST_CHOICES = 1000;
    for (int made = 0; made < MOST_CHOICES && !fight.state().over; ++made)
    {
        fight.apply(simpleChoice(fight));
    }
}

Record recordOf(const Fight& fight)
{
    Record record;
    record.version = RULES_VERSION;
    record.seed = fight.seed();
    record.choices = fight.choices();
    return record;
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
    // Before any event: the setup's health and Light, the enemies unhurt,
    // and the deck as the draw pile, in its order
    const FightState& state = fight.state();
    Told told;
    told.health = setup.health;
    told.light = setup.light;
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
    CHECK(told.light == state.light);
    for (std::size_t place = 0; place < state.enemies.size(); ++place)
    {
        CAPTURE(place);
        const Enemy& enemy = state.enemies[place];
        CHECK(told.enemyHealth[place] == enemy.health);
        CHECK(told.enemyGuard[place] == enemy.guard);
        CHECK(told.deaths[place] == (enemy.health == 0 ? 1 : 0));
    }
    if (told.shuffled)
    {
        CHECK(sortedByNumber(told.drawPile) ==
              sortedByNumber(state.drawPile));
    }
    else
    {
        CHECK(told.drawPile == state.drawPile);
    }
    CHECK(told.hand == state.hand);
    CHECK(told.discardPile == state.discardPile);
    CHECK(told.won == state.won);
    CHECK(told.lost == (state.over && !state.won));
}

namespace doctest
{

String StringMaker<Card>::convert(const Card& card)
{
    const std::string text = card.id + "#" + std::to_string(card.number);
    return String(text.c_str());
}

}
