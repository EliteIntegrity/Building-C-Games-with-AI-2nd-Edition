// The card table's pace, from Chapter 30, normal or fast, which the settings
// keep, as docs/DESIGN.md says. A shared header.
#pragma once

namespace screen
{

// From Chapter 30: how fast the card table plays a choice's events out, as
// the settings keep it. It changes only how long the table takes, never the
// rules, so a fight played at either pace makes the same choices, events
// and record, and replays the same, as docs/DESIGN.md says
enum class Pace
{
    Normal,
    Fast,
};

// From Chapter 30: how long the table takes at the fast pace, as a
// percentage of what it takes at the normal one: every one of its timings
// that's paced, as screen/table/Timings.h has them, so a choice's events
// play out in half the time, beat for beat. Pointed::LONG_PRESS_TIME isn't
// paced, since it's how long a finger waits, not how long the table plays
constexpr int FAST_PACE_PERCENT = 50;

// The percentage of its timings the table takes at this pace: 100 at the
// normal pace, and FAST_PACE_PERCENT at the fast one
constexpr int pacePercent(Pace pace)
{
    return pace == Pace::Fast ? FAST_PACE_PERCENT : 100;
}

}
