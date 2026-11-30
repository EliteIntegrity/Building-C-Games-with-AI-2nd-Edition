#pragma once
#include <string>    // std::string, for ids and describe()
#include <vector>    // std::vector, for the enemies, piles, events and choices
#include "Card.h"
#include "Catalog.h"
#include "Choice.h"
#include "Event.h"

namespace rules
{

// The Stamina the hero has at the start of each turn
constexpr int STAMINA_PER_TURN = 3;

// How many cards the hero draws at the start of each turn
constexpr int HAND_SIZE = 5;

// What the hero brings into a fight, and what it's against
struct FightSetup
{
    std::vector<std::string> enemies;   // enemy ids, from left to right

    // Card ids, drawn in this order, from the first. Each card's number in
    // the fight is its place here, from 0
    std::vector<std::string> deck;

    int health = 50;
    int maxHealth = 50;
};

// An enemy in a fight
struct Enemy
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;   // lost as the enemies' turn starts, from Chapter 7
};

// Everything about a fight that can change. The screen reads it
struct FightState
{
    int health = 0;
    int maxHealth = 0;
    int guard = 0;     // the hero's Guard
    int stamina = 0;
    int turn = 0;
    bool over = false;
    bool won = false;

    // From left to right. An enemy that dies keeps its place, at 0 health,
    // so the others keep theirs
    std::vector<Enemy> enemies;

    std::vector<Card> drawPile;      // the next card to be drawn first
    std::vector<Card> hand;          // in the order the cards were drawn
    std::vector<Card> discardPile;   // in the order they arrived, the latest
                                     // last

    // The whole fight as text, for tests. States that differ in anything
    // are described differently, but the layout is the code's to choose,
    // and later chapters add to it
    std::string describe() const;
};

// One fight, from the first turn to a win or a loss.
//
// Each turn starts with TurnStarted. Then the hero's Guard is lost, the hero
// has STAMINA_PER_TURN Stamina, and HAND_SIZE cards are drawn from the top
// of the draw pile. When a card is to be drawn and the draw pile is empty,
// the discard pile becomes the draw pile, in the order its cards went there,
// with a DrawPileRefilled event. (Chapter 7 shuffles it instead.) When both
// piles are empty, the drawing stops.
//
// Playing a card takes it out of the hand, and the cards after it move up a
// place. The hero pays its cost, its effects are carried out in order, and
// it goes on the discard pile. Its events are Played, StaminaChanged unless
// it costs 0, its effects' events, and Discarded.
//
// Ending the turn puts the rest of the hand on the discard pile, in order,
// and loses the Stamina left unspent. Then the next turn starts. (Chapter 7
// puts the enemies' turn in between.)
//
// The fight is won when the last enemy dies. FightWon is the last event of
// the choice that killed it, and then no choice is allowed.
class Fight
{
public:
    // Starts the fight and its first turn. The catalog must outlive the
    // fight, and the setup must only name what the catalog has
    Fight(const Catalog& catalog, const FightSetup& setup);

    // A temporary catalog would be gone before the fight is, so the
    // compiler refuses one
    Fight(Catalog&& catalog, const FightSetup& setup) = delete;

    // Whether a choice is allowed now. Nothing is once the fight is over.
    // Until then, ending the turn is, and so is playing a card in the hand
    // that costs no more than the Stamina left: at a living enemy if it
    // needs a target, as needsTarget() says, and with NO_TARGET if not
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

private:
    // Yours to add to: your implementation may add private members, but
    // the public part above is the contract, and doesn't change
    const Catalog* catalog_ = nullptr;
    FightState state_;
    std::vector<Event> events_;
    std::vector<Choice> choices_;
};

// Empty if the setup only names enemies and cards the catalog has, and has
// at least one enemy. Otherwise, what's wrong
std::string checkSetup(const Catalog& catalog, const FightSetup& setup);

}
