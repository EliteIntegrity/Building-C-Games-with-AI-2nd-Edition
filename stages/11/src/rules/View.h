#pragma once
#include <optional>  // std::optional, for what the lamp may hide
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for the enemies, the piles and the finds
#include "Card.h"
#include "Effect.h"  // MAX_LIGHT, the most Light there can be
#include "Enemy.h"
#include "Find.h"
#include "Status.h"

namespace rules
{

// The least Light that's Bright. Below it, down to 1, is the Dim, and 0 is
// the Dark
constexpr int BRIGHT_LIGHT = 4;

// How much the lamp lets the player see of the enemies' next moves
enum class Visibility
{
    Bright,   // from BRIGHT_LIGHT up: the kind of move and its number
    Dim,      // from 1 to BRIGHT_LIGHT - 1: only the kind of move, unless
              // the hero has SeeIntentionsInDim
    Dark,     // at 0: nothing
};

// What the player can see of an enemy's next move, its intention. What the
// lamp hides isn't here at all
struct Intention
{
    // The kind of move, in the Bright and the Dim. Empty in the Dark, and
    // for an enemy that's dead or never moves
    std::optional<MoveKind> kind;

    // The move's number, where the lamp shows it in full, counted as things
    // are now. For an Attack, it's what one hit of its first Damage effect
    // whose condition holds now would deal the hero, before Guard, as
    // Fight.h counts a hit: with the enemy's Might and Shaken and the
    // hero's Exposed. For a Guard move, it's the Guard its first Guard
    // effect whose condition holds now would give, with the enemy's
    // Footing. What the move's own effects would change first isn't
    // foreseen. A Trick has none, and nor does a move with no such effect
    // whose condition holds
    std::optional<int> amount;

    bool operator==(const Intention&) const = default;
};

// What the player can see of an enemy. Its name and moves are in the
// catalog, under its id
struct EnemyView
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    Intention intention;
    StatusPoints statuses;

    bool operator==(const EnemyView&) const = default;
};

// What the player can see of a fight: all of it but the draw pile's order
// and what the lamp hides. The screen and the bot see a fight only through
// this, and what's printed on a card or a find comes from the catalog
struct FightView
{
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    int stamina = 0;
    int light = 0;
    Visibility visibility = Visibility::Dark;
    int turn = 0;
    bool over = false;
    bool won = false;
    std::vector<EnemyView> enemies;   // from left to right, the dead too
    std::vector<Card> hand;           // in order
    std::vector<Card> drawPile;       // sorted by number, so its order
                                      // stays secret
    std::vector<Card> discardPile;    // in the order the cards went there
    StatusPoints statuses;            // the hero's
    std::vector<Card> usedUpPile;     // in the order the cards went there
    std::vector<Card> inPlay;         // the Gear in play, in the order it
                                      // was put there
    std::vector<Find> finds;          // the hero's, in order, the broken too

    bool operator==(const FightView&) const = default;
};

}
