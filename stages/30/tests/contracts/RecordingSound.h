// The recording sound, from Chapter 20: a Sound for tests that plays
// nothing, but keeps each request made of it, in order.
#pragma once
#include <cstddef>    // std::size_t, for a request's place
#include <optional>   // std::optional, for the mood before any is set
#include <vector>     // std::vector, for the requests
#include "sound/Cues.h"
#include "sound/Mood.h"
#include "sound/Sound.h"

// From Chapter 20: the recording sound, a Sound for tests that plays
// nothing, but keeps each request made of it, just as it was made, in
// order, so a test can hand a screen one, and check what the screen asked
// to play, with no speakers. It keeps every request, even those a real
// Sound would let pass: a loop's cue, which no Sound plays, and the mood it
// already has, which changes nothing. So a screen that sets its mood every
// frame leaves a request a frame, and mood() says where they've led.

namespace sound
{

// The kinds of request made of a Sound, one for each of its functions
enum class RequestKind
{
    Play,   // play()
    Mood,   // setMood()
};

// One request made of a recording sound, as it was made: its kind, its
// place among the requests, and what it was given. What its kind isn't
// given stays as it starts
struct Request
{
    RequestKind kind = RequestKind::Play;

    // Its place among the requests the sound has kept, in the order they
    // were made, from 0
    std::size_t place = 0;

    // A Play's cue
    Cue cue = Cue::UiClick;

    // A Mood's mood
    Mood mood;

    bool operator==(const Request&) const = default;
};

// A Sound that keeps each request, and plays nothing
class RecordingSound : public Sound
{
public:
    // Keeps the request to play the cue
    void play(Cue cue) override;

    // Keeps the request to make this the mood
    void setMood(const Mood& next) override;

    // Every request kept, in the order they were made
    const std::vector<Request>& requests() const;

    // The requests of this kind, in the order they were made
    std::vector<Request> requestsOf(RequestKind kind) const;

    // The cues it was asked to play, in the order they were asked for, the
    // same cue as often as it was
    std::vector<Cue> played() const;

    // How many times it was asked to play the cue
    int timesPlayed(Cue cue) const;

    // The moods it was asked to set, in the order they were asked for, the
    // same mood as often as it was
    std::vector<Mood> moods() const;

    // The mood it was last asked to set, which a real Sound would be
    // playing now, or none if it hasn't been asked
    std::optional<Mood> mood() const;

    // Forgets every request, so the next one kept is the first, at place 0
    void clear();

private:
    std::vector<Request> requests_;
};

}
