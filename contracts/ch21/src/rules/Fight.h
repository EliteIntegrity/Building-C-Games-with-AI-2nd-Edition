#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for the seed and hash
#include <string>    // std::string, for ids and describe()
#include <vector>    // std::vector, for the piles, enemies and events
#include "Card.h"
#include "Catalog.h"
#include "Choice.h"
#include "Event.h"
#include "Part.h"
#include "Record.h"
#include "Rng.h"
#include "Status.h"

namespace rules
{

// The fight's fixed numbers
constexpr int STAMINA_PER_TURN = 3;
constexpr int HAND_SIZE = 5;       // the cards drawn at the start of a turn
constexpr int MAX_LIGHT = 10;
constexpr int BRIGHT_LIGHT = 4;    // this much Light or more is Bright
constexpr int DARK_EXTRA_DAMAGE = 2;   // on each enemy hit, at 0 Light
constexpr int SHAKEN_LESS = 2;    // off each hit by someone Shaken
constexpr int EXPOSED_MORE = 2;   // on each hit on someone Exposed
constexpr int MOST_ENEMIES = 5;   // alive at once; calls past it fail

// How much of the enemies' intentions the player can see
enum class Visibility
{
    Bright,   // everything: Light 4 to 10
    Dim,      // only the kind of each move: Light 1 to 3
    Dark,     // nothing: Light 0
};

// What the hero brings into a fight, and what it's against
struct FightSetup
{
    std::vector<std::string> deck;      // card ids
    std::vector<std::string> enemies;   // enemy ids, from left to right
    std::vector<std::string> finds;     // the hero's finds' ids
    int health = 50;
    int maxHealth = 50;
    int light = 6;
    std::uint32_t seed = 0;
    bool shuffleDeck = true;   // false keeps the deck's order, for tests
};

// An enemy in a fight
struct Enemy
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    int nextMove = 0;   // its place in its pattern
    StatusPoints statuses{};
    std::string planned;   // the id of the move it will make next, or
                           // empty if it won't move: it's dead, or it
                           // arrived after the turn began
};

// Everything about a fight that can change. The screen reads it, and
// describe() writes all of it out
struct FightState
{
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    int stamina = 0;
    int light = 0;
    int turn = 0;
    bool over = false;
    bool won = false;
    std::vector<Card> drawPile;   // the first card is the next one drawn
    std::vector<Card> hand;
    std::vector<Card> discardPile;
    std::vector<Card> usedUpPile;   // cards out of this fight
    std::vector<Card> inPlay;       // Gear, in the order it was played
    std::vector<Enemy> enemies;
    StatusPoints statuses{};
    std::vector<std::string> finds;   // the hero's, in the setup's order
};

// What the player can see of an enemy's next move. In the Dim, amount and
// times are 0, and in the Dark only seen and acts mean anything
struct Intention
{
    Visibility seen = Visibility::Bright;
    MoveKind kind = MoveKind::Attack;
    int amount = 0;   // the damage of each hit, or the Guard it gains,
                      // counting the enemy's own statuses
    int times = 0;
    bool acts = true;   // false if it won't move: it's dead, or it arrived
                        // after the turn began. Shown whatever the Light,
                        // since the player can see both
    std::vector<Part> parts;   // amount's parts, in the Bright
    std::string move;          // the move's id, in the Bright
};

// What the player can see of an enemy
struct EnemyView
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    Intention intention;   // only as much as the Light allows
    StatusPoints statuses{};
};

// Everything the player can see of a fight, and nothing more. The screen
// and the bot see a fight only through this, so neither can learn the draw
// pile's order or what the lamp hides, even by mistake
struct FightView
{
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    int stamina = 0;
    int light = 0;
    int turn = 0;
    bool over = false;
    bool won = false;
    Visibility visibility = Visibility::Bright;
    std::vector<Card> hand;
    std::vector<Card> drawPile;      // sorted by id, then number
    std::vector<Card> discardPile;
    std::vector<Card> usedUpPile;
    std::vector<Card> inPlay;
    std::vector<EnemyView> enemies;
    StatusPoints statuses{};
    std::vector<std::string> finds;
};

// Whether a fight's last choice can be taken back, or why not. When more
// than one reason fits, the first in this list is the one given. Only a
// run gives InARun, since a fight doesn't know it's in one
enum class TakeBack
{
    Yes,
    InARun,            // the fight is part of a run, which allows none
    FightOver,         // the fight has been won or lost
    NothingThisTurn,   // nothing played or set since the turn began
    DrewACard,         // playing it drew a card
    UsedChance,        // playing it used a random number
    RaisedLight,       // playing it left the Light higher than it was
    ShowedMore,        // playing it showed more of what the enemies will do
};

// One fight, from the first hand to a win or a loss
class Fight
{
public:
    // Starts the fight: shuffles the deck, unless the setup says not to,
    // and starts the first turn. The catalog must outlive the fight, and
    // the setup must only name what the catalog has
    Fight(const Catalog& catalog, const FightSetup& setup);

    // A temporary catalog would be gone before the fight is, so the
    // compiler refuses one
    Fight(Catalog&& catalog, const FightSetup& setup) = delete;

    // Whether a choice is allowed now
    bool canApply(const Choice& choice) const;

    // The one door in: makes a choice. Returns false, and changes nothing,
    // if the choice isn't allowed
    bool apply(const Choice& choice);

    // Whether the last choice can be taken back, or why not. Only a card
    // played this turn can be, or a dev command. A card can be only if
    // playing it drew no card, used no random number, left the Light no
    // higher and showed no more of what the enemies will do, since each of
    // those shows the player something new. Ending a turn is final, and so
    // is a won or lost fight
    TakeBack canTakeBack() const;

    // Takes back the last choice, leaving the fight exactly as if it had
    // never been made, and returns true. Returns false, and changes
    // nothing, if canTakeBack() says it can't be
    bool takeBack();

    // Everything that can change. The tests read it; the screen and the
    // bot read view() instead
    const FightState& state() const;

    // Everything the player can see now, and nothing more
    FightView view() const;

    // How much of the enemies' intentions the player can see now
    Visibility visibility() const;

    // What the player can see of an enemy's next move. The screen and the
    // bot both ask this, so neither sees more than the player does
    Intention seenIntention(int enemy) const;

    // Everything that's happened, in order
    const std::vector<Event>& events() const;

    // Every choice that was allowed, in order
    const std::vector<Choice>& choices() const;

    // The seed the fight started with
    std::uint32_t seed() const;

    // A text dump of the whole fight, including how many random numbers
    // each stream has used, for finding where two computers disagree
    std::string describe() const;

    // A 64-bit hash of describe()'s text
    std::uint64_t hash() const;

private:
    // Yours to add to: your implementation may add private members, but
    // the public part above is the contract, and doesn't change
    const Catalog* catalog_ = nullptr;
    std::uint32_t seed_ = 0;
    Rng shuffles_;   // the Shuffles stream
    Rng chances_;    // the Fights stream
    FightState state_;
    std::vector<Event> events_;
    std::vector<Choice> choices_;

    // For each enemy, from left to right, the turn on which it used each of
    // its rules, or 0 for a rule it hasn't used yet
    std::vector<std::vector<int>> ruleTurns_;

    // How many enemies there were as this turn began. They planned this
    // turn's moves, and any after them arrived since, so they wait
    int planners_ = 0;

    // A card played this turn, or a dev command made, kept so it can be
    // taken back: the fight's state and how many events there were before
    // it, and whether it can be taken back, or why not
    struct Played
    {
        FightState before;
        std::vector<Event>::size_type events = 0;
        TakeBack takeBack = TakeBack::Yes;
    };

    // The cards played and dev commands made this turn, in order. Ending
    // the turn forgets them
    std::vector<Played> played_;
};

// Empty if the setup only names cards, enemies and finds the catalog has,
// and has from 1 to MOST_ENEMIES enemies. Otherwise, what's wrong
std::string checkSetup(const Catalog& catalog, const FightSetup& setup);

// Makes each of a record's choices, in order. Returns false if the record
// comes from another version of the rules or a different seed, or if one
// of its choices is refused
bool replay(Fight& fight, const Record& record);

}
