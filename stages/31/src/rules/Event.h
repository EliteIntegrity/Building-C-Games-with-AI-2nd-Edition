// The events: what changed in a fight or a run, and by how much, which
// the fronts return for each choice.
#pragma once
#include <string>    // std::string, for the id of what made a number
#include <vector>    // std::vector, for a number's parts
#include "Card.h"
#include "Effect.h"   // Pile, for where an added card went
#include "Part.h"
#include "Status.h"

namespace rules
{

// Who an event is about, when it isn't an enemy. The enemies are numbered
// from 0, from left to right
constexpr int HERO = -1;

// The things that can happen in a fight, and from Chapter 16, in a run.
// Each chapter adds more, at the end, so the earlier ones keep their
// numbers. StaminaChanged, LightChanged, GuardGained, GuardLost,
// DrawPileRefilled, Shuffled, Healed and StatusChanged are never for 0, and
// nor, from Chapter 16, are SilverChanged, HealthChanged, LampChanged and
// CardsOffered
enum class EventKind
{
    FightStarted,
    TurnStarted,      // amount: the turn's number
    TurnEnded,
    Drew,             // card: the card drawn into the hand
    Played,           // card; who: the enemy it was played at, or HERO
    Discarded,        // card: the card put on the discard pile
    DrawPileRefilled, // amount: how many cards came from the discard pile
    Shuffled,         // amount: how many cards the draw pile holds, which
                      // are now in a new order
    StaminaChanged,   // amount: the change, such as -1 or 3
    LightChanged,     // amount: the change, such as -1 or 3. From Chapter
                      // 28, by and id, as below
    GuardGained,      // who; amount: how much. From Chapter 14, its parts,
                      // by and id, as below
    GuardLost,        // who; amount: how much ran out as their turn started
    Damaged,          // who; amount: the health lost; blocked: Guard lost.
                      // A hit, or a Bleed, whose blocked is always 0. From
                      // Chapter 14, its parts, by and id, as below
    Died,             // who: the enemy. The hero has none: that's FightLost
    EnemyMoved,       // who: the enemy; amount: the move's place in its
                      // definition's moves, from 0
    FightWon,
    FightLost,

    // From Chapter 11
    UsedUp,           // card: the card put on the used-up pile, once played
    PutInPlay,        // card: the Gear card put in play, once played
    CardAdded,        // card: the new card; pile: where it went
    Healed,           // who; amount: the health gained
    StatusChanged,    // who; status; amount: the change, such as 3 or -1
    FindWoke,         // amount: the place in the hero's finds, from 0, of
                      // the find whose trigger acts
    FindBroke,        // amount: the place in the hero's finds of the find
                      // that breaks

    // From Chapter 12
    Arrived,          // who: the place the called enemy takes, at the
                      // right-hand end; amount: the health it arrives with,
                      // which is its most. The View says which enemy it is,
                      // under that place

    // From Chapter 14
    HealthSet,        // who: the hero, or the enemy at that place; amount:
                      // the health they now have, as a SetHealth choice, a
                      // dev screen's command, set it

    // From Chapter 16, a run's own. A run's events are these and its
    // fights' events, all in the order they came, as Run.h says. Each is
    // about the hero, so its who is HERO
    RunStarted,       // the run begins, in the Map phase
    Moved,            // amount: the column of the place on the next level
                      // that the hero went down to
    SilverChanged,    // amount: the change, such as 15 or -45
    FindGained,       // id: the find, now the last of the hero's finds
    CardGained,       // id: the card, now the last in the deck
    CardLeftBehind,   // id: the card; amount: the place it had in the deck
    CardMended,       // id: the card's mended form, which it now is;
                      // amount: its place in the deck
    HealthChanged,    // amount: the change in the hero's health outside a
                      // fight, such as 15 or -6
    LampChanged,      // amount: the change in the lamp's level, such as 1
    CardsOffered,     // amount: how many cards are offered, which the View
                      // says
    Discovered,       // id: the discovery the hero has come upon
    RunWon,           // the boss is beaten, and the run is over
    RunLost,          // the hero's health has reached 0, and the run is over

    // From Chapter 31, a run's own too
    CardPacked,       // id: the card, now the last supply in the pack
};

// One thing that happened
struct Event
{
    EventKind kind = EventKind::FightStarted;
    int who = HERO;
    int amount = 0;
    int blocked = 0;                 // for Damaged: how much of the hit Guard
                                     // stopped
    Card card;                       // for Drew, Played, Discarded, UsedUp,
                                     // PutInPlay and CardAdded: which card
    Status status = Status::Might;   // for StatusChanged: which status
    Pile pile = Pile::Hand;          // for CardAdded: where the card went

    // From Chapter 14, for Damaged and GuardGained: the parts of the whole
    // number, as Part.h says. A hit's add up to all it dealt, before Guard
    // took any of it: its blocked and its amount, and whatever more the
    // target's health couldn't take, when it had less left, or when a find
    // kept the hero at 1. A Bleed's add up to its amount, and whatever more
    // its holder's health couldn't take in the same way. A GuardGained's add
    // up to its amount. Empty for every other event
    std::vector<Part> parts;

    // From Chapter 14, for Damaged and GuardGained: who acted, HERO or an
    // enemy's place: the hit's attacker, the Guard's giver, or for a Bleed,
    // its holder, as Fight.h says. From Chapter 28, for LightChanged too:
    // who changed the Light, HERO for a card, a find, a piece of Gear or the
    // lamp burning down, or the place of the enemy whose move or trigger it
    // was. HERO for every other event, as it starts
    int by = HERO;

    // From Chapter 14, for Damaged and GuardGained: the id of the card, the
    // move or the find whose effect it was, as Fight.h says. Empty for an
    // enemy's trigger and for a Bleed, which no card, move or find made, and
    // for every other event but these, from Chapter 16: for FindGained, the
    // find's id; for CardGained, CardLeftBehind and CardMended, the card's;
    // and for Discovered, the discovery's. From Chapter 28, for LightChanged:
    // the card, the move or the find whose effect changed the Light, or the
    // Gear card, for its trigger, as for Damaged; empty for an enemy's own
    // trigger, and for the lamp burning down as the hero's turn starts,
    // whose by is HERO, so a LightChanged by HERO with no id is the lamp's.
    // From Chapter 31, for CardPacked: the card's
    std::string id;
};

}
