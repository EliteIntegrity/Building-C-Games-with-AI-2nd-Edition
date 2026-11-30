// The soundscape: what plays, decided from what the sound hears of each
// frame. Events and moments start sounds, placed left or right by where
// they happen; how things stand drives the heartbeat, the lamp's hiss and
// sputters, and the drone. It keeps its own random numbers, so nothing
// heard can change a run.
#pragma once

#include <array>
#include <cstdint>

#include "base/rng.h"
#include "sound/desk.h"
#include "sound/sound.h"

namespace synth {

// How far away, across, a sound is fully on one side.
inline constexpr float kFullySideways = 260.0f;

// The most of one sound that start together, in one frame.
inline constexpr int32_t kMostTogether = 3;

// How soon after one Hot Wick sizzle the next may start, at least.
inline constexpr float kSizzleApart = 0.28f;

// Decides what plays from what the sound hears.
class Scape {
public:
    // Makes a soundscape with nothing heard yet.
    Scape();

    // Hears one frame, starting on the desk what its events and moments
    // call for, and setting the bed by how things stand. While the desk is
    // off, it starts nothing, but still keeps up with how things stand.
    void hear(const Hearing& hearing, Desk& desk);

    // Returns how many of a sound it has started since it was made, the
    // lamp's sputters counted as its hiss, for the tests.
    int64_t startedOf(SoundName name) const {
        return counts_[static_cast<size_t>(name)];
    }

private:
    // Starts a sound, unless kMostTogether of it have started this frame,
    // each one after the first a little softer and a little later.
    void play(SoundName name, const Cue& cue, float pan, Desk& desk,
              int32_t wait = 0);

    // Starts the sounds one event calls for.
    void hearEvent(const Event& event, const Hearing& hearing, Desk& desk);

    // Starts a sizzle for the creatures Hot Wick burned this frame, if
    // the last one was long enough ago.
    void sizzle(const Hearing& hearing, Desk& desk);

    // Sets the bed and the lamp's sputters by how things stand.
    void stand(const Hearing& hearing, Desk& desk);

    // Beats the heart while the caver's health is below 30%.
    void heartbeat(const Hearing& hearing, Desk& desk);

    Rng rng_;
    std::array<int32_t, kSoundNames> started_{};  // this frame, of each
    std::array<int64_t, kSoundNames> counts_{};   // ever, of each
    bool burning_ = false;        // whether the lamp burned last frame
    int64_t sparkAt_ = -1;        // when the last spark was gathered
    int32_t climb_ = 0;           // how far up the chime's scale it is
    int64_t sizzleAt_ = 0;        // the soonest the next sizzle may start
    bool beating_ = false;
    int64_t beatAt_ = 0;          // when the next heartbeat is due
    int64_t sputterAt_ = 0;       // when the lamp next sputters
};

} // namespace synth
