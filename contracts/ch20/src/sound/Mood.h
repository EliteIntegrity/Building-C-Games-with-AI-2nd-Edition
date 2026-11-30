#pragma once
#include <array>         // std::array, for the music's layers
#include <string_view>   // std::string_view, for names of files
#include "Sound.h"

namespace sound
{

// The music's layers, from the one that stays longest to the first to go
// as the Light falls. Each place's music is these four, all of one length,
// so they loop together
enum class Layer
{
    Base,      // the bed under everything, and all that's left in the Dark
    Pulse,     // the rhythm
    Harmony,   // the chords, from where the Bright begins
    Melody,    // the tune, only in good Light
};

// How many layers each place's music has
constexpr int LAYERS = 4;

// Each layer's volume at this Light, from 0 to 100, in the order of Layer.
// In the Dark only the base plays, and quietly, so the Dark is nearly
// silent. In the Dim the pulse joins it, the harmony joins where the
// Bright begins, and the melody only in good Light. No layer is louder at
// less Light than at more, and at the most Light every layer plays in full
std::array<int, LAYERS> layerVolumes(int light);

// The lamp's hiss at this Light, from 0 to 100: none in the Dark, since
// the lamp is out, and some whenever it's lit
int hissVolume(int light);

// How long between the lamp's flickers at this Light, in milliseconds, or
// 0 for none. The lamp flickers only in the Dim, and more often as the
// Light falls
int flickerGap(int light);

// A place's name, which is its music's folder: "title", "upper",
// "middle", "deep" or "boss"
std::string_view placeName(Place place);

// A layer's name, which is its file's name in the place's folder: "base",
// "pulse", "harmony" or "melody"
std::string_view layerName(Layer layer);

// The cue of the ambience under a place's music, from Cues.h: each zone
// has its own, the boss's fight has the deep's, and the title has none,
// which is an empty name
std::string_view ambienceOf(Place place);

}
