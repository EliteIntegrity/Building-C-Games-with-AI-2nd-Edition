// The View: what the caver can see of a fight, as far as the lamp
// allows.
#pragma once
#include <optional>  // std::optional, for what the lamp may hide
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for the enemies, the piles, the finds
                     // and an intention's parts
#include "Card.h"
#include "Effect.h"  // MAX_LIGHT, the most Light there can be
#include "Enemy.h"
#include "Find.h"
#include "Part.h"
#include "Status.h"

namespace rules
{

// The least Light that's Bright. Below it, down to 1, is the Dim, and 0 is
// the Dark
constexpr int BRIGHT_LIGHT = 4;

// How much more damage each hit an enemy makes on the hero deals in the
// Dark: the design's fixed number, which a player knows. From Chapter 26
// it's here, rather than in Fight.h, so the bot can count it
constexpr int DARK_EXTRA_DAMAGE = 2;

// The Stamina the hero has at the start of each turn. From Chapter 28 it's
// here, rather than in Fight.h, so the words part can say it, as a player
// knows it
constexpr int STAMINA_PER_TURN = 3;

// From Chapter 27's first balance round, the cold, the owner's rule for long
// fights: from this turn of a fight, as each of the hero's turns starts, the
// hero loses health, which Guard doesn't stop, as Fight.h says. It's here,
// as the Dark's extra damage is, so the screens can tell a player of it
constexpr int COLD_TURN = 30;

// The health the cold takes as this turn of a fight starts: none before
// COLD_TURN, then 1 on it, and 1 more on each turn after
constexpr int coldLoss(int turn)
{
    return turn >= COLD_TURN ? turn - COLD_TURN + 1 : 0;
}

// How much the lamp lets the player see of the enemies' next moves
enum class Visibility
{
    Bright,   // from BRIGHT_LIGHT up: the kind of move and its number
    Dim,      // from 1 to BRIGHT_LIGHT - 1: only the kind of move, unless
              // the hero has SeeIntentionsInDim
    Dark,     // at 0: nothing
};

// What the player can see of the move an enemy has planned, its intention.
// What the lamp hides isn't here at all
struct Intention
{
    // The kind of move, in the Bright and the Dim. Empty in the Dark, and
    // for an enemy that won't move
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

    // From Chapter 12: for an Attack whose number shows, how many times that
    // hit lands, which is the times of the Damage effect the number comes
    // from. So the Tunnel Worm's Lash, which deals 6 twice, shows 6 and 2.
    // Empty where the number doesn't show, and for a Guard move or a Trick.
    // Its default is 1 for an Attack whose number shows, and empty
    // otherwise, so Intention{MoveKind::Attack, 6} is a hit of 6 that lands
    // once, and Intention{MoveKind::Attack, 6, 2} one that lands twice
    std::optional<int> hits = kind == MoveKind::Attack && amount.has_value()
                                  ? std::optional<int>(1)
                                  : std::nullopt;

    // From Chapter 12: whether the enemy will move at all in the enemies'
    // turn, which is whether it has a move planned. It shows whatever the
    // Light, even in the Dark, since the player could tell anyway: an enemy
    // won't move when it's dead, when it arrived after the turn began, or
    // when the catalog shows it has no move to make. Its default is whether
    // the kind shows, since an enemy whose kind of move shows always moves.
    // So Intention{} shows nothing at all, Intention{MoveKind::Attack, 6} an
    // attack that will come, and Intention{.acts = true} a move the Dark
    // hides
    bool acts = kind.has_value();

    // From Chapter 14: the parts of the move's number, where the number
    // shows, as Part.h says, which add up to it. They're the parts that one
    // hit of the Attack on the hero, or one time of the Guard move's Guard,
    // would have as things are now, counted just as a Damaged or a
    // GuardGained event's are, so an Attack's are one hit's, however many
    // times it lands. The number never shows in the Dark, so there's never
    // a Dark part. Empty where the number doesn't show. Its default is one
    // Base part of the number, where there's a number, and none otherwise,
    // so Intention{MoveKind::Attack, 6} is a hit of 6 that's all the move's
    // own, and a Drip Bat's Swoop of 3, with 2 Might, shows 5, with a Base
    // part of 3 and a Status part of 2 for the Might
    std::vector<Part> parts =
        amount.has_value() ? std::vector<Part>{Part{PartKind::Base, *amount}}
                           : std::vector<Part>{};

    // From Chapter 14: the id of the move it has planned, one of its moves
    // in the catalog, which says what the move is called, where the lamp
    // shows the move in full: in the Bright, and in the Dim if the hero has
    // SeeIntentionsInDim, where its number shows, a Trick's too, though it
    // has no number. The name would give the move away, so like the number
    // it's hidden in the Dim otherwise and in the Dark, where it's empty, as
    // it is for an enemy that won't move. Its default is empty, so
    // Intention{MoveKind::Attack, 6} names no move, and the Pale Crawler's
    // Bite in the Bright is Intention{.kind = MoveKind::Attack, .amount = 6,
    // .move = "bite"}
    std::string move;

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

    // From Chapter 31: the numbers of the cards that are the fight's
    // supplies, as the state's, so the hand can mark each one
    std::vector<int> supplies;

    bool operator==(const FightView&) const = default;
};

}
