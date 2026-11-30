// Chapter 20's tests of the real sound, the MixerSound, played into memory
// with no speakers: it plays every file the game has, and a cue or a layer
// whose file is missing, or isn't audio, stays silent while everything
// else plays on. Every mood here is made by hand, so these hold the real
// sound to Sound.h, whatever moodAt() makes
#include <cstddef>      // std::size_t, for counts of samples
#include <cstdint>      // std::int16_t, for samples
#include <filesystem>   // std::filesystem, for a folder of some files
#include <fstream>      // std::ofstream, to write a file that isn't audio
#include <optional>     // std::nullopt, for a mood with no ambience
#include <string>       // std::string, for paths
#include <vector>       // std::vector, for samples and files
#include "doctest/doctest.h"
#include "sound/Cues.h"
#include "sound/MixerSound.h"
#include "sound/Mood.h"

using namespace sound;
namespace fs = std::filesystem;

namespace
{

// The game's assets folder, and a folder of the tests' own, in the build
// folder, for assets folders with some of the files missing
const fs::path ASSETS = ASSETS_DIR;
const fs::path WORK = SOUND_WORK_DIR;

// Every place, and every layer, in their orders
constexpr Place PLACES[] = {Place::Title, Place::Upper, Place::Middle,
                            Place::Deep, Place::Boss};
constexpr Layer LAYERS[] = {Layer::Base, Layer::Pulse, Layer::Harmony,
                            Layer::Melody};

// Whether every sample is 0, as nothing playing mixes
bool silent(const std::vector<std::int16_t>& samples)
{
    for (const std::int16_t sample : samples)
    {
        if (sample != 0)
        {
            return false;
        }
    }
    return true;
}

// The next this many milliseconds of what the sound plays
std::vector<std::int16_t> mixFor(MixerSound& sound, int ms)
{
    return sound.mix(MIX_RATE * ms / 1000);
}

// Mixes until nothing is playing, a tenth of a second at a time, for at
// most ten seconds, and says whether it went silent
bool playOut(MixerSound& sound)
{
    for (int tenth = 0; tenth < 100; ++tenth)
    {
        if (silent(mixFor(sound, 100)))
        {
            return true;
        }
    }
    return false;
}

// A mood of the place's music alone, all four layers, made by hand
Mood musicOnly(Place place)
{
    Mood mood;
    mood.place = place;
    mood.layers = LAYER_COUNT;
    return mood;
}

// An empty folder of the tests' own, made afresh, as an assets folder
fs::path freshFolder(const std::string& name)
{
    const fs::path folder = WORK / name;
    fs::remove_all(folder);
    fs::create_directories(folder);
    return folder;
}

// Copies one of the game's files, named from the assets folder, into the
// same place in another assets folder
void copyAsset(const fs::path& folder, const std::string& file)
{
    fs::create_directories((folder / file).parent_path());
    fs::copy_file(ASSETS / file, folder / file,
                  fs::copy_options::overwrite_existing);
}

// Every file a MixerSound loads, in the order missing() lists them: the
// cues', and then the music's
std::vector<std::string> everyFile()
{
    std::vector<std::string> files;
    for (const CueFile& cue : CUES)
    {
        files.emplace_back(cue.file);
    }
    for (const Place place : PLACES)
    {
        for (const Layer layer : LAYERS)
        {
            files.push_back(musicFile(place, layer));
        }
    }
    return files;
}

}

TEST_CASE("The real sound opens with no speakers, and is silent at first")
{
    MixerSound sound(ASSETS.string(), Output::Memory);
    REQUIRE(sound.opened());
    CHECK(sound.missing().empty());

    // It mixes as many frames as it's asked for, two samples each, and
    // with nothing asked of it, plays nothing, not even a mood
    const std::vector<std::int16_t> samples = sound.mix(4800);
    CHECK(samples.size() == 4800 * MIX_CHANNELS);
    CHECK(silent(samples));
    CHECK(sound.mix(0).empty());
    CHECK(sound.mix(1).size() == static_cast<std::size_t>(MIX_CHANNELS));
}

TEST_CASE("Every cue the screens play is heard, and a loop's cue isn't")
{
    MixerSound sound(ASSETS.string(), Output::Memory);
    REQUIRE(sound.opened());
    for (const CueFile& cue : CUES)
    {
        CAPTURE(cue.name);
        sound.play(cue.cue);
        CHECK(silent(mixFor(sound, 200)) == cue.loops);
        CHECK(playOut(sound));
    }
}

TEST_CASE("Each place's music is heard, and fades away with no mood")
{
    MixerSound sound(ASSETS.string(), Output::Memory);
    REQUIRE(sound.opened());
    for (const Place place : PLACES)
    {
        CAPTURE(static_cast<int>(place));
        sound.setMood(musicOnly(place));
        mixFor(sound, FADE_MS / 2);
        CHECK_FALSE(silent(mixFor(sound, FADE_MS)));

        // A mood of nothing fades everything out over FADE_MS
        sound.setMood(Mood{});
        mixFor(sound, FADE_MS + 100);
        CHECK(silent(mixFor(sound, 500)));
    }
}

TEST_CASE("The ambience and the hiss are heard as the mood says")
{
    MixerSound sound(ASSETS.string(), Output::Memory);
    REQUIRE(sound.opened());

    Mood ambience;
    ambience.place = Place::Deep;
    ambience.ambience = Cue::AmbienceDeep;
    sound.setMood(ambience);
    mixFor(sound, FADE_MS + 100);
    CHECK_FALSE(silent(mixFor(sound, 2000)));

    Mood hiss;
    hiss.place = Place::Deep;
    hiss.hiss = 100;
    sound.setMood(hiss);
    mixFor(sound, FADE_MS + 100);
    CHECK_FALSE(silent(mixFor(sound, 500)));

    // The hiss stops at once as it falls to 0, as the lamp goes out
    sound.setMood(Mood{});
    CHECK(silent(mixFor(sound, 500)));
}

TEST_CASE("A missing file stays silent, and everything else plays on")
{
    // An assets folder with only three of the game's files, and in place
    // of combat.hit's, a file that isn't audio
    const fs::path folder = freshFolder("some_missing");
    copyAsset(folder, std::string(cuePath(Cue::UiClick)));
    copyAsset(folder, std::string(cuePath(Cue::LampHiss)));
    copyAsset(folder, musicFile(Place::Upper, Layer::Base));
    const fs::path hit = folder / std::string(cuePath(Cue::CombatHit));
    fs::create_directories(hit.parent_path());
    std::ofstream(hit) << "This isn't a sound.\n";

    MixerSound sound(folder.string(), Output::Memory);
    REQUIRE(sound.opened());

    // It says which files won't play: all but the three, the one that
    // isn't audio among them, in order
    std::vector<std::string> missing;
    for (const std::string& file : everyFile())
    {
        if (file != cuePath(Cue::UiClick) && file != cuePath(Cue::LampHiss) &&
            file != musicFile(Place::Upper, Layer::Base))
        {
            missing.push_back(file);
        }
    }
    CHECK(sound.missing() == missing);

    // A cue whose file is missing, or isn't audio, plays nothing
    sound.play(Cue::CombatHit);
    sound.play(Cue::CombatHurt);
    CHECK(silent(mixFor(sound, 500)));

    // and one whose file is there plays as ever, even after them
    sound.play(Cue::CombatHurt);
    sound.play(Cue::UiClick);
    CHECK_FALSE(silent(mixFor(sound, 100)));
    CHECK(playOut(sound));

    // A mood plays what of it has its files: the upper caves' base, with
    // their ambience missing, and then nothing of the flooded middle's
    Mood upper = musicOnly(Place::Upper);
    upper.ambience = Cue::AmbienceUpper;
    sound.setMood(upper);
    mixFor(sound, FADE_MS / 2);
    CHECK_FALSE(silent(mixFor(sound, FADE_MS)));

    Mood middle = musicOnly(Place::Middle);
    middle.ambience = Cue::AmbienceMiddle;
    sound.setMood(middle);
    mixFor(sound, FADE_MS + 100);
    CHECK(silent(mixFor(sound, 1000)));

    // while the hiss, whose file is there, plays under it
    middle.hiss = 100;
    sound.setMood(middle);
    CHECK_FALSE(silent(mixFor(sound, 500)));
}

TEST_CASE("An assets folder with no files opens, and plays nothing at all")
{
    const fs::path folder = freshFolder("none");
    MixerSound sound(folder.string(), Output::Memory);
    REQUIRE(sound.opened());
    CHECK(sound.missing() == everyFile());

    for (const CueFile& cue : CUES)
    {
        sound.play(cue.cue);
    }
    for (const Place place : PLACES)
    {
        Mood mood = musicOnly(place);
        mood.ambience = Cue::AmbienceUpper;
        mood.hiss = 100;
        mood.flickers = true;
        sound.setMood(mood);
        CHECK(silent(mixFor(sound, 1000)));
    }
}

TEST_CASE("A folder that isn't there is a folder with no files")
{
    MixerSound sound((WORK / "not_there").string(), Output::Memory);
    REQUIRE(sound.opened());
    CHECK(sound.missing() == everyFile());
    sound.play(Cue::UiClick);
    CHECK(silent(mixFor(sound, 200)));
}
