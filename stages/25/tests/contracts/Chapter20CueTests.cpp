// Chapter 20's tests of the cues and their files: every cue is named as its
// file is, every cue and every layer of every place's music has its file in
// the assets folder, in the format the deliveries gave it, and nothing is
// there that no cue or layer names
#include <cstddef>       // std::size_t, for places in CUES
#include <cstdint>       // std::int64_t, for lengths in frames
#include <filesystem>    // std::filesystem, to look in the assets folder
#include <set>           // std::set, for names and files seen
#include <string>        // std::string, for names and paths
#include <string_view>   // std::string_view, for names and paths
#include "doctest/doctest.h"
#include "SoundFiles.h"
#include "sound/Cues.h"
#include "sound/Mood.h"

using namespace sound;
namespace fs = std::filesystem;

namespace
{

// The game's assets folder, which holds sounds/ and music/
const fs::path ASSETS = ASSETS_DIR;

// The path of a file named from the assets folder, as CUES names them
std::string assetPath(std::string_view file)
{
    return (ASSETS / fs::path(std::string(file))).string();
}

// The files under one folder of the assets folder, each as a path from
// the assets folder, with forward slashes, as CUES names them. From Chapter
// 25, each is taken from the assets folder as text, which Node does as
// Windows does, as docs/SAME.md says
std::set<std::string> filesUnder(const std::string& folder)
{
    std::set<std::string> files;
    for (const auto& entry : fs::recursive_directory_iterator(ASSETS / folder))
    {
        if (entry.is_regular_file())
        {
            files.insert(
                entry.path().lexically_relative(ASSETS).generic_string());
        }
    }
    return files;
}

// Every place, and every layer, in their orders
constexpr Place PLACES[] = {Place::Title, Place::Upper, Place::Middle,
                            Place::Deep, Place::Boss};
constexpr Layer LAYERS[] = {Layer::Base, Layer::Pulse, Layer::Harmony,
                            Layer::Melody};

}

TEST_CASE("CUES has every cue once, in the order of Cue")
{
    REQUIRE(CUES.size() == static_cast<std::size_t>(CUE_COUNT));
    std::set<std::string_view> names;
    std::set<std::string_view> files;
    for (std::size_t n = 0; n < CUES.size(); ++n)
    {
        CAPTURE(n);
        CHECK(CUES[n].cue == static_cast<Cue>(n));
        CHECK(&cueFile(static_cast<Cue>(n)) == &CUES[n]);
        names.insert(CUES[n].name);
        files.insert(CUES[n].file);
    }
    CHECK(names.size() == CUES.size());
    CHECK(files.size() == CUES.size());

    // The last cue is the last in the table
    CHECK(static_cast<int>(Cue::AmbienceDeep) == CUE_COUNT - 1);
}

TEST_CASE("Every cue is named as its file is")
{
    for (const CueFile& cue : CUES)
    {
        CAPTURE(cue.name);

        // A name is a folder and a name, with a point between, and its file
        // is that folder's file of that name, the first of its kind
        const std::size_t point = cue.name.find('.');
        REQUIRE(point != std::string_view::npos);
        const std::string folder(cue.name.substr(0, point));
        const std::string name(cue.name.substr(point + 1));
        const std::string kind = cue.loops ? ".ogg" : ".wav";
        CHECK(cue.file == "sounds/" + folder + "/" + name + "_01" + kind);
        CHECK(cueName(cue.cue) == cue.name);
        CHECK(cuePath(cue.cue) == cue.file);
        CHECK(loops(cue.cue) == cue.loops);
    }
    CHECK(cueName(Cue::UiClick) == "ui.click");
    CHECK(cuePath(Cue::CombatHitHeavy) == "sounds/combat/hit_heavy_01.wav");
    CHECK(cuePath(Cue::LampHiss) == "sounds/lamp/hiss_01.ogg");
    CHECK(cuePath(Cue::AmbienceMiddle) == "sounds/ambience/middle_01.ogg");
}

TEST_CASE("The loops are the lamp's hiss and the three ambiences")
{
    std::set<Cue> found;
    for (const CueFile& cue : CUES)
    {
        if (cue.loops)
        {
            found.insert(cue.cue);
        }
    }
    CHECK(found == std::set<Cue>{Cue::LampHiss, Cue::AmbienceUpper,
                                 Cue::AmbienceMiddle, Cue::AmbienceDeep});
}

TEST_CASE("Every cue has its file, and every file in sounds/ is a cue's")
{
    std::set<std::string> named;
    for (const CueFile& cue : CUES)
    {
        CAPTURE(cue.file);
        const fs::path path = assetPath(cue.file);
        CHECK(fs::is_regular_file(path));
        CHECK((fs::is_regular_file(path) && fs::file_size(path) > 0));
        named.insert(std::string(cue.file));
    }
    CHECK(filesUnder("sounds") == named);
}

TEST_CASE("Every layer of every place's music has its file, and only those")
{
    CHECK(musicFile(Place::Upper, Layer::Base) == "music/upper/base.ogg");
    CHECK(musicFile(Place::Boss, Layer::Melody) == "music/boss/melody.ogg");

    std::set<std::string> named;
    for (const Place place : PLACES)
    {
        for (const Layer layer : LAYERS)
        {
            const std::string file = musicFile(place, layer);
            CAPTURE(file);
            CHECK(fs::is_regular_file(assetPath(file)));
            named.insert(file);
        }
    }
    CHECK(named.size() == static_cast<std::size_t>(PLACE_COUNT * LAYER_COUNT));
    CHECK(filesUnder("music") == named);
}

TEST_CASE("Every one-shot is a 48 kHz mono WAV file of 16-bit samples")
{
    for (const CueFile& cue : CUES)
    {
        if (cue.loops)
        {
            continue;
        }
        CAPTURE(cue.file);
        const SoundFormat format = readSoundFormat(assetPath(cue.file));
        CHECK(format.format == "wav");
        CHECK(format.channels == 1);
        CHECK(format.rate == 48000);
        CHECK(format.bits == 16);
        CHECK(format.frames > 0);
    }
}

TEST_CASE("Every loop is 48 kHz Ogg Vorbis, as long as it was delivered")
{
    // The lengths in frames that the Sound Engineer built, and the game's
    // own SDL3_mixer read: the hiss mono, and the ambiences stereo
    struct Loop
    {
        Cue cue;
        int channels;
        std::int64_t frames;
    };
    const Loop loopsDelivered[] = {
        {Cue::LampHiss, 1, 1536000},
        {Cue::AmbienceUpper, 2, 3456000},
        {Cue::AmbienceMiddle, 2, 2928000},
        {Cue::AmbienceDeep, 2, 3552000},
    };
    for (const Loop& loop : loopsDelivered)
    {
        CAPTURE(cueName(loop.cue));
        const std::string file = assetPath(cuePath(loop.cue));
        const SoundFormat format = readSoundFormat(file);
        CHECK(format.format == "ogg");
        CHECK(format.channels == loop.channels);
        CHECK(format.rate == 48000);
        CHECK(format.frames == loop.frames);
    }
}

TEST_CASE("A place's four layers are stereo Ogg Vorbis of the same length")
{
    // Each place's loop, as the Composer made it: the title 76.8 seconds,
    // the middle 67.2, and the rest 64, at 48 kHz, so its layers loop in
    // step
    const std::int64_t lengths[] = {3686400, 3072000, 3225600, 3072000,
                                    3072000};
    for (const Place place : PLACES)
    {
        for (const Layer layer : LAYERS)
        {
            const std::string file = musicFile(place, layer);
            CAPTURE(file);
            const SoundFormat format = readSoundFormat(assetPath(file));
            CHECK(format.format == "ogg");
            CHECK(format.channels == 2);
            CHECK(format.rate == 48000);
            CHECK(format.frames == lengths[static_cast<int>(place)]);
        }
    }
}
