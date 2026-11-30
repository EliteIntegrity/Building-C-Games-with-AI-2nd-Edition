#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for the seed and hash
#include <string>    // std::string, for ids and describe()
#include <vector>    // std::vector, for the enemies, piles, events and choices
#include "Card.h"
#include "Catalog.h"
#include "Choice.h"
#include "Event.h"
#include "Rng.h"
#include "View.h"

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

    // Card ids. Each card's number in the fight is its place here, from 0
    std::vector<std::string> deck;

    int health = 50;
    int maxHealth = 50;

    // The Light the fight starts at, from 0 to MAX_LIGHT: the lamp's level,
    // which is 6 as a run starts
    int light = 6;

    // Where the fight's random numbers come from. The same setup and the
    // same choices make the same fight, on every computer
    std::uint32_t seed = 0;

    // Whether the fight shuffles: the deck as the fight starts, and the
    // discard pile whenever it becomes the draw pile. Tests turn it off to
    // keep a deck's order. Then the deck is drawn in its order, from the
    // first, and the discard pile in the order its cards went there
    bool shuffleDeck = true;
};

// An enemy in a fight
struct Enemy
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;          // lost as the enemies' turn starts
    int patternPlace = 0;   // its place in its pattern, from 0: its next
                            // move is the one named there
};

// Everything about a fight as it is now. Tests may read all of it, but the
// screen and the bot see only the View
struct FightState
{
    int health = 0;
    int maxHealth = 0;
    int guard = 0;     // the hero's Guard
    int stamina = 0;
    int light = 0;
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

    // The setup's seed, and the fight's two streams of random numbers, made
    // from it as the fight starts: Rng(streamSeed(seed, Stream::Shuffles))
    // for the shuffles, and Rng(streamSeed(seed, Stream::Fights)) for
    // everything else that's random. So picking a random enemy never
    // changes the order of the deck
    std::uint32_t seed = 0;
    Rng shuffleStream{0};
    Rng fightStream{0};

    // The whole fight as text, for tests. States that differ in anything
    // are described differently, which for a stream means in how many
    // numbers it has used, as Rng::used() says. The layout is the code's to
    // choose, and later chapters add to it
    std::string describe() const;
};

// One fight, from the first turn to a win or a loss.
//
// The fight starts with FightStarted. The deck becomes the draw pile, in its
// order, and unless the setup's shuffleDeck is false, the draw pile is then
// shuffled with the shuffle stream, with a Shuffled event, if it holds any
// cards. Then the first turn starts, with the Light at the setup's.
//
// Each turn starts with TurnStarted. Then the hero's Guard is lost, and
// then, from the second turn on, the lamp burns down: the Light drops by 1,
// unless it's 0. The hero has STAMINA_PER_TURN Stamina, and HAND_SIZE cards
// are drawn from the top of the draw pile. When a card is to be drawn and
// the draw pile is empty, the discard pile becomes the draw pile, with a
// DrawPileRefilled event, and is shuffled, with a Shuffled event, unless
// shuffleDeck is false; then its cards keep the order they went there in.
// When both piles are empty, the drawing stops.
//
// Playing a card takes it out of the hand, and the cards after it move up a
// place. The hero pays its cost, its effects are carried out in order, and
// it goes on the discard pile. Its events are Played, StaminaChanged unless
// it costs 0, its effects' events, and Discarded.
//
// Ending the turn puts the rest of the hand on the discard pile, in order,
// and loses the Stamina left unspent. Then comes the enemies' turn. Each
// living enemy's Guard is lost, from left to right. Then each living enemy,
// from left to right, makes the move named at its place in its pattern:
// EnemyMoved, then the move's effects, in order, with the enemy as Self.
// Then its place moves on to the next, or back to the first after the last.
// An enemy with no pattern does nothing. Then the next turn starts.
//
// An effect aimed at RandomEnemy picks one of the living enemies, counted
// from 0 from left to right, with fightStream.range(0, living - 1), even
// when only one is alive. It picks again for each of its times, and draws
// no number when none is alive.
//
// The Light never goes below 0 or above MAX_LIGHT, and LightChanged says how
// much it changed. A change that can't happen, such as a gain at
// MAX_LIGHT, makes no event.
//
// The fight is won when the last enemy dies, and FightWon is the last event
// of the choice that killed it. It's lost when the hero's health reaches 0.
// Then nothing more in that choice is carried out, not even the rest of the
// card or move that did it, though a card still goes on the discard pile,
// and FightLost is the choice's last event. Either way, the fight is then
// over, and no choice is allowed.
class Fight
{
public:
    // Starts the fight and its first turn. The catalog must outlive the
    // fight, and the setup must be one that checkSetup() passes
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

    // Everything about the fight as it is now
    const FightState& state() const;

    // Everything that's happened, in order
    const std::vector<Event>& events() const;

    // Every choice that was allowed, in order
    const std::vector<Choice>& choices() const;

    // What the player can see now: the state, as a FightView holds it, with
    // the draw pile sorted by number, and each enemy's intention as
    // seenIntention() gives it
    FightView view() const;

    // How much the Light lets the player see now: Bright from BRIGHT_LIGHT
    // up, Dim from 1 to BRIGHT_LIGHT - 1, and Dark at 0
    Visibility visibility() const;

    // What the player can see of the next move of the enemy at this place:
    // its kind and its number in the Bright, only its kind in the Dim, and
    // nothing in the Dark. Nothing, too, for an enemy that's dead or has no
    // pattern, and for a place with no enemy
    Intention seenIntention(int enemy) const;

    // The setup's seed, which a record of the fight keeps
    std::uint32_t seed() const;

    // The FNV-1a hash, from Hash.h, of the whole fight as text: the state,
    // as describe() gives it, and every field of every event, in order. The
    // same setup and the same choices give the same hash on every computer
    // and in every build, so a replay proves it reached the same end by
    // matching it. As with describe(), the text's layout is the code's
    std::uint64_t hash() const;

private:
    // Yours to add to: your implementation may add private members, but
    // the public part above is the contract, and doesn't change
    const Catalog* catalog_ = nullptr;
    FightState state_;
    std::vector<Event> events_;
    std::vector<Choice> choices_;
    bool shuffles_ = true;   // the setup's shuffleDeck, which every refill
                             // of the draw pile goes by
};

// Empty if the setup only names enemies and cards the catalog has, has at
// least one enemy, and starts the Light from 0 to MAX_LIGHT. Otherwise,
// what's wrong
std::string checkSetup(const Catalog& catalog, const FightSetup& setup);

}
