// Which layers, ambience and hiss play at each Light, as Mood.h says.
#include "Mood.h"
#include <algorithm>   // std::clamp, for a Light out of range

namespace sound
{

namespace
{

// The least Light that's Bright, as the rules' BRIGHT_LIGHT is, from which
// the harmony plays and the hiss is only 3 dB down. Below it, down to 1, is
// the Dim, where the lamp flickers, and 0 is the Dark. The sound part knows
// nothing of the rules, so it says this for itself
constexpr int BRIGHT = 4;

// The Light from which the hiss is 6 dB down rather than 10
constexpr int HALF_HISS_LIGHT = 2;

// How many layers play at this Light, from 0 to MAX_MOOD_LIGHT
int layersAt(int light)
{
    if (light >= MELODY_LIGHT)
    {
        return LAYER_COUNT;
    }
    if (light >= BRIGHT)
    {
        return 3;
    }
    return light >= 1 ? 2 : 1;
}

// How loudly the lamp hisses at this Light, from 0 to MAX_MOOD_LIGHT, as a
// percentage of its file's own level
int hissAt(int light)
{
    if (light >= MELODY_LIGHT)
    {
        return 100;
    }
    if (light >= BRIGHT)
    {
        return 71;
    }
    if (light >= HALF_HISS_LIGHT)
    {
        return 50;
    }
    return light >= 1 ? 32 : 0;
}

// The ambience of the place's zone, the deep's for the boss below it, and
// none for the title
std::optional<Cue> ambienceOf(Place place)
{
    switch (place)
    {
    case Place::Upper:
        return Cue::AmbienceUpper;
    case Place::Middle:
        return Cue::AmbienceMiddle;
    case Place::Deep:
    case Place::Boss:
        return Cue::AmbienceDeep;
    case Place::Title:
        break;
    }
    return std::nullopt;
}

}

Mood moodAt(Place place, int light)
{
    const int at = std::clamp(light, 0, MAX_MOOD_LIGHT);
    const bool lampLit = place != Place::Title;
    Mood mood;
    mood.place = place;
    mood.layers = layersAt(at);
    mood.ambience = ambienceOf(place);
    mood.hiss = lampLit ? hissAt(at) : 0;
    mood.flickers = lampLit && at >= 1 && at < BRIGHT;
    return mood;
}

}
