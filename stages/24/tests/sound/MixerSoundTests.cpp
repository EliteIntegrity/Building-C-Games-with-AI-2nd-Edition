// Our own tests of the real sound, from Chapter 20, played into memory with
// no speakers, of what the contract's tests leave to it: the same cue
// played at once plays as often as it's asked, a place's layers join and
// leave as the mood's do, and the lamp flickers now and then, while the
// mood says it does, but never at once; and from Chapter 24, that on
// Windows, where every file is ready, a place's music plays the first time
// the mood names it, with no place before it named
#include <algorithm> // std::max, for the loudest sample
#include <cstdint>   // std::int16_t and std::int64_t, for samples and sums
#include <cstdlib>   // std::abs, for how loud a sample is
#include <vector>    // std::vector, for samples
#include "doctest/doctest.h"
#include "sound/Cues.h"
#include "sound/MixerSound.h"
#include "sound/Mood.h"

using namespace sound;

namespace
{

// The next this many milliseconds of what the sound plays
std::vector<std::int16_t> mixFor(MixerSound& sound, int ms)
{
    return sound.mix(MIX_RATE * ms / 1000);
}

// The loudest sample
int peakOf(const std::vector<std::int16_t>& samples)
{
    int peak = 0;
    for (const std::int16_t sample : samples)
    {
        peak = std::max(peak, std::abs(static_cast<int>(sample)));
    }
    return peak;
}

// How loud the samples are, all together: the sum of how far each is
// from silence
std::int64_t loudnessOf(const std::vector<std::int16_t>& samples)
{
    std::int64_t sum = 0;
    for (const std::int16_t sample : samples)
    {
        sum += std::abs(static_cast<int>(sample));
    }
    return sum;
}

// A mood of the upper caves' music alone, with this many layers
Mood upperMusic(int layers)
{
    Mood mood;
    mood.place = Place::Upper;
    mood.layers = layers;
    return mood;
}

}

TEST_CASE("The same cue played at once plays as often as it's asked")
{
    MixerSound once(ASSETS_DIR, Output::Memory);
    MixerSound thrice(ASSETS_DIR, Output::Memory);
    REQUIRE(once.opened());
    REQUIRE(thrice.opened());
    once.play(Cue::CombatHit);
    for (int time = 0; time < 3; ++time)
    {
        thrice.play(Cue::CombatHit);
    }
    const int single = peakOf(mixFor(once, 300));
    CHECK(single > 0);
    CHECK(peakOf(mixFor(thrice, 300)) > single * 2);
}

TEST_CASE("A place's layers join and leave, fading, as the mood's do")
{
    MixerSound sound(ASSETS_DIR, Output::Memory);
    REQUIRE(sound.opened());

    // The base alone, as in the Dark, and then all four, which join it in
    // step, as the Light comes back
    sound.setMood(upperMusic(1));
    mixFor(sound, FADE_MS + 100);
    const std::int64_t base = loudnessOf(mixFor(sound, 1000));
    CHECK(base > 0);
    sound.setMood(upperMusic(LAYER_COUNT));
    mixFor(sound, FADE_MS + 100);
    const std::int64_t full = loudnessOf(mixFor(sound, 1000));
    CHECK(full > base);

    // and as they leave again, the base plays on alone
    sound.setMood(upperMusic(1));
    mixFor(sound, FADE_MS + 100);
    const std::int64_t alone = loudnessOf(mixFor(sound, 1000));
    CHECK(alone > 0);
    CHECK(alone < full);
}

TEST_CASE("The lamp flickers now and then while the mood says so")
{
    MixerSound sound(ASSETS_DIR, Output::Memory);
    REQUIRE(sound.opened());
    Mood dim;
    dim.place = Place::Upper;
    dim.flickers = true;
    sound.setMood(dim);

    // Not as it starts flickering, but after a wait of its own, and soon
    // enough
    CHECK(peakOf(mixFor(sound, FLICKER_SOONEST_MS - 100)) == 0);
    CHECK(peakOf(mixFor(sound, FLICKER_LATEST_MS - FLICKER_SOONEST_MS +
                                   500)) > 0);

    // It stops at once, as the Light comes back
    dim.flickers = false;
    sound.setMood(dim);
    CHECK(peakOf(mixFor(sound, FLICKER_LATEST_MS + 500)) == 0);
}

TEST_CASE("On Windows a place's music plays the first time the mood names "
          "it, though no place before it was named")
{
    // From Chapter 24, the sound asks for a place's music as the mood names
    // the place before it, and opens it once it's ready. On Windows every
    // file is ready, and opened as the sound is made, so the boss's music,
    // never asked for ahead, as when a run is carried on at the bottom,
    // plays at once, as it did before
    MixerSound sound(ASSETS_DIR, Output::Memory);
    REQUIRE(sound.opened());
    CHECK(sound.missing().empty());
    Mood boss = upperMusic(LAYER_COUNT);
    boss.place = Place::Boss;
    sound.setMood(boss);
    CHECK(loudnessOf(mixFor(sound, FADE_MS / 2)) > 0);
    mixFor(sound, FADE_MS);
    CHECK(loudnessOf(mixFor(sound, 1000)) > 0);
}
