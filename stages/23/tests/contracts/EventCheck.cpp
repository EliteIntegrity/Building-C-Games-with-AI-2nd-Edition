// checkEventsAddUp(), which follows a fight's events from its setup and
// checks that they add up to its state, as the screen will follow them. It
// was in TestHelpers.cpp until Chapter 11's events made that file too long.
// From Chapter 14, it checks each event's parts too, with PartCheck.h
#include <algorithm>   // std::sort, for piles whose order is a secret
#include <cstddef>     // std::size_t, for places in lists
#include "PartCheck.h"
#include "TestHelpers.h"

using namespace rules;

namespace
{

// The fight as its events tell it
struct Told
{
    int health = 0;
    int guard = 0;
    int stamina = 0;
    int light = 0;
    StatusPoints statuses;
    std::vector<int> enemyHealth;
    std::vector<int> enemyGuard;
    std::vector<StatusPoints> enemyStatuses;
    std::vector<int> deaths;     // how many times each enemy died
    std::vector<Card> drawPile;
    std::vector<Card> hand;
    std::vector<Card> discardPile;
    std::vector<Card> usedUpPile;
    std::vector<Card> inPlay;
    std::vector<bool> broken;    // whether each of the hero's finds broke
    int nextNumber = 0;          // the number the next card added must have
    bool shuffled = false;       // whether the draw pile's order is unknown
    bool won = false;
    bool lost = false;
};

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

// The statuses the events have given the hero, or the enemy at this place
StatusPoints& statusesOf(Told& told, int who)
{
    if (who == HERO)
    {
        return told.statuses;
    }
    return told.enemyStatuses.at(static_cast<std::size_t>(who));
}

// Whether the events have told of the hero, or of an enemy at this place
bool isSomeone(const Told& told, int who)
{
    return who == HERO ||
           (who >= 0 && who < static_cast<int>(told.enemyHealth.size()));
}

// The fight just before this event, as the events have told it, which
// checkEventParts() checks the event's parts against, from Chapter 14
Before beforeOf(Told& told, const Event& event)
{
    Before before;
    before.light = told.light;
    before.enemies = static_cast<int>(told.enemyHealth.size());
    if (isSomeone(told, event.who))
    {
        before.health = healthOf(told, event.who);
        before.guard = guardOf(told, event.who);
        before.statuses = statusesOf(told, event.who);
    }
    if (isSomeone(told, event.by))
    {
        before.byStatuses = statusesOf(told, event.by);
    }
    return before;
}

// Whether a FindWoke or FindBroke event names one of the hero's finds that
// hasn't broken
bool namesWholeFind(const Told& told, const Event& event)
{
    return event.amount >= 0 &&
           event.amount < static_cast<int>(told.broken.size()) &&
           !told.broken[static_cast<std::size_t>(event.amount)];
}

// How many enemies the events have left alive
int livingOf(const Told& told)
{
    int living = 0;
    for (const int health : told.enemyHealth)
    {
        living += health > 0 ? 1 : 0;
    }
    return living;
}

// Adds an enemy that arrived, from Chapter 12: at the right-hand end, with
// the health it arrives with, no Guard and no statuses, while there's room
void followArrival(Told& told, const Event& event)
{
    CHECK_MESSAGE(event.who == static_cast<int>(told.enemyHealth.size()),
                  "an enemy arrived at ", event.who,
                  ", not at the right-hand end");
    CHECK(event.amount > 0);
    CHECK_MESSAGE(livingOf(told) < MOST_ENEMIES,
                  "an enemy arrived with MOST_ENEMIES alive");
    told.enemyHealth.push_back(event.amount);
    told.enemyGuard.push_back(0);
    told.enemyStatuses.push_back(StatusPoints{});
    told.deaths.push_back(0);
}

// Changes what one of Chapter 11's events says changed
void followNew(Told& told, const Event& event)
{
    switch (event.kind)
    {
    case EventKind::UsedUp:
        takeOut(told.hand, event.card);
        told.usedUpPile.push_back(event.card);
        break;
    case EventKind::PutInPlay:
        takeOut(told.hand, event.card);
        told.inPlay.push_back(event.card);
        break;
    case EventKind::CardAdded:
        // A new card has the next number, after the deck's and the others
        // added before it
        CHECK(event.card.number == told.nextNumber);
        told.nextNumber += 1;
        if (event.pile == Pile::Hand)
        {
            told.hand.push_back(event.card);
        }
        else
        {
            told.discardPile.push_back(event.card);
        }
        break;
    case EventKind::Healed:
        CHECK(event.amount > 0);
        healthOf(told, event.who) += event.amount;
        break;
    case EventKind::StatusChanged:
        CHECK(event.amount != 0);
        statusesOf(told, event.who)[event.status] += event.amount;
        break;
    case EventKind::FindWoke:
        CHECK_MESSAGE(namesWholeFind(told, event),
                      "FindWoke names no find that isn't broken");
        break;
    case EventKind::FindBroke:
        CHECK_MESSAGE(namesWholeFind(told, event),
                      "FindBroke names no find that isn't broken");
        if (namesWholeFind(told, event))
        {
            told.broken[static_cast<std::size_t>(event.amount)] = true;
        }
        break;
    case EventKind::Arrived:
        followArrival(told, event);
        break;
    case EventKind::HealthSet:
        // From Chapter 14: the health a dev command set, which is never 0
        CHECK(event.amount > 0);
        healthOf(told, event.who) = event.amount;
        break;
    default:
        break;
    }
}

// Changes what the event says changed, once its parts are checked against
// the fight just before it
void follow(Told& told, const Event& event)
{
    checkEventParts(event, beforeOf(told, event));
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
        followNew(told, event);
        break;
    }
}

}

void checkEventsAddUp(const Fight& fight, const FightSetup& setup)
{
    // Before any event: the setup's health and Light, the setup's enemies
    // unhurt, the deck as the draw pile, in its order, and no find broken.
    // The enemies called in come with their Arrived events
    const FightState& state = fight.state();
    Told told;
    told.health = setup.health;
    told.light = setup.light;
    REQUIRE(state.enemies.size() >= setup.enemies.size());
    for (std::size_t place = 0; place < setup.enemies.size(); ++place)
    {
        CHECK(state.enemies[place].id == setup.enemies[place]);
        told.enemyHealth.push_back(state.enemies[place].maxHealth);
        told.enemyGuard.push_back(0);
        told.enemyStatuses.push_back(StatusPoints{});
        told.deaths.push_back(0);
    }
    for (std::size_t place = 0; place < setup.deck.size(); ++place)
    {
        told.drawPile.push_back(
            Card{setup.deck[place], static_cast<int>(place)});
    }
    told.broken = std::vector<bool>(setup.finds.size(), false);
    told.nextNumber = static_cast<int>(setup.deck.size());

    for (const Event& event : fight.events())
    {
        follow(told, event);
    }

    CHECK(told.health == state.health);
    CHECK(state.health <= state.maxHealth);
    CHECK(told.guard == state.guard);
    CHECK(told.stamina == state.stamina);
    CHECK(told.light == state.light);
    CHECK(told.statuses == state.statuses);
    REQUIRE(told.enemyHealth.size() == state.enemies.size());
    for (std::size_t place = 0; place < state.enemies.size(); ++place)
    {
        CAPTURE(place);
        const Enemy& enemy = state.enemies[place];
        CHECK(told.enemyHealth[place] == enemy.health);
        CHECK(enemy.health <= enemy.maxHealth);
        CHECK(told.enemyGuard[place] == enemy.guard);
        CHECK(told.enemyStatuses[place] == enemy.statuses);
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
    CHECK(told.usedUpPile == state.usedUpPile);
    CHECK(told.inPlay == state.inPlay);
    REQUIRE(state.finds.size() == setup.finds.size());
    for (std::size_t place = 0; place < state.finds.size(); ++place)
    {
        CAPTURE(place);
        CHECK(state.finds[place].id == setup.finds[place]);
        CHECK(state.finds[place].broken == told.broken[place]);
    }
    CHECK(told.won == state.won);
    CHECK(told.lost == (state.over && !state.won));
}
