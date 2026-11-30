#pragma once
#include <string>    // std::string, for ids and describe()
#include <vector>    // std::vector, for the piles, enemies and events
#include "Card.h"
#include "Catalog.h"
#include "Choice.h"
#include "Event.h"

namespace rules
{

// The fight's fixed numbers
constexpr int STAMINA_PER_TURN = 3;
constexpr int HAND_SIZE = 5;       // the cards drawn at the start of a turn

// What the hero brings into a fight, and what it's against
struct FightSetup
{
    std::vector<std::string> deck;      // card ids, drawn in this order
    std::vector<std::string> enemies;   // enemy ids, from left to right
    int health = 50;
    int maxHealth = 50;
};

// An enemy in a fight
struct Enemy
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
};

// Everything about a fight that can change. The screen reads it, and
// describe() writes all of it out
struct FightState
{
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    int stamina = 0;
    int turn = 0;
    bool over = false;
    bool won = false;
    std::vector<Card> drawPile;   // the first card is the next one drawn
    std::vector<Card> hand;
    std::vector<Card> discardPile;
    std::vector<Enemy> enemies;
};

// One fight, from the first hand to a win
class Fight
{
public:
    // Starts the fight and its first turn. The catalog must outlive the
    // fight, and the setup must only name what the catalog has
    Fight(const Catalog& catalog, const FightSetup& setup);

    // A temporary catalog would be gone before the fight is, so the
    // compiler refuses one
    Fight(Catalog&& catalog, const FightSetup& setup) = delete;

    // Whether a choice is allowed now
    bool canApply(const Choice& choice) const;

    // The one door in: makes a choice. Returns false, and changes nothing,
    // if the choice isn't allowed
    bool apply(const Choice& choice);

    // Everything that can change
    const FightState& state() const;

    // Everything that's happened, in order
    const std::vector<Event>& events() const;

    // Every choice that was allowed, in order
    const std::vector<Choice>& choices() const;

    // A text dump of the whole fight, for tests and for finding bugs
    std::string describe() const;

private:
    // Yours to add to: your implementation may add private members, but
    // the public part above is the contract, and doesn't change
    const Catalog* catalog_ = nullptr;
    FightState state_;
    std::vector<Event> events_;
    std::vector<Choice> choices_;
};

// Empty if the setup only names cards and enemies the catalog has, and
// has at least one enemy. Otherwise, what's wrong
std::string checkSetup(const Catalog& catalog, const FightSetup& setup);

}
