#pragma once
#include <vector>    // std::vector, for the events and lists of places
#include "Card.h"
#include "Catalog.h"
#include "Choice.h"
#include "Effect.h"
#include "Event.h"
#include "Fight.h"
#include "Status.h"
#include "Trigger.h"

namespace rules
{

// The steps a fight is made of, as Fight.h describes them. Each step changes
// the fight's state and adds the events that say what changed. Fight makes
// one of these for each thing it does, which is why it starts with the hero
// unbeaten and no trigger acting: no choice is allowed once the hero is
// beaten, and every trigger is done by the time a choice is.
//
// Its work is in three files: FightSteps.cpp has the turns and the steps
// they're made of, FightEffects.cpp what each effect does, and Moments.cpp
// the moments and the triggers that act at them
class FightSteps
{
public:
    // Works on this state, adding to these events, with the definitions in
    // this catalog. Shuffles says whether the fight shuffles its piles, as
    // its setup's shuffleDeck does, and nextNumber is the number the next
    // card added to the fight gets, which it counts on from
    FightSteps(const Catalog& catalog, FightState& state,
               std::vector<Event>& events, bool shuffles, int& nextNumber);

    // Starts a fight whose state holds its setup's enemies, deck, finds and
    // Light: FightStarted, the deck's shuffle, the FightStart moment and
    // the first turn
    void start();

    // Plays a card, with a choice that the fight allows
    void play(const Choice& choice);

    // Ends the hero's turn, makes the enemies' turn, and starts the next
    // turn, unless the fight ends first
    void endTurn();

private:
    // Who holds a trigger
    struct Holder
    {
        // The kinds of holder
        enum class Kind
        {
            Find,    // one of the hero's finds
            Gear,    // a piece of Gear in play
            Enemy,
        };

        Kind kind = Kind::Find;
        int place = 0;   // in the hero's finds, in play, or among enemies

        bool operator==(const Holder&) const = default;
    };

    // A trigger that's acting: its holder, and its place among the holder's
    // triggers, from 0
    struct Acting
    {
        Holder holder;
        int trigger = 0;

        bool operator==(const Acting&) const = default;
    };

    // The steps of a turn, in FightSteps.cpp

    // Starts the hero's next turn: from the second turn on, the Guard left
    // is lost and the lamp burns down; then the turn's Stamina and cards
    // come, and the TurnStart moment
    void startTurn();

    // The enemies' turn: every living enemy's Guard is lost, then each one
    // makes its next move, from left to right, and then each one's
    // statuses tick, until the fight ends
    void enemiesTurn();

    // The enemy at this place makes the move named at its place in its
    // pattern, if it has a pattern, and its place moves on
    void move(int enemy);

    // The statuses of the hero, or of the enemy at this place, tick as its
    // turn ends: its Bleed takes health, and then, if it lives, its Bleed,
    // Shaken and Exposed drop, with the rules in StatusRules.h
    void tick(int who);

    // Puts a played card where a played card goes: Gear in play, a used-up
    // card on the used-up pile, and any other on the discard pile
    void putAway(const Card& card, const CardDef& def);

    // Ends the fight if the step just done beat the hero or left no enemy
    // alive, with the FightEnd moment before a win, and says whether it
    // ended. Called once each step is done
    bool ended();

    // Ends the fight as won, with FightWon
    void win();

    // Ends the fight as lost, with FightLost
    void lose();

    // The moments, in Moments.cpp

    // The moment comes: the triggers that act at it act, one at a time, as
    // Fight.h says. Who is the one it's about, for Hurt and EnemyDied: HERO,
    // or an enemy's place
    void moment(Moment moment, int who = HERO);

    // Each of these triggers of one holder that acts at this moment acts,
    // in order, if its holder can act then and it isn't acting already
    void actAt(Moment moment, const Holder& holder,
               const std::vector<Trigger>& triggers);

    // Whether this holder can act now: a find that isn't broken, a piece of
    // Gear in play, or a living enemy
    bool canAct(const Holder& holder) const;

    // The trigger at this place among the holder's acts: its effects are
    // carried out, in order, with the holder as Self, after FindWoke for a
    // find's
    void act(const Holder& holder, int place, const Trigger& trigger);

    // What each effect does, in FightEffects.cpp

    // Carries out an effect, if its condition holds as it starts. Actor is
    // whoever acts, HERO or an enemy's place, and chosen is the enemy a
    // card was played at, or NO_TARGET
    void carryOut(const Effect& effect, int actor, int chosen);

    // Carries out each of the times of an effect whose condition held
    void carryOutTimes(const Effect& effect, int actor, int chosen);

    // Whom one time of an effect aimed at this target lands on: HERO, or
    // the places of enemies. A random enemy is picked here, from the fight
    // stream
    std::vector<int> targets(Target target, int actor, int chosen);

    // One time of a Damage, Guard, Heal or ApplyStatus effect lands on the
    // hero, or the enemy at this place, from the actor
    void landOn(const Effect& effect, int actor, int who);

    // A hit of this amount from the attacker lands on the hero, or the enemy
    // at this place, with what Amounts.h says it deals. Guard takes it
    // first, and then health
    void hit(int attacker, int who, int amount);

    // The hero, or the enemy at this place, loses this much health, as much
    // as it has, with this much Guard lost first, as a hit past its Guard or
    // a Bleed does: Damaged, a find breaking to save the hero, and then the
    // Hurt moment, or a death
    void loseHealth(int who, int loss, int blocked);

    // The giver gives the hero, or the enemy at this place, one time of a
    // Guard effect of this amount, with an event unless it comes to nothing
    void gainGuard(int giver, int who, int amount);

    // The hero, or the enemy at this place, gains this much health, but
    // never more than takes it to its most, with an event unless it's none
    void heal(int who, int amount);

    // The hero, or the enemy at this place, gains this many points of a
    // status, with an event unless it's none
    void applyStatus(int who, Status status, int amount);

    // One time of an AddCard effect: its amount in new cards, each with the
    // next number, go to the pile it names
    void addCards(const Effect& effect);

    // Changes the hero's Stamina by this much, but never below 0, with an
    // event unless it doesn't change
    void changeStamina(int change);

    // Sets the Light to this, kept from 0 to MAX_LIGHT, with an event and
    // the LightChanged and LightFell moments, unless it doesn't change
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

    // The Guard of the hero, or of the enemy at this place
    int& guardOf(int who);

    // The health of the hero, or of the enemy at this place
    int& healthOf(int who);

    // The most health of the hero, or of the enemy at this place
    int maxHealthOf(int who) const;

    // The statuses of the hero, or of the enemy at this place
    StatusPoints& statusesOf(int who);

    // The places of the enemies still alive, from left to right
    std::vector<int> livingEnemies() const;

    const Catalog& catalog_;
    FightState& state_;
    std::vector<Event>& events_;
    bool shuffles_ = true;
    int& nextNumber_;               // the number of the next card added
    bool beaten_ = false;           // whether the hero's health reached 0
    std::vector<Acting> acting_;    // the triggers acting now, the latest
                                    // last
};

}
