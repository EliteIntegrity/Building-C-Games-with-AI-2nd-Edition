#pragma once
#include <optional>  // std::optional, for what the lamp may hide
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for the enemies and the piles
#include "Card.h"
#include "Enemy.h"

namespace rules
{

// The most Light there can be. The Light runs from 0 to this
constexpr int MAX_LIGHT = 10;

// The least Light that's Bright. Below it, down to 1, is the Dim, and 0 is
// the Dark
constexpr int BRIGHT_LIGHT = 4;

// How much the lamp lets the player see of the enemies' next moves
enum class Visibility
{
    Bright,   // from BRIGHT_LIGHT up: the kind of move and its number
    Dim,      // from 1 to BRIGHT_LIGHT - 1: only the kind of move
    Dark,     // at 0: nothing
};

// What the player can see of an enemy's next move, its intention. What the
// lamp hides isn't here at all
struct Intention
{
    // The kind of move, in the Bright and the Dim. Empty in the Dark, and
    // for an enemy that's dead or never moves
    std::optional<MoveKind> kind;

    // The move's number, only in the Bright: the amount of its first Damage
    // effect, for an Attack, or of its first Guard effect, for a Guard
    // move. A Trick has none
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

    bool operator==(const EnemyView&) const = default;
};

// What the player can see of a fight: all of it but the draw pile's order
// and what the lamp hides. The screen and the bot see a fight only through
// this, and what's printed on a card comes from the catalog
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

    bool operator==(const FightView&) const = default;
};

}
