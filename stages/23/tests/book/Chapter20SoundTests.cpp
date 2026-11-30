// Chapter 20's tests of the sound part's promises: the music's layers and
// the lamp following the Light, and names that make files
#include <cctype>        // std::islower and std::isdigit, for names
#include <cstddef>       // std::size_t, for places in the cues' names
#include <ostream>       // std::ostream, so doctest can print the names
#include <set>           // std::set, for names that must differ
#include <string>        // std::string, for names kept in a set
#include <string_view>   // std::string_view, for the names
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "sound/Cues.h"
#include "sound/Mood.h"
#include "sound/Sound.h"
#include "SoundHelpers.h"

using sound::Layer;
using sound::Place;

// Our sound says these in other words, so the book's functions its tests
// ask are made from ours, in SoundHelpers.h, which says how, and are
// called without the book's sound:: before them. Ours names the number of
// layers LAYER_COUNT, for the book's LAYERS, and its cues as the Cue enum,
// whose names are in CUES, for the book's names in sound::cue

namespace
{

// A layer's volume at this Light
int volume(int light, Layer layer)
{
    return layerVolumes(light)[static_cast<std::size_t>(layer)];
}

// Whether a name is lowercase letters, digits and underscores, so it can
// name a file anywhere, and isn't empty
bool fileSafe(std::string_view name)
{
    if (name.empty())
    {
        return false;
    }
    for (const char c : name)
    {
        const unsigned char u = static_cast<unsigned char>(c);
        if (!std::islower(u) && !std::isdigit(u) && c != '_')
        {
            return false;
        }
    }
    return true;
}

// Every place, in order
constexpr Place PLACES[] = {Place::Title, Place::Upper, Place::Middle,
                            Place::Deep, Place::Boss};

// Every layer, in order
constexpr Layer ALL_LAYERS[] = {Layer::Base, Layer::Pulse, Layer::Harmony,
                                Layer::Melody};

}

// A different rule, so this fails once, at its second check: the book's
// base plays more quietly in the Dark than in the Dim, and ours plays every
// layer at its own level, as the Composer mixed it, so the base is as loud
// in the Dark as in the Dim, and the Dark is quiet because it plays alone
TEST_CASE("In the Dark only the base plays, and more quietly than in the Dim"
          * doctest::expected_failures(1))
{
    CHECK(volume(0, Layer::Base) > 0);
    CHECK(volume(0, Layer::Base) < volume(1, Layer::Base));
    CHECK(volume(0, Layer::Pulse) == 0);
    CHECK(volume(0, Layer::Harmony) == 0);
    CHECK(volume(0, Layer::Melody) == 0);
}

TEST_CASE("Layers join as the Light rises, and none is louder with less")
{
    for (int light = 0; light <= rules::MAX_LIGHT; ++light)
    {
        for (const Layer layer : ALL_LAYERS)
        {
            CHECK(volume(light, layer) >= 0);
            CHECK(volume(light, layer) <= 100);
            if (light > 0)
            {
                CHECK(volume(light, layer) >= volume(light - 1, layer));
            }
        }
    }
    for (int light = 1; light < rules::BRIGHT_LIGHT; ++light)
    {
        CHECK(volume(light, Layer::Pulse) > 0);
        CHECK(volume(light, Layer::Harmony) == 0);
        CHECK(volume(light, Layer::Melody) == 0);
    }
    CHECK(volume(rules::BRIGHT_LIGHT, Layer::Harmony) > 0);
    for (const Layer layer : ALL_LAYERS)
    {
        CHECK(volume(rules::MAX_LIGHT, layer) == 100);
    }
}

// A different rule, so this fails twice, at its last check, for 2 and 3
// Light: the book's lamp flickers more often as the Light falls through the
// Dim, and our waits from FLICKER_SOONEST_MS to FLICKER_LATEST_MS between
// flickers at every Light in the Dim
TEST_CASE("The lamp hisses while it's lit, and flickers only in the Dim" *
          doctest::expected_failures(2))
{
    CHECK(hissVolume(0) == 0);
    CHECK(flickerGap(0) == 0);
    for (int light = 1; light <= rules::MAX_LIGHT; ++light)
    {
        CHECK(hissVolume(light) > 0);
        CHECK(hissVolume(light) <= 100);
        if (light < rules::BRIGHT_LIGHT)
        {
            CHECK(flickerGap(light) > 0);
        }
        else
        {
            CHECK(flickerGap(light) == 0);
        }
    }
    for (int light = 2; light < rules::BRIGHT_LIGHT; ++light)
    {
        CHECK(flickerGap(light - 1) < flickerGap(light));
    }
}

TEST_CASE("Every cue is a group and a name that make a file, and all differ")
{
    std::set<std::string> seen;
    for (const std::string_view cue : allCues())
    {
        const std::size_t dot = cue.find('.');
        REQUIRE(dot != std::string_view::npos);
        CHECK(fileSafe(cue.substr(0, dot)));
        CHECK(fileSafe(cue.substr(dot + 1)));
        CHECK(seen.insert(std::string(cue)).second);
    }
    CHECK(seen.size() == allCues().size());
}

TEST_CASE("Each place and layer names its music's file, and each zone its "
          "ambience")
{
    std::set<std::string> places;
    for (const Place place : PLACES)
    {
        CHECK(fileSafe(sound::placeName(place)));
        CHECK(places.insert(std::string(sound::placeName(place))).second);
    }
    std::set<std::string> layers;
    for (const Layer layer : ALL_LAYERS)
    {
        CHECK(fileSafe(sound::layerName(layer)));
        CHECK(layers.insert(std::string(sound::layerName(layer))).second);
    }
    CHECK(sound::LAYER_COUNT == 4);
    CHECK(sound::placeName(Place::Upper) == "upper");
    CHECK(sound::layerName(Layer::Base) == "base");

    CHECK(ambienceOf(Place::Title).empty());
    CHECK(ambienceOf(Place::Upper) ==
          sound::cueName(sound::Cue::AmbienceUpper));
    CHECK(ambienceOf(Place::Middle) ==
          sound::cueName(sound::Cue::AmbienceMiddle));
    CHECK(ambienceOf(Place::Deep) == sound::cueName(sound::Cue::AmbienceDeep));
    CHECK(ambienceOf(Place::Boss) == sound::cueName(sound::Cue::AmbienceDeep));
}
