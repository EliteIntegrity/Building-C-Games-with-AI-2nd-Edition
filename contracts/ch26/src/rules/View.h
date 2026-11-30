// What the caver can see of a fight and of a run, and nothing more, with
// the fight's fixed numbers, which the caver knows as well. The screens
// and the bot see the game only through these Views, as
// docs/ARCHITECTURE.md says, and the fronts in Fight.h and Run.h make them
#pragma once
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for the piles, enemies and offers
#include "Card.h"
#include "Enemy.h"
#include "Map.h"
#include "Part.h"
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

// What the run is waiting for, which decides the choices it takes
enum class RunPhase
{
    Path,        // a passage to take: path
    Fight,       // the fight's choices, as a fight takes them
    Reward,      // a card to pick from those offered, or none: pick, skip
    Camp,        // rest, mend a card, or trim the lamp: rest, mend, trim
    Trader,      // buy card, buy find, remove, or leave
    Discovery,   // one of the scene's options: pick
    Remove,      // the card to leave behind: remove
    Mend,        // the card to mend: mend
    Over,        // the run is won or lost, and takes nothing more
};

// What the caver can see of a run: everything in RunState, but the map
// shows each place's kind only as far as the lamplight reaches, and
// deeper places as Unknown. The trader's prices and the discovery's
// options are worked out here, so no screen has to
struct RunView
{
    Map map;                     // deeper than sight, every kind is Unknown
    int sight = 0;               // the deepest level whose kinds show
    int place = -1;
    RunPhase phase = RunPhase::Path;
    int health = 0;
    int maxHealth = 0;
    int silver = 0;
    int lamp = 0;
    std::vector<std::string> deck;
    std::vector<std::string> finds;
    std::vector<std::string> cardsOffered;
    std::vector<int> cardPrices;   // at the trader, one for each card
    std::vector<std::string> findsOffered;
    std::vector<int> findPrices;   // at the trader, one for each find
    int removePrice = 0;           // at the trader, until a card is removed
    std::string discovery;
    std::vector<bool> optionsOpen;   // which of the discovery's options the
                                     // caver can choose, with their silver
    bool won = false;
};

}
