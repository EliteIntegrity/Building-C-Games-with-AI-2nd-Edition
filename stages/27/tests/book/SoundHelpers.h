// The book's sound functions that its Chapter 20 tests ask, made from
// ours, which say the same things in other words.
#pragma once
#include <array>         // std::array, for the layers' volumes and the cues
#include <string_view>   // std::string_view, for the cues' names
#include "sound/Cues.h"
#include "sound/Mood.h"

// From Chapter 20, the book's sound part's functions that its tests ask,
// each made from ours, which says the same things in other words. The
// book's sound gives each layer a volume at each Light, the lamp's hiss a
// volume and its flickers a gap. Ours says, in moodAt(), how many layers
// play, each at its own level, as the Composer mixed it, how loudly the lamp
// hisses, and whether it flickers, with a wait between flickers drawn from
// FLICKER_SOONEST_MS to FLICKER_LATEST_MS at every Light that flickers. The
// book names its cues as strings in sound::cue, and ours as the Cue enum,
// with each one's name in CUES

// Each layer's volume at this Light, from 0 to 100, in the order of Layer,
// as the book's layerVolumes() gives them: 100 for a layer our mood
// plays there, at its own level, and 0 for one it doesn't. The layers are
// the same at every place, so this asks the upper caves'
std::array<int, sound::LAYER_COUNT> layerVolumes(int light);

// The lamp's hiss at this Light, from 0 to 100, as the book's hissVolume()
// gives it: our mood's hiss, in the upper caves, since the title has no
// lamp lit
int hissVolume(int light);

// How long between the lamp's flickers at this Light, in milliseconds, or
// 0 for none, as the book's flickerGap() gives it: 0 where our mood
// doesn't flicker, and where it does, our wait between flickers, halfway
// from FLICKER_SOONEST_MS to FLICKER_LATEST_MS, since it's drawn from them
int flickerGap(int light);

// The name of the ambience under a place's music, as the book's
// ambienceOf() gives it: our mood's ambience's name, or an empty name
// for none, as the title has
std::string_view ambienceOf(sound::Place place);

// Every cue's name, as the book's sound::cue::ALL lists them: our CUES'
// names, in order
std::array<std::string_view, sound::CUE_COUNT> allCues();
