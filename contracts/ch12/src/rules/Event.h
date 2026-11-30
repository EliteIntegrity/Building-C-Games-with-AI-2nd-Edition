#pragma once
#include <string>    // std::string, for a card's, move's or find's id
#include "Status.h"

namespace rules
{

// Who an event is about, when it isn't an enemy. The enemies are numbered
// from 0, from left to right
constexpr int HERO = -1;

// The things that can happen in a fight. New kinds go at the end, so the
// old ones keep their numbers and old records still describe the same
enum class EventKind
{
    FightStarted,
    TurnStarted,      // amount: the turn's number
    TurnEnded,
    Shuffled,         // amount: how many cards went into the draw pile
    Drew,             // a card was drawn
    Played,           // a card was played
    Discarded,        // a card went to the discard pile
    StaminaChanged,   // amount: the Stamina now
    LightChanged,     // amount: the Light now
    GuardGained,      // who gained it, and how much
    GuardLost,        // who lost it, at the start of their turn, and how much
    Damaged,          // who was hit, the health lost, and the Guard used
    EnemyMoved,       // who moved, and the move's id
    Died,             // who died
    FightWon,
    FightLost,
    UsedUp,           // a card left the fight
    PutInPlay,        // a Gear card went into play
    CardAdded,        // a new card; amount: 0 into the hand, 1 the discard
    Healed,           // who, and the health actually gained
    StatusChanged,    // who, which status, and amount: its points now
    FindWoke,         // a find's trigger acted; id: the find's id
    FindBroke,        // a find broke, as Lucky Carabiner does; id: its id
    Arrived,          // an enemy was called in; who: its place, id: its id
};

// One thing that happened. For a card, number and id say which one
struct Event
{
    EventKind kind = EventKind::FightStarted;
    int who = HERO;
    int amount = 0;
    int guarded = 0;   // for Damaged: how much the Guard stopped
    int number = 0;
    std::string id;
    Status status = Status::Might;   // for StatusChanged
};

}
