// The mixing desk: every voice playing, in the order they started, the
// bed under them, the cave's echo, the master's loudness and its limiter,
// and the fade when the sound is turned off or on.
#pragma once

#include <cstdint>
#include <vector>

#include "sound/bed.h"
#include "sound/recipes.h"
#include "sound/synth.h"

namespace synth {

// The most sounds that play at once, as the design has it.
inline constexpr int32_t kMostSounds = 48;

// The most voices that play at once, so that the mixing stays quick
// enough for Debug and AddressSanitizer builds. The prototype had 48.
inline constexpr int32_t kMostVoices = 64;

// The most samples made in one go.
inline constexpr int32_t kChunk = 512;

// How loud the limiter lets the mix be: a little under full, so that the
// mix never clips, however busy it gets.
inline constexpr float kCeiling = 0.89f;

// Where a sound is started, how loud, and how long after now.
struct Placing {
    float pan = 0.0f;    // -1 for the far left, up to 1 for the far right
    float volume = 1.0f; // 1 for the recipe's own loudness
    int32_t wait = 0;    // samples to wait before it starts
};

// Mixes every voice playing, with the bed, the echo and the limiter.
class Desk {
public:
    // Makes a desk, on, with nothing playing and the bed silent.
    Desk();

    // Starts a recipe's voices as one sound, placed and scaled. If 48
    // sounds or 64 voices are playing already, the oldest are cut short
    // to make room.
    void start(const Recipe& recipe, const Placing& placing);

    // Makes the next frames, left and right taking turns.
    void render(float* out, int32_t frames);

    // Turns the sound off or on, fading out or in over kFadeFrames. Once
    // it's faded out, everything playing and every echo is cleared, and
    // until it's turned on again it makes only silence and nothing moves
    // on.
    void setOn(bool on) { on_ = on; }

    // Says whether the sound is on.
    bool on() const { return on_; }

    // Returns how many samples have been made, but for those of silence
    // once it was faded out, which is the soundscape's clock.
    int64_t now() const { return now_; }

    // Returns how many sounds are playing, not counting those cut short.
    int32_t sounds() const;

    // Returns how many sounds it has started since it was made.
    int64_t started() const { return nextSound_ - 1; }

    // Returns how many voices are playing, those cut short among them.
    int32_t voices() const { return static_cast<int32_t>(voices_.size()); }

    // Returns the bed under the sounds.
    Bed& bed() { return bed_; }

    // Turns the bed off, for a sound played by itself, or back on.
    void setBed(bool bed) { hasBed_ = bed; }

    // Returns the least the limiter has scaled the mix by since the desk
    // was made, 1 if it never had to, for the tests.
    float leastLimit() const { return leastLimit_; }

    // Returns the loudest the mix has been since the desk was made, before
    // the limiter, for the tests.
    float loudest() const { return loudest_; }

private:
    // Makes up to kChunk frames.
    void renderChunk(float* out, int32_t frames);

    // Cuts the oldest sound playing short.
    void cutOldest();

    // Clears everything playing and every echo, once faded out.
    void fallSilent();

    std::vector<Voice> voices_;  // in the order they started
    Echo echo_;
    Bed bed_;
    bool hasBed_ = true;
    bool on_ = true;
    bool silent_ = false;        // faded out and cleared
    int32_t fade_ = kFadeFrames; // how far faded in, to kFadeFrames
    int64_t now_ = 0;
    uint32_t nextSound_ = 1;
    float limit_ = 0.0f;         // the limiter's hold on the loudest peak
    float leastLimit_ = 1.0f;
    float loudest_ = 0.0f;
    float left_[kChunk] = {};
    float right_[kChunk] = {};
    float send_[kChunk] = {};
    float wetL_[kChunk] = {};    // the echo, each ear's
    float wetR_[kChunk] = {};
};

} // namespace synth
