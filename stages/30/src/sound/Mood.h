// The mood, from Chapter 20: what plays beneath everything, and how it
// follows the Light.
#pragma once
#include <optional>      // std::optional, for a place with no ambience
#include <string>        // std::string, for a layer's file
#include <string_view>   // std::string_view, for the names of places
#include "Cues.h"

// From Chapter 20: the mood, which is what plays beneath everything else,
// and how it follows the Light. Each place has its own music, in four
// layers that fall away as the Light drops, so the Dark is nearly silent,
// and each zone of the cave its own ambience, under the lamp's hiss, which
// burns quieter as the lamp burns down. The Composer's brief says which
// layers play at each Light, and the Sound Engineer's deliveries say which
// loops play under them; moodAt() puts them together for any place at any
// Light.
//
// The Light is the one the player sees. In a fight, it's the Light the
// card table shows, which falls as it plays out each LightChanged, so the
// music falls with the lamp as it's seen to fall, not when the rules have
// already moved on. Everywhere else, on the map and at every place, it's
// the lamp's level, the run's lamp, usually 6. The title, which is in no
// run, gives the Light it chooses, MAX_MOOD_LIGHT until Chapter 21 lights
// its lamp layer by layer.

namespace sound
{

// The places that have music of their own, each a folder in assets/music
enum class Place
{
    Title,    // the title screen
    Upper,    // the dry upper caves, levels 1 to 4
    Middle,   // the flooded middle, levels 5 to 8
    Deep,     // the deep, levels 9 to 12
    Boss,     // the fight with the Unlit, at the bottom
};

// How many places there are
constexpr int PLACE_COUNT = 5;

// The four layers of each place's music, from the one that plays even in
// the Dark, each a file in the place's folder. The four of a place are the
// same length, start together and loop together
enum class Layer
{
    Base,      // the cave holding its breath, which plays at every Light
    Pulse,     // tension, from 1 Light, the Dim, up
    Harmony,   // warmth and space, from 4 Light, the Bright, up
    Melody,    // the full, lamplit sound, from MELODY_LIGHT up
};

// How many layers each place's music has
constexpr int LAYER_COUNT = 4;

// The most Light there is, as the rules' MAX_LIGHT is. A Light above it
// makes the mood that it makes, and one below 0 the mood that 0 makes
constexpr int MAX_MOOD_LIGHT = 10;

// The least Light at which the melody joins the other three, so the full
// piece is a reward for good Light
constexpr int MELODY_LIGHT = 7;

// How long a layer takes to fade in as it joins, or out as it leaves, as
// the Light changes, and how long one place's music and ambience take to
// give way to another's, in milliseconds
constexpr int FADE_MS = 1000;

// The shortest and the longest wait between one of the lamp's flickers and
// the next, while the mood says it flickers, in milliseconds. Each wait is
// drawn from the Sound's own random numbers, never the fight's, since
// sound never changes a game
constexpr int FLICKER_SOONEST_MS = 2500;
constexpr int FLICKER_LATEST_MS = 6000;

// The place's name, which is its folder in assets/music, such as "upper"
constexpr std::string_view placeName(Place place)
{
    switch (place)
    {
    case Place::Title:
        return "title";
    case Place::Upper:
        return "upper";
    case Place::Middle:
        return "middle";
    case Place::Deep:
        return "deep";
    case Place::Boss:
        return "boss";
    }
    return "";
}

// The layer's name, which is its file's name in its place's folder, without
// ".ogg", such as "base"
constexpr std::string_view layerName(Layer layer)
{
    switch (layer)
    {
    case Layer::Base:
        return "base";
    case Layer::Pulse:
        return "pulse";
    case Layer::Harmony:
        return "harmony";
    case Layer::Melody:
        return "melody";
    }
    return "";
}

// The file of one layer of a place's music, as a path from the game's
// assets folder, as the Composer named it: "music/<place>/<layer>.ogg",
// such as "music/upper/base.ogg"
inline std::string musicFile(Place place, Layer layer)
{
    return "music/" + std::string(placeName(place)) + "/" +
           std::string(layerName(layer)) + ".ogg";
}

// What plays beneath everything else, at a place, at a Light. moodAt()
// makes each one the game plays, and a Mood as it starts, with no layers,
// no ambience and no hiss, plays nothing at all
struct Mood
{
    // Whose music plays
    Place place = Place::Title;

    // How many of its layers play, from the base up, as Layer lists them:
    // 1, the base alone, in the Dark; 2, with the pulse, in the Dim; 3, with
    // the harmony, from the Bright up to MELODY_LIGHT; and all 4 from it.
    // Each layer plays at its own level, as the Composer mixed it, so the
    // base alone is quiet, as the Dark should be, with no level of ours
    int layers = 0;

    // The ambience that loops under the music: the zone's, the deep's for
    // the boss, below it, and none for the title, which is in no zone. It
    // plays at its own level at every Light, since the cave doesn't change
    // as the lamp dims, so in the Dark it's most of what's left
    std::optional<Cue> ambience;

    // How loudly the lamp's hiss loops, as a percentage of its file's own
    // level: 100 from MELODY_LIGHT up; 71, 3 dB down, in the rest of the
    // Bright; 50, 6 dB down, at 2 and 3; 32, 10 dB down, at 1; and 0, which
    // stops it, at 0, as the lamp goes out. The title has no lamp lit, so
    // it's 0 there. Unlike the layers, the hiss changes at once, under the
    // lamp's own cue, LampUp, LampDown or LampOut, which covers the step
    int hiss = 0;

    // Whether the lamp flickers now and then, LampFlicker, as the Sound
    // plays it: in the Dim, from 1 to 3 Light, but not on the title
    bool flickers = false;

    bool operator==(const Mood&) const = default;
};

// Whether the mood plays this layer of its place's music: the first
// mood.layers of them, from the base up
constexpr bool playsLayer(const Mood& mood, Layer layer)
{
    return static_cast<int>(layer) < mood.layers;
}

// The mood at the place, at this Light, as Mood says
Mood moodAt(Place place, int light);

}
