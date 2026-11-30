// How the real sound plays cues and sets the mood through SDL3_mixer, and
// mixes into memory, as MixerSound.h says, from Chapter 24 opening its
// files as they become ready.
#include "MixerSound.h"
#include <algorithm>   // std::clamp and std::fill, for volumes and samples
#include <cstddef>     // std::size_t, for a cue's place
#include "MixerParts.h"

namespace sound
{

// What SDL3_mixer made for a MixerSound, and what it plays, as
// MixerParts.h says
struct MixerSound::Mixer : mixing::Parts
{
};

namespace
{

// The least and the most a volume can be, as a percentage of each file's
// own level
constexpr int LEAST_VOLUME = 0;
constexpr int MOST_VOLUME = 100;

// Keeps the mixer locked while it's in scope, so nothing changes as it
// mixes
class Locked
{
public:
    // Locks this mixer, if there is one
    explicit Locked(MIX_Mixer* mixer) : mixer_(mixer)
    {
        MIX_LockMixer(mixer_);
    }

    // Unlocks it
    ~Locked()
    {
        MIX_UnlockMixer(mixer_);
    }

    // A lock isn't copied, so it's unlocked once
    Locked(const Locked&) = delete;
    Locked& operator=(const Locked&) = delete;

private:
    MIX_Mixer* mixer_;
};

}

MixerSound::MixerSound(const std::string& assetsFolder, Output output)
    : mixer_(std::make_unique<Mixer>())
{
    Mixer& parts = *mixer_;
    parts.memory = output == Output::Memory;
    parts.effects = EFFECTS_VOLUME;
    parts.musicVolume = MUSIC_VOLUME;
    if (mixing::open(parts))
    {
        mixing::load(parts, assetsFolder);
    }
}

MixerSound::~MixerSound()
{
    mixing::close(*mixer_);
}

bool MixerSound::opened() const
{
    return mixer_->mixer != nullptr;
}

std::vector<std::string> MixerSound::missing() const
{
    if (mixer_->mixer == nullptr)
    {
        return mixing::everyFile();
    }
    return mixing::missingFiles(*mixer_);
}

void MixerSound::play(Cue cue)
{
    Mixer& parts = *mixer_;
    if (parts.mixer == nullptr)
    {
        return;
    }

    // From Chapter 24, whatever has become ready is opened first, so a cue
    // plays as soon as its file has come
    mixing::catchUp(parts);
    MIX_Audio* audio = parts.cues[static_cast<std::size_t>(cue)];
    if (loops(cue) || audio == nullptr)
    {
        return;
    }
    const Locked locked(parts.mixer);
    MIX_Track* track = mixing::freeShot(parts);
    if (track != nullptr && MIX_SetTrackAudio(track, audio))
    {
        MIX_SetTrackGain(track, static_cast<float>(parts.effects) / 100.0F);
        MIX_PlayTrack(track, 0);
    }
}

void MixerSound::setMood(const Mood& mood)
{
    Mixer& parts = *mixer_;
    if (parts.mixer == nullptr)
    {
        return;
    }

    // From Chapter 24, the music of the place the mood names, and of the
    // place after it, is asked for, and whatever has become ready is
    // opened and started, before the mood it already has changes nothing
    mixing::askAhead(parts, mood.place);
    mixing::catchUp(parts);
    if (parts.mood == mood)
    {
        return;
    }
    const Locked locked(parts.mixer);
    mixing::setMood(parts, mood);
}

void MixerSound::setVolumes(int effects, int music)
{
    Mixer& parts = *mixer_;
    if (parts.mixer == nullptr)
    {
        return;
    }
    const Locked locked(parts.mixer);
    parts.effects = std::clamp(effects, LEAST_VOLUME, MOST_VOLUME);
    parts.musicVolume = std::clamp(music, LEAST_VOLUME, MOST_VOLUME);
    mixing::applyVolumes(parts);
}

std::vector<std::int16_t> MixerSound::mix(int frames)
{
    const Mixer& parts = *mixer_;
    if (parts.mixer == nullptr || !parts.memory || frames <= 0)
    {
        return {};
    }
    std::vector<std::int16_t> samples(
        static_cast<std::size_t>(frames) * MIX_CHANNELS, 0);
    const int bytes = static_cast<int>(samples.size() * sizeof(std::int16_t));
    if (MIX_Generate(parts.mixer, samples.data(), bytes) < 0)
    {
        std::fill(samples.begin(), samples.end(), std::int16_t{0});
    }
    return samples;
}

}
