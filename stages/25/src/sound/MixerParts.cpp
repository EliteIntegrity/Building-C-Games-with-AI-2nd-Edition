// The pieces of the real sound, as MixerParts.h says: its tracks, its
// fades and the lamp's flicker, whose files, from Chapter 24,
// MixerFiles.cpp reaches through the assets.
#include "MixerParts.h"
#include <algorithm>   // std::min, std::max and std::fill, for the fades
#include <cstddef>     // std::size_t, for places in the tables
#include <cstdint>     // std::int16_t, for the flicker's silence

namespace sound::mixing
{

namespace
{

// The format the mixer mixes in: the delivered files' 48 kHz, in stereo,
// as whole numbers of 16 bits, as mix() gives them
SDL_AudioSpec mixFormat()
{
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_S16;
    spec.channels = MIX_CHANNELS;
    spec.freq = MIX_RATE;
    return spec;
}

// A volume, as a percentage, as the gain SDL3_mixer takes
float gainOf(int percent)
{
    return static_cast<float>(percent) / 100.0F;
}

// Applies a layer's fade, its LayerFade, to the samples SDL3_mixer is
// about to mix of it, moving its level a step towards its target each
// frame, so a layer that joins fades in over FADE_MS, and one that leaves
// fades out, while its track plays on, in step with the others
void SDLCALL fadeLayer(void* userdata, MIX_Track*, const SDL_AudioSpec* spec,
                       float* pcm, int samples)
{
    LayerFade& fade = *static_cast<LayerFade*>(userdata);
    if (fade.level == fade.target && fade.level >= 1.0F)
    {
        return;
    }
    if (fade.level == fade.target)
    {
        std::fill(pcm, pcm + samples, 0.0F);
        return;
    }
    const float step = 1.0F / static_cast<float>(framesOf(FADE_MS));
    const int channels = std::max(spec->channels, 1);
    for (int frame = 0; frame < samples / channels; ++frame)
    {
        fade.level = fade.level < fade.target
                         ? std::min(fade.target, fade.level + step)
                         : std::max(fade.target, fade.level - step);
        for (int channel = 0; channel < channels; ++channel)
        {
            pcm[frame * channels + channel] *= fade.level;
        }
    }
}

// What SDL3_mixer calls as the flicker's track stops, at the end of its
// wait, or as it's stopped: it plays the next flicker, while the lamp
// flickers
void SDLCALL flickered(void* userdata, MIX_Track*)
{
    Parts& parts = *static_cast<Parts*>(userdata);
    if (parts.flickering)
    {
        playFlicker(parts, false);
    }
}

// A new track with this audio, if it has any, or none if it can't be made
MIX_Track* trackOf(Parts& parts, MIX_Audio* audio)
{
    MIX_Track* track = MIX_CreateTrack(parts.mixer);
    if (track != nullptr && audio != nullptr)
    {
        MIX_SetTrackAudio(track, audio);
    }
    return track;
}

// Makes the tracks for everything that plays, and how the loops play
void makeTracks(Parts& parts)
{
    for (const Place place : PLACES)
    {
        for (const Layer layer : LAYERS)
        {
            const auto l = static_cast<std::size_t>(layer);
            MIX_Track* track = trackOf(parts, parts.music[at(place)][l]);
            parts.layers[at(place)][l] = track;
            MIX_SetTrackRawCallback(track, fadeLayer,
                                    &parts.fades[at(place)][l]);
        }
    }
    for (int place = 0; place < AMBIENCE_COUNT; ++place)
    {
        const int cue = static_cast<int>(Cue::AmbienceUpper) + place;
        parts.ambiences[static_cast<std::size_t>(place)] =
            trackOf(parts, parts.cues[static_cast<std::size_t>(cue)]);
    }
    parts.hiss = trackOf(parts, parts.cues[static_cast<std::size_t>(
                                    Cue::LampHiss)]);
    parts.flicker = trackOf(parts, nullptr);
    MIX_SetTrackStoppedCallback(parts.flicker, flickered, &parts);

    parts.forever = SDL_CreateProperties();
    SDL_SetNumberProperty(parts.forever, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
    parts.fadingIn = SDL_CreateProperties();
    SDL_SetNumberProperty(parts.fadingIn, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
    SDL_SetNumberProperty(parts.fadingIn, MIX_PROP_PLAY_FADE_IN_FRAMES_NUMBER,
                          framesOf(FADE_MS));
    parts.flickerOnce = SDL_CreateProperties();
    applyVolumes(parts);
}

// Plays the mood's music: a new place's from its start, fading in, as the
// old place's fades out, or the same place's with its layers fading in or
// out to the mood's
void setMusic(Parts& parts, const Mood& mood)
{
    const std::optional<Place> wanted =
        mood.layers > 0 ? std::optional<Place>(mood.place) : std::nullopt;
    if (wanted != parts.playing && parts.playing.has_value())
    {
        for (MIX_Track* track : parts.layers[at(*parts.playing)])
        {
            MIX_StopTrack(track, framesOf(FADE_MS));
        }
    }
    if (!wanted.has_value())
    {
        parts.playing.reset();
        return;
    }
    const bool starting = wanted != parts.playing;
    for (const Layer layer : LAYERS)
    {
        const auto l = static_cast<std::size_t>(layer);
        LayerFade& fade = parts.fades[at(*wanted)][l];
        fade.target = playsLayer(mood, layer) ? 1.0F : 0.0F;
        if (starting)
        {
            fade.level = 0.0F;
            playLoop(parts.layers[at(*wanted)][l], parts.forever);
        }
    }
    parts.playing = wanted;
}

// Plays the mood's ambience, the old one giving way to the new over FADE_MS
void setAmbience(Parts& parts, const Mood& mood)
{
    if (mood.ambience == parts.ambience)
    {
        return;
    }
    if (parts.ambience.has_value())
    {
        MIX_Track* old = ambienceTrack(parts, *parts.ambience);
        if (old != nullptr)
        {
            MIX_StopTrack(old, framesOf(FADE_MS));
        }
    }
    if (mood.ambience.has_value())
    {
        playLoop(ambienceTrack(parts, *mood.ambience), parts.fadingIn);
    }
    parts.ambience = mood.ambience;
}

// Steps the hiss to the mood's level at once, starting it, or stopping it
// at 0, and starts or stops the flicker at once
void setLamp(Parts& parts, const Mood& mood)
{
    const int hiss = std::max(mood.hiss, 0);
    if (hiss != parts.hissLevel)
    {
        parts.hissLevel = hiss;
        applyVolumes(parts);
        if (hiss == 0)
        {
            MIX_StopTrack(parts.hiss, 0);
        }
        else if (!MIX_TrackPlaying(parts.hiss))
        {
            playLoop(parts.hiss, parts.forever);
        }
    }
    if (mood.flickers != parts.flickering)
    {
        parts.flickering = mood.flickers;
        if (!parts.flickering)
        {
            MIX_StopTrack(parts.flicker, 0);
        }
        else if (parts.cues[static_cast<std::size_t>(Cue::LampFlicker)] !=
                     nullptr &&
                 parts.silence != nullptr)
        {
            playFlicker(parts, true);
        }
    }
}

}

MIX_Track* ambienceTrack(Parts& parts, Cue cue)
{
    const int place =
        static_cast<int>(cue) - static_cast<int>(Cue::AmbienceUpper);
    if (place < 0 || place >= AMBIENCE_COUNT)
    {
        return nullptr;
    }
    return parts.ambiences[static_cast<std::size_t>(place)];
}

void playFlicker(Parts& parts, bool first)
{
    std::uniform_int_distribution<int> waits(FLICKER_SOONEST_MS,
                                             FLICKER_LATEST_MS);
    const std::int64_t wait = framesOf(waits(parts.random));
    MIX_Audio* audio = first ? parts.silence : parts.cues[static_cast<
                                                   std::size_t>(
                                                   Cue::LampFlicker)];
    MIX_SetTrackAudio(parts.flicker, audio);
    SDL_SetNumberProperty(parts.flickerOnce, MIX_PROP_PLAY_MAX_FRAME_NUMBER,
                          first ? wait : -1);
    SDL_SetNumberProperty(parts.flickerOnce,
                          MIX_PROP_PLAY_APPEND_SILENCE_FRAMES_NUMBER,
                          first ? 0 : wait);
    MIX_PlayTrack(parts.flicker, parts.flickerOnce);
}

void playLoop(MIX_Track* track, SDL_PropertiesID options)
{
    if (track != nullptr && MIX_GetTrackAudio(track) != nullptr)
    {
        MIX_PlayTrack(track, options);
    }
}

std::int64_t framesOf(int ms)
{
    return static_cast<std::int64_t>(MIX_RATE) * ms / 1000;
}

bool open(Parts& parts)
{
    if (!MIX_Init())
    {
        SDL_Log("Couldn't start SDL3_mixer, so the game is silent: %s",
                SDL_GetError());
        return false;
    }
    parts.started = true;
    const SDL_AudioSpec spec = mixFormat();
    parts.mixer = parts.memory
                      ? MIX_CreateMixer(&spec)
                      : MIX_CreateMixerDevice(
                            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (parts.mixer == nullptr)
    {
        SDL_Log("Couldn't open the sound, so the game is silent: %s",
                SDL_GetError());
        return false;
    }
    parts.random.seed(static_cast<unsigned>(SDL_GetPerformanceCounter()));
    return true;
}

void load(Parts& parts, const std::string& assetsFolder)
{
    // From Chapter 24, through the assets, which on Windows opens every
    // file, the cues' in the order of Cue, and then the music's, as before
    reachFiles(parts, assetsFolder);

    // The longest wait before the first flicker, in silence, mono
    const std::vector<std::int16_t> quiet(
        static_cast<std::size_t>(framesOf(FLICKER_LATEST_MS)), 0);
    SDL_AudioSpec mono = mixFormat();
    mono.channels = 1;
    parts.silence =
        MIX_LoadRawAudio(parts.mixer, quiet.data(),
                         quiet.size() * sizeof(std::int16_t), &mono);
    makeTracks(parts);
}

MIX_Track* freeShot(Parts& parts)
{
    MIX_Track* nearest = nullptr;
    for (MIX_Track* track : parts.shots)
    {
        if (!MIX_TrackPlaying(track))
        {
            return track;
        }
        if (nearest == nullptr ||
            MIX_GetTrackRemaining(track) < MIX_GetTrackRemaining(nearest))
        {
            nearest = track;
        }
    }
    if (parts.shots.size() < static_cast<std::size_t>(MOST_SHOTS))
    {
        MIX_Track* track = MIX_CreateTrack(parts.mixer);
        if (track != nullptr)
        {
            parts.shots.push_back(track);
        }
        return track;
    }
    MIX_StopTrack(nearest, 0);
    return nearest;
}

void setMood(Parts& parts, const Mood& mood)
{
    setMusic(parts, mood);
    setAmbience(parts, mood);
    setLamp(parts, mood);
    parts.mood = mood;
}

void applyVolumes(Parts& parts)
{
    const float effects = gainOf(parts.effects);
    for (const auto& place : parts.layers)
    {
        for (MIX_Track* track : place)
        {
            MIX_SetTrackGain(track, gainOf(parts.musicVolume));
        }
    }
    for (MIX_Track* track : parts.ambiences)
    {
        MIX_SetTrackGain(track, effects);
    }
    for (MIX_Track* track : parts.shots)
    {
        MIX_SetTrackGain(track, effects);
    }
    MIX_SetTrackGain(parts.flicker, effects);
    MIX_SetTrackGain(parts.hiss, effects * gainOf(parts.hissLevel));
}

void close(Parts& parts)
{
    // Destroying the mixer stops every track, so the flicker mustn't start
    // again as it stops. From Chapter 22's review, the flag changes under
    // the mixer's lock, as the mood's changes do, since the flicker's
    // stopped callback reads it on the audio device's thread, and the
    // callback goes before the mixer does, so nothing calls it as it goes
    if (parts.mixer != nullptr)
    {
        MIX_LockMixer(parts.mixer);
        parts.flickering = false;
        if (parts.flicker != nullptr)
        {
            MIX_SetTrackStoppedCallback(parts.flicker, nullptr, nullptr);
        }
        MIX_UnlockMixer(parts.mixer);
    }
    parts.flickering = false;
    MIX_DestroyMixer(parts.mixer);
    for (MIX_Audio* audio : parts.cues)
    {
        MIX_DestroyAudio(audio);
    }
    for (const auto& place : parts.music)
    {
        for (MIX_Audio* audio : place)
        {
            MIX_DestroyAudio(audio);
        }
    }
    MIX_DestroyAudio(parts.silence);
    for (SDL_PropertiesID options :
         {parts.forever, parts.fadingIn, parts.flickerOnce})
    {
        if (options != 0)
        {
            SDL_DestroyProperties(options);
        }
    }
    if (parts.started)
    {
        MIX_Quit();
    }
}

}
