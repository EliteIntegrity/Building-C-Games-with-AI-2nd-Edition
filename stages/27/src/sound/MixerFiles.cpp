// The real sound's files, from Chapter 24: each reached through the assets,
// asked for ahead, opened once it's ready, and started as the mood wants,
// as MixerParts.h says.
#include <cstddef>   // std::size_t, for places in the tables
#include <string>    // std::string, for the files' paths
#include <vector>    // std::vector, for what was opened and what won't play
#include "MixerParts.h"
#include "platform/Assets.h"

// From Chapter 24: how the real sound reaches its files through
// platform/Assets.h, as docs/WEB.md says. Each file is an asset at its path
// as SDL3_mixer opens it, the assets folder, a slash, and the file's path
// from it, such as <assets>/music/title/base.ogg. A file is opened once
// it's ready, and only once: one that won't open is missing from then on,
// as it always was on Windows. Every file is opened on the main thread,
// as the assets are asked, and with the mixer unlocked, since decoding a
// cue whole takes a while: no track has a file still waiting, so nothing
// that mixes reads what's opened here until catchUp() gives it to a track

namespace sound::mixing
{

namespace
{

// The path of a file from the assets folder, as the assets name it
std::string pathOf(const Parts& parts, const std::string& file)
{
    return parts.folder + "/" + file;
}

// Opens one file that's ready, decoded whole for a one-shot, or read as it
// plays for a loop, and notes where it is: open, or missing, saying so in
// SDL's log
MIX_Audio* openFile(Parts& parts, const std::string& file, bool whole,
                    FileState& state)
{
    MIX_Audio* audio =
        MIX_LoadAudio(parts.mixer, pathOf(parts, file).c_str(), whole);
    if (audio == nullptr)
    {
        SDL_Log("%s won't play, so it stays silent. %s", file.c_str(),
                SDL_GetError());
    }
    state = audio != nullptr ? FileState::Open : FileState::Missing;
    --parts.waiting;
    return audio;
}

// Asks for every layer of the place's music, once
void askForMusic(Parts& parts, Place place)
{
    bool& asked = parts.asked[at(place)];
    if (asked)
    {
        return;
    }
    asked = true;
    for (const Layer layer : LAYERS)
    {
        platform::wantAsset(pathOf(parts, musicFile(place, layer)));
    }
}

// Whether every layer of the place's music is ready
bool musicReady(const Parts& parts, Place place)
{
    for (const Layer layer : LAYERS)
    {
        if (!platform::assetReady(pathOf(parts, musicFile(place, layer))))
        {
            return false;
        }
    }
    return true;
}

// From Chapter 24: gives a loop's cue, just opened, to its track, and
// starts it if the mood wants it now: an ambience fading in, the hiss, or
// the flicker, after its first wait. A one-shot needs nothing, since play()
// plays whatever is open
void startCue(Parts& parts, Cue cue)
{
    MIX_Audio* audio = parts.cues[static_cast<std::size_t>(cue)];
    MIX_Track* ambience = ambienceTrack(parts, cue);
    if (audio == nullptr)
    {
        return;
    }
    if (ambience != nullptr)
    {
        MIX_SetTrackAudio(ambience, audio);
        if (parts.ambience == cue)
        {
            playLoop(ambience, parts.fadingIn);
        }
    }
    else if (cue == Cue::LampHiss)
    {
        MIX_SetTrackAudio(parts.hiss, audio);
        if (parts.hissLevel > 0)
        {
            playLoop(parts.hiss, parts.forever);
        }
    }
    else if (cue == Cue::LampFlicker && parts.flickering &&
             parts.silence != nullptr && !MIX_TrackPlaying(parts.flicker))
    {
        playFlicker(parts, true);
    }
}

// From Chapter 24: gives a place's layers, just opened together, to their
// tracks, and if the mood plays that place now, starts all four together
// from their start, fading in to the mood's layers, as setMusic() starts a
// new place's music
void startMusic(Parts& parts, Place place)
{
    for (const Layer layer : LAYERS)
    {
        const auto l = static_cast<std::size_t>(layer);
        MIX_Track* track = parts.layers[at(place)][l];
        if (track != nullptr && parts.music[at(place)][l] != nullptr)
        {
            MIX_SetTrackAudio(track, parts.music[at(place)][l]);
        }
    }
    if (parts.playing != place)
    {
        return;
    }
    for (const Layer layer : LAYERS)
    {
        const auto l = static_cast<std::size_t>(layer);
        parts.fades[at(place)][l].level = 0.0F;
        playLoop(parts.layers[at(place)][l], parts.forever);
    }
}

}

void reachFiles(Parts& parts, const std::string& assetsFolder)
{
    parts.folder = assetsFolder;
    parts.waiting = CUE_COUNT + PLACE_COUNT * LAYER_COUNT;
    for (const CueFile& cue : CUES)
    {
        platform::wantAsset(pathOf(parts, std::string(cue.file)));
    }
    askForMusic(parts, Place::Title);
    openReady(parts);
}

void askAhead(Parts& parts, Place named)
{
    askForMusic(parts, named);
    const std::size_t next = at(named) + 1;
    if (next < static_cast<std::size_t>(PLACE_COUNT))
    {
        askForMusic(parts, PLACES[next]);
    }
}

Opened openReady(Parts& parts)
{
    Opened opened;
    if (parts.waiting <= 0)
    {
        return opened;
    }
    for (const CueFile& cue : CUES)
    {
        const auto c = static_cast<std::size_t>(cue.cue);
        FileState& state = parts.cueStates[c];
        const std::string file(cue.file);
        if (state == FileState::Waiting &&
            platform::assetReady(pathOf(parts, file)))
        {
            parts.cues[c] = openFile(parts, file, !cue.loops, state);
            opened.cues.push_back(cue.cue);
        }
    }

    // A place's layers are opened together, so they're all waiting, or
    // none is
    for (const Place place : PLACES)
    {
        auto& states = parts.musicStates[at(place)];
        if (states.front() != FileState::Waiting || !musicReady(parts, place))
        {
            continue;
        }
        for (const Layer layer : LAYERS)
        {
            const auto l = static_cast<std::size_t>(layer);
            parts.music[at(place)][l] =
                openFile(parts, musicFile(place, layer), false, states[l]);
        }
        opened.places.push_back(place);
    }
    return opened;
}

void catchUp(Parts& parts)
{
    if (parts.mixer == nullptr || parts.waiting <= 0)
    {
        return;
    }
    const Opened opened = openReady(parts);
    if (opened.cues.empty() && opened.places.empty())
    {
        return;
    }
    MIX_LockMixer(parts.mixer);
    for (const Cue cue : opened.cues)
    {
        startCue(parts, cue);
    }
    for (const Place place : opened.places)
    {
        startMusic(parts, place);
    }
    MIX_UnlockMixer(parts.mixer);
}

std::vector<std::string> missingFiles(const Parts& parts)
{
    std::vector<std::string> files;
    for (const CueFile& cue : CUES)
    {
        if (parts.cueStates[static_cast<std::size_t>(cue.cue)] ==
            FileState::Missing)
        {
            files.emplace_back(cue.file);
        }
    }
    for (const Place place : PLACES)
    {
        for (const Layer layer : LAYERS)
        {
            if (parts.musicStates[at(place)][static_cast<std::size_t>(
                    layer)] == FileState::Missing)
            {
                files.push_back(musicFile(place, layer));
            }
        }
    }
    return files;
}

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
