// Every timing of the card table, in one place, so they can be judged and
// tuned together.
#pragma once
#include <cstdint>   // std::int64_t, for times in milliseconds
#include "rules/Event.h"
#include "screen/Device.h"

namespace screen::table
{

// Every timing of the card table, in one place, so they can be judged and
// tuned together. The table plays out what the fight's events say, one
// event at a time, in order: each event's beat starts its animation, and
// the next event's beat starts a gap after it, so animations may overlap.
// All of them are in milliseconds

// A time, or a length of time, in milliseconds
using Ms = std::int64_t;

// How long everything takes, as a percentage of the times written here:
// 100 plays them as written, 50 twice as fast, and 200 at half speed. It's
// the one number that slows or speeds the whole table at once
constexpr int PACE_PERCENT = 100;

// A time written here, at the pace
constexpr Ms paced(Ms written)
{
    return written * PACE_PERCENT / 100;
}

// How long a press must be held still, on something that can be
// explained, before it explains it, as pointing at it does. A press held
// that long isn't a click. From Chapter 23, it's the contract's, the one
// long press every screen shares, Pointed::LONG_PRESS_TIME, so it isn't
// paced: it's how long a finger waits, not how long the table plays
constexpr Ms LONG_PRESS = Pointed::LONG_PRESS_TIME;

// How long a hit shakes what it lands on, from the start of its beat
constexpr Ms SHAKE = paced(260);

// How long each flicker of the lamp lasts as the Light changes: it flickers
// between the old Light and the new until its beat's animation is done
constexpr Ms FLICKER = paced(70);

// How long the banner that says how a fight ended takes to come in, after
// which it stays
constexpr Ms END_BANNER = paced(700);

// From Chapter 21: how long a blow takes to cross the table, from the one
// who strikes it to what it strikes, landing as its hit's beat starts. It
// crosses in the time before that beat, as the card flies or the enemy
// moves, so it changes no beat's time
constexpr Ms BLOW = paced(260);

// From playtest 4: how long the mark a blow leaves where it lands stays,
// from its hit's beat, fading: a pick's sparks, a hammer's ring of dust or
// a bite's closed jaws. It's drawn within its beat's animation, so it
// changes no beat's time either
constexpr Ms IMPACT = paced(240);

// From Chapter 20: how late an event's beat may come and still play its
// cue, as when the table wasn't drawn for a while, under the fight's log. A
// beat that comes later than this plays out silently, so the table never
// plays a burst of cues at once
constexpr Ms LATE_CUE = 250;

// How an event is played out: how long until the next event's beat
// starts, and how long its own animation runs
struct EventTiming
{
    Ms gap = 0;
    Ms length = 0;
};

// How each kind of event is played out, at the pace
constexpr EventTiming timingOf(rules::EventKind kind)
{
    using K = rules::EventKind;
    EventTiming written;
    switch (kind)
    {
    // The turn's banner shows in the middle, and fades
    case K::TurnStarted: written = {450, 900}; break;
    case K::TurnEnded: written = {150, 0}; break;

    // Cards fly: from the draw pile to the hand, from the hand to where
    // it's played, and on to the pile it goes to
    case K::Drew: written = {90, 260}; break;
    case K::Played: written = {220, 220}; break;
    case K::Discarded: written = {60, 260}; break;
    case K::UsedUp: written = {120, 300}; break;
    case K::PutInPlay: written = {160, 300}; break;
    case K::CardAdded: written = {160, 300}; break;
    case K::DrawPileRefilled: written = {300, 400}; break;
    case K::Shuffled: written = {200, 300}; break;

    // Numbers change, and the change floats up from where it happened
    case K::StaminaChanged: written = {0, 600}; break;
    case K::GuardGained: written = {250, 700}; break;
    case K::GuardLost: written = {120, 600}; break;
    case K::Damaged: written = {380, 700}; break;
    case K::Healed: written = {250, 700}; break;
    case K::StatusChanged: written = {160, 700}; break;
    case K::HealthSet: written = {200, 700}; break;

    // The lamp flickers to its new Light
    case K::LightChanged: written = {350, 450}; break;

    // Enemies lunge as they move, arrive from above, and fall
    case K::EnemyMoved: written = {380, 320}; break;
    case K::Arrived: written = {420, 450}; break;
    case K::Died: written = {450, 500}; break;

    // A find glows as it wakes, and says so as it breaks
    case K::FindWoke: written = {260, 500}; break;
    case K::FindBroke: written = {300, 700}; break;

    // The fight's end shows its banner, which stays
    case K::FightWon: written = {0, 700}; break;
    case K::FightLost: written = {0, 700}; break;
    case K::FightStarted: written = {0, 0}; break;

    // From Chapter 25, a run's events, named so that every kind is, as
    // docs/SAME.md says: no fight has one, so none is played out
    case K::RunStarted:
    case K::Moved:
    case K::SilverChanged:
    case K::FindGained:
    case K::CardGained:
    case K::CardLeftBehind:
    case K::CardMended:
    case K::HealthChanged:
    case K::LampChanged:
    case K::CardsOffered:
    case K::Discovered:
    case K::RunWon:
    case K::RunLost:
    case K::CardPacked:
        break;
    }
    return {paced(written.gap), paced(written.length)};
}

// From Chapter 30: a time of the table's that's paced, as written here, at
// this percentage of it, as screen::pacePercent() gives the pace the
// settings keep: 100 at the normal pace, and FAST_PACE_PERCENT, half, at
// the fast one. LONG_PRESS and LATE_CUE aren't paced, so they're never
// taken at it
constexpr Ms atPace(Ms time, int percent)
{
    return time * percent / 100;
}

// From Chapter 30: how an event is played out at this percentage of the
// normal pace, as atPace() says, so a choice's events play out beat for
// beat, each beat's gap and animation taking that share of its time
constexpr EventTiming timingOf(rules::EventKind kind, int percent)
{
    const EventTiming normal = timingOf(kind);
    return {atPace(normal.gap, percent), atPace(normal.length, percent)};
}

}
