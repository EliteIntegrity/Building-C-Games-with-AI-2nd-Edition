// Chapter 20's tests of the recording sound, which a test hands a screen as
// its Sound: it plays nothing, and keeps each request made of it, just as
// it was made, in order, so a test can check what a screen asked to play,
// with no speakers
#include <cstddef>   // std::size_t, for places among the requests
#include <vector>    // std::vector, for requests and cues
#include "doctest/doctest.h"
#include "RecordingSound.h"
#include "sound/Cues.h"
#include "sound/Mood.h"
#include "sound/Sound.h"

using namespace sound;

namespace
{

// What a screen might do as it shows an attack land: it knows only a
// Sound, as a screen does, and asks it to play
void showAttack(Sound& sound)
{
    sound.play(Cue::CardsPlayAttack);
    sound.play(Cue::CombatHit);
}

// A mood, made by hand, so these tests hold without moodAt()
Mood handMood(Place place, int layers)
{
    Mood mood;
    mood.place = place;
    mood.layers = layers;
    mood.ambience = Cue::AmbienceUpper;
    mood.hiss = 71;
    return mood;
}

}

TEST_CASE("The recording sound keeps each request, in order")
{
    RecordingSound sound;
    CHECK(sound.requests().empty());

    const Mood map = handMood(Place::Upper, 3);
    sound.setMood(map);
    sound.play(Cue::RunStep);
    sound.play(Cue::UiClick);
    showAttack(sound);

    const std::vector<Request>& requests = sound.requests();
    REQUIRE(requests.size() == 5);
    for (std::size_t n = 0; n < requests.size(); ++n)
    {
        CHECK(requests[n].place == n);
    }
    CHECK(requests[0].kind == RequestKind::Mood);
    CHECK(requests[0].mood == map);
    CHECK(requests[1].kind == RequestKind::Play);
    CHECK(requests[1].cue == Cue::RunStep);
    CHECK(requests[2].cue == Cue::UiClick);
    CHECK(requests[3].cue == Cue::CardsPlayAttack);
    CHECK(requests[4].cue == Cue::CombatHit);

    // A Play's mood, and a Mood's cue, stay as they start
    CHECK(requests[1].mood == Mood{});
    CHECK(requests[0].cue == Cue::UiClick);

    CHECK(sound.played() ==
          std::vector<Cue>{Cue::RunStep, Cue::UiClick, Cue::CardsPlayAttack,
                           Cue::CombatHit});
    CHECK(sound.moods() == std::vector<Mood>{map});
}

TEST_CASE("It keeps the same cue as often as it's asked, as five draws")
{
    RecordingSound sound;
    for (int n = 0; n < 5; ++n)
    {
        sound.play(Cue::CardsDraw);
    }
    CHECK(sound.requests().size() == 5);
    CHECK(sound.timesPlayed(Cue::CardsDraw) == 5);
    CHECK(sound.timesPlayed(Cue::CardsShuffle) == 0);
    CHECK(sound.played() == std::vector<Cue>(5, Cue::CardsDraw));
}

TEST_CASE("It keeps even what a real Sound lets pass")
{
    RecordingSound sound;

    // A loop's cue, which no Sound plays, since a loop is the mood's
    sound.play(Cue::LampHiss);

    // and the mood it already has, set again, as a screen may every frame
    const Mood fight = handMood(Place::Upper, 4);
    sound.setMood(fight);
    sound.setMood(fight);
    sound.setMood(fight);

    CHECK(sound.played() == std::vector<Cue>{Cue::LampHiss});
    CHECK(sound.moods() == std::vector<Mood>(3, fight));
    CHECK(sound.requestsOf(RequestKind::Mood).size() == 3);
    CHECK(sound.requestsOf(RequestKind::Play).size() == 1);
    CHECK(sound.requestsOf(RequestKind::Mood)[0].place == 1);
}

TEST_CASE("Its mood is the last one set, and none before the first")
{
    RecordingSound sound;
    CHECK_FALSE(sound.mood().has_value());

    sound.play(Cue::CombatTurn);
    CHECK_FALSE(sound.mood().has_value());

    const Mood bright = handMood(Place::Upper, 3);
    const Mood dim = handMood(Place::Upper, 2);
    sound.setMood(bright);
    sound.setMood(dim);
    sound.play(Cue::LampDown);
    REQUIRE(sound.mood().has_value());
    CHECK(*sound.mood() == dim);
    CHECK(sound.moods() == std::vector<Mood>{bright, dim});
}

TEST_CASE("Cleared, it forgets every request, and counts from 0 again")
{
    RecordingSound sound;
    sound.setMood(handMood(Place::Deep, 1));
    sound.play(Cue::LampOut);
    sound.clear();
    CHECK(sound.requests().empty());
    CHECK_FALSE(sound.mood().has_value());

    sound.play(Cue::LampUp);
    REQUIRE(sound.requests().size() == 1);
    CHECK(sound.requests()[0].place == 0);
    CHECK(sound.requests()[0].cue == Cue::LampUp);
}

TEST_CASE("A screen hands its requests to any Sound, the recording one too")
{
    // The screen sees only a Sound, so what it asks is kept just as it
    // asked it
    RecordingSound recording;
    Sound& sound = recording;
    showAttack(sound);
    sound.setMood(handMood(Place::Middle, 2));
    REQUIRE(recording.requests().size() == 3);
    CHECK(recording.played() ==
          std::vector<Cue>{Cue::CardsPlayAttack, Cue::CombatHit});
    CHECK(recording.mood()->place == Place::Middle);
}
