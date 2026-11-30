#pragma once

#include "battle.h"

#include <random>
#include <vector>

// The caver's way down through the cave: a set number of fights in a mixed
// order with the boss at the end, the deck that grows with each win, and
// the health that carries on from fight to fight.
class Run {
public:
    // Plans a run, starting with the starting deck and full health.
    explicit Run(unsigned seed, const Tuning& tuning = {});

    // Sets up the next fight of the run.
    Battle startFight();
    // Takes note of how a fight ended: the health left, the turns taken,
    // and a win.
    void endFight(const Battle& battle);
    // Picks three different cards for the caver to choose from after a win.
    std::vector<CardKind> offerCards();
    // Adds a card to the deck.
    void addCard(CardKind kind);

    // The cards the caver owns.
    const std::vector<CardKind>& deck() const { return deck_; }
    // The caver's health between fights.
    int health() const { return health_; }
    // Which fight of the run is the latest, counting from 1.
    int fight() const { return fight_; }
    // How many fights the run has, the boss's included.
    int length() const { return static_cast<int>(fights_.size()); }
    // How many fights the caver has won.
    int wins() const { return wins_; }
    // How many turns the finished fights took, all told.
    int turns() const { return turns_; }
    // Whether every fight of the run has been won.
    bool won() const { return wins_ == length(); }
    // The enemies of the latest fight.
    const std::vector<EnemyKind>& enemies() const;
    // The enemies of a fight of the run, counting from 1.
    const std::vector<EnemyKind>& enemiesOf(int fight) const;

private:
    Tuning tuning_;
    std::mt19937 rng_;
    std::vector<std::vector<EnemyKind>> fights_;
    std::vector<CardKind> deck_;
    int health_;
    int fight_ = 0;
    int wins_ = 0;
    int turns_ = 0;
};
