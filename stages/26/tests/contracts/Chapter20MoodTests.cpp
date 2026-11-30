// Chapter 20's tests of the mood: how each place's music, its ambience and
// the lamp's hiss follow the Light, at every level from the Dark to 10, as
// the Composer's brief and the Sound Engineer's deliveries say
#include <optional>   // std::optional, for the ambience
#include "doctest/doctest.h"
#include "sound/Cues.h"
#include "sound/Mood.h"

using namespace sound;

namespace
{

// Every place, in its order
constexpr Place PLACES[] = {Place::Title, Place::Upper, Place::Middle,
                            Place::Deep, Place::Boss};

// How many layers play at each Light, from 0 to 10: the base alone in the
// Dark, with the pulse in the Dim, the harmony from the Bright, 4, and the
// melody from 7
constexpr int LAYERS_AT[] = {1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4};

// How loudly the lamp hisses at each Light, from 0 to 10, as a percentage
constexpr int HISS_AT[] = {0, 32, 50, 50, 71, 71, 71, 100, 100, 100, 100};

// The ambience of each place, in the order of PLACES
const std::optional<Cue> AMBIENCE_OF[] = {
    std::nullopt, Cue::AmbienceUpper, Cue::AmbienceMiddle, Cue::AmbienceDeep,
    Cue::AmbienceDeep};

}

TEST_CASE("The mood is the place's own, at every Light")
{
    for (const Place place : PLACES)
    {
        for (int light = 0; light <= MAX_MOOD_LIGHT; ++light)
        {
            CAPTURE(static_cast<int>(place));
            CAPTURE(light);
            CHECK(moodAt(place, light).place == place);
        }
    }
}

TEST_CASE("The music's layers fall away as the Light drops")
{
    for (const Place place : PLACES)
    {
        for (int light = 0; light <= MAX_MOOD_LIGHT; ++light)
        {
            CAPTURE(static_cast<int>(place));
            CAPTURE(light);
            const Mood mood = moodAt(place, light);
            CHECK(mood.layers == LAYERS_AT[light]);
            CHECK(playsLayer(mood, Layer::Base));
            CHECK(playsLayer(mood, Layer::Pulse) == (light >= 1));
            CHECK(playsLayer(mood, Layer::Harmony) == (light >= 4));
            CHECK(playsLayer(mood, Layer::Melody) == (light >= 7));
        }
    }
}

TEST_CASE("The melody joins at 7 Light, and not before")
{
    CHECK(MELODY_LIGHT == 7);
    for (const Place place : PLACES)
    {
        CAPTURE(static_cast<int>(place));
        CHECK_FALSE(playsLayer(moodAt(place, 6), Layer::Melody));
        CHECK(playsLayer(moodAt(place, 7), Layer::Melody));
        CHECK(moodAt(place, 7).layers == LAYER_COUNT);
    }

    // Between fights, at the lamp's level, which starts at 6, the melody is
    // a reward still to be earned
    const Mood mapMood = moodAt(Place::Upper, 6);
    CHECK(mapMood.layers == 3);
}

TEST_CASE("Each zone has its own ambience at every Light, the title none")
{
    for (const Place place : PLACES)
    {
        for (int light = 0; light <= MAX_MOOD_LIGHT; ++light)
        {
            CAPTURE(static_cast<int>(place));
            CAPTURE(light);
            CHECK(moodAt(place, light).ambience ==
                  AMBIENCE_OF[static_cast<int>(place)]);
        }
    }
}

TEST_CASE("The lamp hisses quieter as the Light falls, and stops at 0")
{
    for (const Place place : PLACES)
    {
        for (int light = 0; light <= MAX_MOOD_LIGHT; ++light)
        {
            CAPTURE(static_cast<int>(place));
            CAPTURE(light);
            const int hiss = place == Place::Title ? 0 : HISS_AT[light];
            CHECK(moodAt(place, light).hiss == hiss);
        }
    }
}

TEST_CASE("The lamp flickers in the Dim, and only there")
{
    for (const Place place : PLACES)
    {
        for (int light = 0; light <= MAX_MOOD_LIGHT; ++light)
        {
            CAPTURE(static_cast<int>(place));
            CAPTURE(light);
            const bool dim = light >= 1 && light <= 3;
            CHECK(moodAt(place, light).flickers ==
                  (dim && place != Place::Title));
        }
    }
}

TEST_CASE("A long fight walks down through the layers, and never back up")
{
    // From the Light of a run's start, burning down by 1 a turn, the music
    // never gains a layer, nor the hiss grows louder, until the lamp is
    // trimmed
    Mood before = moodAt(Place::Deep, MAX_MOOD_LIGHT);
    for (int light = MAX_MOOD_LIGHT - 1; light >= 0; --light)
    {
        CAPTURE(light);
        const Mood mood = moodAt(Place::Deep, light);
        CHECK(mood.layers <= before.layers);
        CHECK(mood.layers >= before.layers - 1);
        CHECK(mood.hiss <= before.hiss);
        before = mood;
    }
    CHECK(before == Mood{Place::Deep, 1, Cue::AmbienceDeep, 0, false});
}

TEST_CASE("A Light below 0 or above 10 makes the mood of the nearest")
{
    for (const Place place : PLACES)
    {
        CAPTURE(static_cast<int>(place));
        CHECK(moodAt(place, -1) == moodAt(place, 0));
        CHECK(moodAt(place, -20) == moodAt(place, 0));
        CHECK(moodAt(place, 11) == moodAt(place, MAX_MOOD_LIGHT));
        CHECK(moodAt(place, 99) == moodAt(place, MAX_MOOD_LIGHT));
    }
}

TEST_CASE("The moods of the brief's examples, in full")
{
    // The boss's fight as the Unlit smothers the lamp: the base alone,
    // under the deep's ambience, and no hiss
    CHECK(moodAt(Place::Boss, 0) ==
          Mood{Place::Boss, 1, Cue::AmbienceDeep, 0, false});

    // The map in the flooded middle, at the lamp's first level
    CHECK(moodAt(Place::Middle, 6) ==
          Mood{Place::Middle, 3, Cue::AmbienceMiddle, 71, false});

    // A fight in the upper caves gone Dim
    CHECK(moodAt(Place::Upper, 2) ==
          Mood{Place::Upper, 2, Cue::AmbienceUpper, 50, true});

    // The title, which lights its lamp in full until Chapter 21
    CHECK(moodAt(Place::Title, MAX_MOOD_LIGHT) ==
          Mood{Place::Title, 4, std::nullopt, 0, false});
}

TEST_CASE("A mood plays the first of its layers, from the base up")
{
    // playsLayer() is the header's own, so this holds without moodAt()
    Mood mood;
    CHECK_FALSE(playsLayer(mood, Layer::Base));
    mood.layers = 2;
    CHECK(playsLayer(mood, Layer::Base));
    CHECK(playsLayer(mood, Layer::Pulse));
    CHECK_FALSE(playsLayer(mood, Layer::Harmony));
    CHECK_FALSE(playsLayer(mood, Layer::Melody));
    mood.layers = LAYER_COUNT;
    CHECK(playsLayer(mood, Layer::Melody));
}
