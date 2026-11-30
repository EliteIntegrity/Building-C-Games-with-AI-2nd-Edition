// The book's sound functions, made from our moodAt(), as SoundHelpers.h
// says.
#include "SoundHelpers.h"
#include <cstddef>   // std::size_t, for places in the arrays

using namespace sound;

std::array<int, LAYER_COUNT> layerVolumes(int light)
{
    const Mood mood = moodAt(Place::Upper, light);
    std::array<int, LAYER_COUNT> volumes{};
    for (int layer = 0; layer < LAYER_COUNT; ++layer)
    {
        volumes[static_cast<std::size_t>(layer)] =
            playsLayer(mood, static_cast<Layer>(layer)) ? 100 : 0;
    }
    return volumes;
}

int hissVolume(int light)
{
    return moodAt(Place::Upper, light).hiss;
}

int flickerGap(int light)
{
    return moodAt(Place::Upper, light).flickers
               ? (FLICKER_SOONEST_MS + FLICKER_LATEST_MS) / 2
               : 0;
}

std::string_view ambienceOf(Place place)
{
    const Mood mood = moodAt(place, MAX_MOOD_LIGHT);
    return mood.ambience ? cueName(*mood.ambience) : std::string_view();
}

std::array<std::string_view, CUE_COUNT> allCues()
{
    std::array<std::string_view, CUE_COUNT> names{};
    for (std::size_t cue = 0; cue < names.size(); ++cue)
    {
        names[cue] = CUES[cue].name;
    }
    return names;
}
