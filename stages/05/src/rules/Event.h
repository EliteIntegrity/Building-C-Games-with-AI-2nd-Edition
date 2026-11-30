#pragma once

namespace rules
{

// Who an event is about, when it isn't an enemy. The enemies are numbered
// from 0, from left to right
constexpr int HERO = -1;

// The things that can happen in a fight. Each chapter adds more
enum class EventKind
{
    FightStarted,
    TurnStarted,      // amount: the turn's number
    TurnEnded,
};

// One thing that happened
struct Event
{
    EventKind kind = EventKind::FightStarted;
    int who = HERO;
    int amount = 0;
};

}
