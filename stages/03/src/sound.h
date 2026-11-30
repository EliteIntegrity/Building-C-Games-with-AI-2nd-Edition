#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <cstddef>
#include <vector>

// The sound effects the game can play.
enum class Sfx {
    Select,
    Draw,
    Shuffle,
    Pick,
    Brace,
    Wick,
    Bite,
    Hunker,
    Swoop,
    Screech,
    Deny,
    Drip,
    Sputter,
    Snuff,
    Win,
    Lose,
    Button,
    Count
};

// Makes every sound effect from sine waves and noise when the game starts,
// then mixes whatever is playing out through the default speakers.
class Sound {
public:
    // Builds the sounds and opens the speakers; stays silent if it can't.
    Sound();
    // Closes the speakers.
    ~Sound();
    // A Sound owns the speakers, so it can't be copied.
    Sound(const Sound&) = delete;
    // A Sound owns the speakers, so it can't be copied.
    Sound& operator=(const Sound&) = delete;

    // Starts a sound over anything already playing; pitch 2 is an octave up.
    void play(Sfx sfx, float volume = 1.0f, float pitch = 1.0f);
    // Turns all sound off, or back on.
    void toggleMute();
    // Whether sound is turned off.
    bool muted() const { return muted_; }

private:
    // A sound that is playing: which clip, how far in, and how loud.
    struct Voice {
        const std::vector<float>* clip;
        double position;
        double step;
        float volume;
    };

    // Mixes every playing voice into the speakers' stream when SDL asks.
    static void SDLCALL feed(void* self, SDL_AudioStream* stream, int needed,
                             int total);

    std::array<std::vector<float>, static_cast<size_t>(Sfx::Count)> clips_;
    std::vector<Voice> voices_;
    std::vector<float> mix_;
    SDL_AudioStream* stream_ = nullptr;
    bool started_ = false;
    bool muted_ = false;
};
