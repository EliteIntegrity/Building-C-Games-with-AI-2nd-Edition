#pragma once
#include <vector>    // std::vector, for the events and lists of places
#include "Catalog.h"
#include "Choice.h"
#include "Effect.h"
#include "Event.h"
#include "Fight.h"

namespace rules
{

// The steps a fight is made of, as Fight.h describes them. Each step changes
// the fight's state and adds the events that say what changed. Fight makes
// one of these for each thing it does, which is why it starts with the hero
// unbeaten: no choice is allowed once the hero is
class FightSteps
{
public:
    // Works on this state, adding to these events, with the definitions in
    // this catalog. Shuffles says whether the fight shuffles its piles, as
    // its setup's shuffleDeck does
    FightSteps(const Catalog& catalog, FightState& state,
               std::vector<Event>& events, bool shuffles);

    // Starts a fight whose state holds its setup's enemies, deck and Light:
    // FightStarted, the deck's shuffle and the first turn
    void start();

    // Plays a card, with a choice that the fight allows
    void play(const Choice& choice);

    // Ends the hero's turn, makes the enemies' turn, and starts the next
    // turn, unless the fight ends first
    void endTurn();

private:
    // Starts the hero's next turn: the Guard left is lost, the lamp burns
    // down from the second turn on, and the turn's Stamina and cards come
    void startTurn();

    // The enemies' turn: every living enemy's Guard is lost, and then each
    // one makes its next move, from left to right, until the fight ends
    void enemiesTurn();

    // The enemy at this place makes the move named at its place in its
    // pattern, if it has a pattern, and its place moves on
    void move(int enemy);

    // Carries out an effect once for each of its times. Actor is whoever
    // acts, HERO or an enemy's place, and chosen is the enemy a card was
    // played at, or NO_TARGET
    void carryOut(const Effect& effect, int actor, int chosen);

    // Whom one time of an effect aimed at this target lands on: HERO, or
    // the places of enemies. A random enemy is picked here, from the fight
    // stream
    std::vector<int> targets(Target target, int actor, int chosen);

    // Hits the hero, or the enemy at this place, for this much damage,
    // never less than 0. Guard takes it first and then health, which never
    // goes below 0. An enemy left with none dies, and a hero left with none
    // is beaten
    void hit(int who, int damage);

    // Gives the hero, or the enemy at this place, this much Guard, with an
    // event. An amount below 1 gives nothing
    void gainGuard(int who, int amount);

    // Changes the hero's Stamina by this much, but never below 0, with an
    // event unless it doesn't change
    void changeStamina(int change);

    // Sets the Light to this, kept from 0 to MAX_LIGHT, with an event unless
    // it doesn't change
    void setLight(int light);

    // Draws this many cards, or as many as the piles hold
    void draw(int count);

    // Draws the top card of the draw pile into the hand. When the draw pile
    // is empty, the discard pile becomes the draw pile first, and is
    // shuffled if the fight shuffles. Returns false, and draws nothing,
    // when both are empty
    bool drawCard();

    // Shuffles the draw pile with the shuffle stream, with an event
    void shuffleDrawPile();

    // Ends the fight as won, with FightWon
    void win();

    // Ends the fight as lost, with FightLost
    void lose();

    // The Guard of the hero, or of the enemy at this place
    int& guardOf(int who);

    // The health of the hero, or of the enemy at this place
    int& healthOf(int who);

    // The places of the enemies still alive, from left to right
    std::vector<int> livingEnemies() const;

    const Catalog& catalog_;
    FightState& state_;
    std::vector<Event>& events_;
    bool shuffles_ = true;
    bool beaten_ = false;   // whether the hero's health has reached 0
};

}
