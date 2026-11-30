// The fight as the table shows it: its View, or while a choice plays out,
// the View before it, with each event applied as its beat comes.
#pragma once
#include <cstddef>   // std::size_t, for the places of enemies
#include <optional>  // std::optional, for the card being played
#include <string>    // std::string, for ids and differences
#include <vector>    // std::vector, for the enemies, piles and events
#include "Timings.h"
#include "rules/Card.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Find.h"
#include "rules/Status.h"
#include "rules/View.h"

namespace screen::table
{

// The fight as the table shows it, which is its View, except while the
// table plays out what a choice did: then it's the View as it was before
// the choice, with each event applied to it as its beat comes, so numbers
// change one at a time, in order, until it's the View again

// An enemy as the table shows it
struct ShownEnemy
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    rules::StatusPoints statuses;

    // What the View showed it would do before the choice, until it moves.
    // Only the View says what it plans next, so its new intention shows
    // once the playing out is done
    rules::Intention intention;
    bool moved = false;     // it has moved since, so its intention is spent

    bool arrived = false;   // it arrived since the caver's turn last ended
    Ms arrivedAt = -1;      // when it arrived, while the table plays it out
    Ms diedAt = -1;         // when it died, while the table plays it out
};

// A fight as the table shows it
struct Shown
{
    int health = 0;
    int maxHealth = 0;
    int guard = 0;
    int stamina = 0;
    int light = 0;
    int turn = 0;
    bool over = false;
    bool won = false;
    rules::StatusPoints statuses;
    std::vector<ShownEnemy> enemies;   // by their places, the dead too
    std::vector<rules::Card> hand;
    std::vector<rules::Card> drawPile;      // sorted by number, as the View
    std::vector<rules::Card> discardPile;
    std::vector<rules::Card> usedUpPile;
    std::vector<rules::Card> inPlay;
    std::vector<rules::Find> finds;

    // The card being played, from its Played event until it goes where a
    // played card goes, and the enemy it was played at, or NO_TARGET
    std::optional<rules::Card> played;
    int playedAt = rules::NO_TARGET;

    // From Chapter 30: the percentage of the normal pace's timings its
    // events are played out at, so the dead fall for as long as their
    // Died beat runs
    int pace = 100;
};

// How much the Light lets the player see, as the View says it
rules::Visibility visibilityOf(int light);

// The fight as its View shows it, with the enemies that the events say have
// arrived since the caver's turn last ended marked so
Shown shownOf(const rules::FightView& view,
              const std::vector<rules::Event>& events);

// Applies an event to the fight as it's shown, as its beat comes at this
// time. The View at the end of the playing out says which enemy arrives at
// a place
void apply(Shown& shown, const rules::Event& event,
           const rules::FightView& end, Ms now);

// Whether the enemy is alive, as shown
bool alive(const ShownEnemy& enemy);

// The places of the enemies on the table at this time, in order: the
// living, and the dead while they're still falling, as the Died event's
// timing says, at the pace it's shown at. The dead that fell before the
// playing out began are gone
std::vector<std::size_t> onTable(const Shown& shown, Ms now);

// Where the shown fight's numbers differ from the View's, each as a line,
// such as "health: shown 40, View 38". None when every number matches, as
// it should once the playing out is done. A difference means an event the
// table doesn't play out, or plays out wrong
std::vector<std::string> differences(const Shown& shown,
                                     const rules::FightView& view);

}
