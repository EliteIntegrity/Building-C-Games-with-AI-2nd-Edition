// The pieces of the real sound, from Chapter 20, which hold SDL3_mixer's
// own types, so MixerSound.h keeps them out of sight.
#pragma once
#include <array>      // std::array, for the files and tracks of each kind
#include <cstdint>    // std::int64_t, for lengths in frames
#include <optional>   // std::optional, for the mood and what's playing
#include <random>     // std::minstd_rand, for the waits between flickers
#include <string>     // std::string, for the files that won't play
#include <vector>     // std::vector, for those files and the one-shots
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include "Cues.h"
#include "MixerSound.h"
#include "Mood.h"

// From Chapter 20: the pieces of the real sound, the MixerSound, which its
// header keeps out of sight, since they hold SDL3_mixer's own types. Only
// the sound part includes this.
//
// Everything that plays, plays on a track of SDL3_mixer's: each one-shot
// on one of a pool of tracks, as many at once as are asked for, up to
// MOST_SHOTS; each place's four layers on four tracks of their own, which
// start together and loop together, and stay in step, since a layer that
// joins or leaves only fades, as a LayerFade, and never stops; each
// ambience on a track of its own, so one can fade out as another fades in;
// and the hiss and the flicker on one each. Every change to them is made
// with the mixer locked, and SDL3_mixer mixes with it locked too, so
// nothing here changes while it mixes, even on the audio device's thread

namespace sound::mixing
{

// How many one-shots play at once, at most. One more stops the one that's
// nearest its end
constexpr int MOST_SHOTS = 32;

// How many ambiences there are, each a loop with a track of its own, from
// Cue::AmbienceUpper on
constexpr int AMBIENCE_COUNT = 3;

// How many frames a length of time in milliseconds is, at MIX_RATE
std::int64_t framesOf(int ms);

// How loud a layer of a place's music is, as a part of its own level: it
// moves to its target by step each frame, so it fades in or out over
// FADE_MS, and the layer's track keeps playing all the while, silent at 0,
// so the four layers stay in step
struct LayerFade
{
    float level = 0.0F;
    float target = 0.0F;
};

// Everything a MixerSound keeps
struct Parts
{
    bool started = false;    // whether SDL3_mixer started, for MIX_Quit()
    bool memory = false;     // whether it mixes into memory
    MIX_Mixer* mixer = nullptr;   // none when it didn't open
    std::vector<std::string> missing;

    // The files: every cue's, in the order of Cue, and every layer's, by
    // place and layer, each none when it won't play
    std::array<MIX_Audio*, CUE_COUNT> cues{};
    std::array<std::array<MIX_Audio*, LAYER_COUNT>, PLACE_COUNT> music{};

    // A flicker's length of silence, to wait on before the first flicker
    MIX_Audio* silence = nullptr;

    // The tracks, and how loud each layer is
    std::array<std::array<MIX_Track*, LAYER_COUNT>, PLACE_COUNT> layers{};
    std::array<std::array<LayerFade, LAYER_COUNT>, PLACE_COUNT> fades{};
    std::array<MIX_Track*, AMBIENCE_COUNT> ambiences{};
    MIX_Track* hiss = nullptr;
    MIX_Track* flicker = nullptr;
    std::vector<MIX_Track*> shots;

    // How each loop is played: from its start, again and again, or that
    // fading in over FADE_MS; and a flicker, with the wait after it
    SDL_PropertiesID forever = 0;
    SDL_PropertiesID fadingIn = 0;
    SDL_PropertiesID flickerOnce = 0;

    // What plays now: the mood last set, whose music, which ambience, how
    // loud the hiss is, and whether the lamp flickers
    std::optional<Mood> mood;
    std::optional<Place> playing;
    std::optional<Cue> ambience;
    int hissLevel = 0;
    bool flickering = false;

    // The two volumes, as percentages of each file's own level
    int effects = 0;
    int musicVolume = 0;

    // The Sound's own random numbers, for the waits between flickers
    std::minstd_rand random;
};

// Starts SDL3_mixer, and opens a mixer that plays to the speakers, or into
// memory. Returns whether it did
bool open(Parts& parts);

// Loads every file from the assets folder that will play, and notes those
// that won't, saying so in SDL's log, and makes the tracks
void load(Parts& parts, const std::string& assetsFolder);

// Every file a MixerSound loads, as paths from the assets folder: the
// cues', in the order of Cue, and then the music's, place by place and
// layer by layer
std::vector<std::string> everyFile();

// A track for a one-shot: one that isn't playing, or a new one, or once
// there are MOST_SHOTS, the one nearest its end, stopped
MIX_Track* freeShot(Parts& parts);

// Makes this the mood, with the mixer locked, as Sound.h says
void setMood(Parts& parts, const Mood& mood);

// Plays every track at the two volumes, the hiss at its level of them
void applyVolumes(Parts& parts);

// Stops everything, and closes what it opened
void close(Parts& parts);

}
