#pragma once

#include <random>
#include <vector>

// Every kind of card the caver can own: the starting three, then the ones a
// won fight can offer.
enum class CardKind {
    PickSwing,
    Brace,
    TrimTheWick,
    HeavyHammer,
    RopeLine,
    LampOil,
    BlindSwing
};

// What a kind of card costs and does, as printed on its face.
struct CardRules {
    const char* name;
    const char* text;
    int cost;
    int damage;
    // The damage it deals instead at 0 Light, or 0 if the dark changes
    // nothing.
    int damageInDark;
    int guard;
    int light;
    int draw;
};

// Returns the printed rules for a kind of card.
const CardRules& rulesFor(CardKind kind);

// Whether a kind of card deals damage, and so must be aimed at an enemy.
bool isAttack(CardKind kind);

// The kinds of enemy the caver can meet; The Unlit is the boss at the end
// of a run.
enum class EnemyKind { PaleCrawler, DripBat, Unlit };

// The kinds of move an enemy can make on its turn: Hunker gains Guard,
// Snuff puts the caver's lamp out, and the rest hit the caver.
enum class MoveKind { Bite, Hunker, Swoop, Grasp, Snuff };

// Whether a kind of move hits the caver.
bool isHit(MoveKind kind);

// One enemy move: how hard it hits, or how much Guard it gains.
struct Move {
    MoveKind kind;
    int amount;
};

// What a kind of enemy is like: its name, health and moves, which it makes
// in order and then repeats, and how much harder it hits once angered.
struct EnemyRules {
    const char* name;
    int health;
    std::vector<Move> moves;
    // How much harder it hits once another enemy in the fight has died, or
    // 0 if it doesn't care.
    int angerDamage;
};

// Returns what a kind of enemy is like.
const EnemyRules& rulesFor(EnemyKind kind);

// Health and Guard, for the caver and the enemies alike.
struct Fighter {
    int health;
    int maxHealth;
    int guard;
};

// One enemy in a fight: what it is, its health and Guard, how far through
// its moves it is, and whether it has been angered.
struct Enemy {
    EnemyKind kind;
    Fighter body;
    int moveIndex;
    bool angry;
};

// What one attack did once Guard had soaked up its share, and whether it
// landed in the dark, where enemies hit harder.
struct Hit {
    int soaked = 0;
    int lost = 0;
    bool dark = false;
};

// How much of the enemies' plans the lamp lets the caver see: all of them,
// what kind of move only, or nothing.
enum class Sight { Clear, Dim, Dark };

// Whose turn it is, or how the fight ended.
enum class Phase { PlayerTurn, EnemyTurn, Won, Lost };

// The three piles a card can be in.
enum class Pile { Draw, Hand, Discard };

// A card going from one pile to another, kept so the screen can show it.
struct CardMove {
    int card;
    Pile from;
    Pile to;
    bool played;
};

// The numbers to change when tuning the caver and the lamp; the cards and
// enemies are tuned in the tables at the top of battle.cpp.
struct Tuning {
    // The caver's health at the start of a run; it carries from fight to
    // fight.
    int caverHealth = 50;
    int staminaPerTurn = 3;
    int cardsPerTurn = 5;
    // The lamp's Light when a fight starts.
    int startingLight = 6;
    // The Light the lamp loses at the start of every turn after the first.
    int lightBurn = 1;
    // At this much Light or less, only the kind of each enemy move shows.
    int dimLight = 3;
    // How much harder enemies hit at 0 Light, when none of their plans show.
    int darkDamage = 2;
};

// Running totals for the end of the fight.
struct FightStats {
    int damageDealt = 0;
    int damageTaken = 0;
    int damageSoaked = 0;
    int cardsPlayed = 0;
};

// The rules of one fight between the caver and a group of enemies.
class Battle {
public:
    // Sets up a fight with this deck against these enemies, with the caver
    // at this much health, and starts the caver's first turn.
    Battle(unsigned seed, const std::vector<CardKind>& deck,
           const std::vector<EnemyKind>& enemies, int caverHealth,
           const Tuning& tuning = {});

    // Whether the card at this place in the hand can be played now.
    bool canPlay(int handIndex) const;
    // Plays the card at this place in the hand, aimed at an enemy if it
    // deals damage, and says what it did to that enemy.
    Hit play(int handIndex, int target);
    // Ends the caver's turn, putting the rest of the hand in the discard
    // pile.
    void endTurn();
    // Makes one enemy's move and says what it did to the caver, if it hit.
    Hit enemyMove(int enemy);
    // Starts the caver's next turn: the lamp burns down, Guard goes, Stamina
    // refills and cards come.
    void startTurn();
    // Hands over every card move since the last call, then forgets them.
    std::vector<CardMove> takeMoves();

    // The caver's health and Guard.
    const Fighter& caver() const { return caver_; }
    // The enemies in the fight, the dead ones included.
    const std::vector<Enemy>& enemies() const { return enemies_; }
    // Whether an enemy is still alive.
    bool alive(int enemy) const;
    // What an enemy will do when the caver's turn ends.
    Move nextMove(int enemy) const;
    // How much damage a kind of card would deal if it were played now.
    int damageOf(CardKind kind) const;
    // The Stamina left to spend this turn.
    int stamina() const { return stamina_; }
    // How much Light the caver's lamp gives.
    int light() const { return light_; }
    // How much of the enemies' next moves the lamp lets the caver see.
    Sight sight() const;
    // Which turn of the fight it is, counting from 1.
    int turn() const { return turn_; }
    // Whose turn it is, or how the fight ended.
    Phase phase() const { return phase_; }
    // The cards in the hand, from left to right.
    const std::vector<int>& hand() const { return hand_; }
    // How many cards the deck holds.
    int deckSize() const { return static_cast<int>(deck_.size()); }
    // How many cards are waiting in the draw pile.
    int drawCount() const { return static_cast<int>(drawPile_.size()); }
    // How many cards are in the discard pile.
    int discardCount() const { return static_cast<int>(discard_.size()); }
    // Which kind of card a card number is.
    CardKind kindOf(int card) const { return deck_[card]; }
    // The numbers this fight was set up with.
    const Tuning& tuning() const { return tuning_; }
    // Running totals for the end of the fight.
    const FightStats& stats() const { return stats_; }

private:
    // Draws cards, shuffling the discard pile in when the draw pile is out.
    void draw(int count);
    // Takes damage off a fighter, letting Guard soak it up first.
    static Hit strike(Fighter& target, int damage);
    // Angers the enemies that take it badly when another one dies.
    void angerAllies(int fallen);

    Tuning tuning_;
    std::mt19937 rng_;
    std::vector<CardKind> deck_;
    std::vector<int> drawPile_;
    std::vector<int> hand_;
    std::vector<int> discard_;
    std::vector<CardMove> moves_;
    std::vector<Enemy> enemies_;
    Fighter caver_;
    int stamina_ = 0;
    int light_ = 0;
    int turn_ = 0;
    Phase phase_ = Phase::PlayerTurn;
    FightStats stats_;
};
