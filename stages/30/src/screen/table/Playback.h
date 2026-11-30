// The playing out of what a choice did, one event's beat at a time, at
// the times Timings.h gives.
#pragma once
#include <cstddef>   // std::size_t, for the first new event
#include <vector>    // std::vector, for the events and the beats
#include "Shown.h"
#include "Timings.h"
#include "rules/Card.h"
#include "rules/Event.h"
#include "rules/View.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// One event's beat as the table plays it out: the event, when its beat
// starts, and how long its animation runs, as Timings.h says, and for a
// card that flies, where from and where to, as things stood as its beat
// came, and from Chapter 28, how far it's turned there, as the fanned hand
// turns its cards
struct Beat
{
    rules::Event event;
    Ms start = 0;
    Ms length = 0;
    draw::Box from;
    draw::Box to;
    bool flies = false;    // whether a card flies, from and to those boxes
    int turnFrom = 0;      // from Chapter 28: how far it's turned as it
    int turnTo = 0;        // sets off, and as it lands, in thousandths of
                           // a radian, as cardTurn() says
    int lightBefore = 0;   // for a LightChanged: the Light before it
    int pace = 100;        // from Chapter 30: the percentage of its
                           // timings it plays at, as atPace() takes them,
                           // so its shake, flicker and blow keep to it
};

// The playing out of what a choice did: the fight as it was shown before
// the choice, with each of its events applied as its beat comes, one at a
// time, in order, at the times Timings.h gives, until all of them have
// been and their animations are done
class Playback
{
public:
    // Whether events are being played out
    bool playing() const;

    // Starts playing out the events from this one on, from the fight as
    // shown, at this time. The View is the fight's once they're done. From
    // Chapter 30, at this percentage of the normal pace's timings, as
    // atPace() takes them
    void start(const Shown& from, const std::vector<rules::Event>& events,
               std::size_t first, const rules::FightView& end, Ms now,
               int pace = 100);

    // Applies each event whose beat has come by this time, and stops
    // playing once the last one's animation is done
    void advance(Ms now);

    // Applies every event left at once, and stops playing
    void finish(Ms now);

    // The fight as it's shown now
    const Shown& shown() const;

    // The beats that have come, whose animations may still be running
    const std::vector<Beat>& beats() const;

    // How many beats have come, of all of them
    std::size_t applied() const;

    // From playtest 4: whether a beat still to come takes the card with
    // this number from the hand, as one discarded at the turn's end is, so
    // it can't be picked up while it plays out
    bool leavesHand(int number) const;

private:
    // Applies the next beat's event, at this time, noting what flies
    void applyNext(Ms now);

    Shown shown_;
    rules::FightView end_;
    std::vector<Beat> beats_;
    std::size_t next_ = 0;
    Ms ends_ = 0;
    bool playing_ = false;
};

// Where an enemy on the table is at this time: its box in the row it's in,
// as enemyBoxes() places those on the table now. A box with no width for
// one that isn't on the table
draw::Box enemyBox(const Shown& shown, std::size_t place, Ms now);

// Where the card being played waits for its effects, at this time: over
// the figure of the enemy it was played at, smaller, or for a card that
// needs no target, at PLAY_SPOT, in the middle
draw::Box playedBox(const Shown& shown, Ms now);

}
