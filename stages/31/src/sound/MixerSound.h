// The real sound, from Chapter 20, which plays the game's sounds and
// music through SDL3_mixer.
#pragma once
#include <cstdint>   // std::int16_t, for the samples it mixes
#include <memory>    // std::unique_ptr, for what SDL3_mixer keeps
#include <string>    // std::string, for the assets folder and its files
#include <vector>    // std::vector, for missing files and mixed samples
#include "Sound.h"

// From Chapter 20: the game's real sound, which plays the files in the
// assets folder through SDL3_mixer, every cue as CUES names its file, and
// every layer of every place's music as musicFile() names it. The game
// hands it to the screens as their Sound.
//
// It holds nothing from SDL here, so the tests can include it, and play it
// with no speakers: made with Output::Memory, it opens no audio device, and
// mixes only when mix() asks, into memory, so a test can read back what it
// played, and check that a cue whose file is missing stays silent.

namespace sound
{

// How many frames a second a MixerSound mixes, and how many channels each
// frame has: the delivered files' 48 kHz, in stereo
constexpr int MIX_RATE = 48000;
constexpr int MIX_CHANNELS = 2;

// Where a MixerSound's sound goes
enum class Output
{
    Speakers,   // to the computer's audio device, as the game plays
    Memory,     // nowhere until mix() asks for it, for a test
};

// The real sound. Everything a Sound plays, it plays, as Sound.h says, at
// EFFECTS_VOLUME and MUSIC_VOLUME, until setVolumes() changes them. A file
// it can't find, or can't open as
// audio, it leaves out, and says so in SDL's log as it's made, and that
// cue, or that layer, stays silent, while everything else plays on, as if
// it weren't there. It never stops the game
class MixerSound : public Sound
{
public:
    // Opens SDL's audio and SDL3_mixer, for this output, and loads the
    // files in the assets folder, the folder that holds sounds/ and music/,
    // or as many as it can. A place's music may be read from its files as
    // it plays, rather than all at once. From Chapter 24, it reaches every
    // file through platform/Assets.h, as docs/WEB.md says: it asks for
    // every cue's file as it's made, and for a place's music ahead, and
    // opens each once it's ready, silent until then. On Windows every file
    // is ready, so every file is opened as it's made, as before, and
    // missing() can say at once which won't play
    MixerSound(const std::string& assetsFolder, Output output);

    // Stops everything, and closes what it opened
    ~MixerSound() override;

    // A MixerSound owns what SDL3_mixer made for it, so it can't be copied
    MixerSound(const MixerSound&) = delete;
    MixerSound& operator=(const MixerSound&) = delete;

    // Whether it opened SDL's audio, for Speakers, and SDL3_mixer. One that
    // didn't plays nothing, and has loaded nothing
    bool opened() const;

    // The files it couldn't find, or couldn't open as audio, of those it
    // has tried to open, which on Windows is every file, as it was made, as
    // paths from the assets folder: the cues' first, in the order of Cue,
    // and then the music's, place by place and layer by layer, in the
    // orders of Place and Layer. A file not yet ready, in a browser, isn't
    // among them until it's ready and fails to open. Empty when every file
    // it tried will play, and every file when it didn't open
    std::vector<std::string> missing() const;

    // As Sound.h says
    void play(Cue cue) override;
    void setMood(const Mood& mood) override;

    // Plays everything at these volumes from now on, what's playing now
    // among it, as percentages of each file's own level, each kept from 0 to
    // 100: every cue, the loops among them, at effects, and the music at
    // music, as the title sets them until Chapter 29's settings screen does
    void setVolumes(int effects, int music);

    // For Output::Memory: mixes the next frames of everything playing, as
    // the audio device would ask for them, and gives their samples, each
    // frame's channels in turn, left then right, MIX_CHANNELS of them for
    // each of the frames. Each call goes on from where the last one ended,
    // and the time that passes is these frames', so a fade takes FADE_MS
    // of frames. When nothing is playing, every sample is 0. For
    // Output::Speakers, or one that didn't open, it mixes nothing, and
    // gives no samples
    std::vector<std::int16_t> mix(int frames);

private:
    // What SDL3_mixer made for it, and what it plays
    struct Mixer;
    std::unique_ptr<Mixer> mixer_;
};

}
