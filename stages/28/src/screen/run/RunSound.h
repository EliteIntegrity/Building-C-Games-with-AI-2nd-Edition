// What the run's screens play, from Chapter 20: the mood of the hero's
// place beneath them, and the cue of each of the run's own events.
#pragma once
#include <cstddef>   // std::size_t, for how many events it has heard
#include <vector>    // std::vector, for the run's events
#include "rules/Catalog.h"
#include "rules/Run.h"
#include "screen/Audible.h"
#include "sound/Mood.h"

namespace screen::run
{

// From Chapter 20: what the run's screens play. Beneath them all, the mood
// of the place the hero is at, at the lamp's level, and in a fight, at the
// Light the card table shows; and as each choice is made, the cue of each
// of the run's own events it brought

// The place whose music plays where the hero is: the upper caves from
// above the cave down to their last level, the flooded middle, the deep,
// and the boss's, at the bottom
sound::Place placeOf(const rules::RunView& view);

// The mood where the hero is, at this Light: the lamp's level away from a
// fight, or the Light the card table shows in one
sound::Mood runMood(const rules::RunView& view, int light);

// From Chapter 22's review: whether the run's events, up to this many of
// them, leave a fight under way, begun with FightStarted and not yet ended
// with FightWon or FightLost, so the next event is that fight's
bool inFight(const std::vector<rules::Event>& events, std::size_t count);

// Plays the cue of each of the run's own events, as eventCue() gives it,
// through the Sound it's handed, as Audible says, once each, in order. A
// fight's events are the card table's to play, so it passes over them, as
// inFight() tells them, whatever their kinds. The
// game says when it hears: as each choice is made on the run's screens, and
// as each screen shows, so the run's own events that a fight's end brought,
// such as the silver it won, play as the screen that shows them does
class RunCues : public Audible
{
public:
    // Hears the run as it is, so that only what comes after plays, as a run
    // starts or is carried on
    void catchUp(const rules::Run& run);

    // Plays the cue of each of the run's own events since it last heard,
    // with the cards and finds of this catalog
    void hear(const rules::Run& run, const rules::Catalog& catalog);

private:
    std::size_t heard_ = 0;   // how many of the run's events it has heard
};

}
