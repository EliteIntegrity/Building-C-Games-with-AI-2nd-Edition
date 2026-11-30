// The bed under every sound: the cave's drone and the lamp's steady hiss,
// which play on without being started, louder or softer as the
// soundscape asks.
#pragma once

#include <cstdint>

namespace synth {

// A loudness that glides to where it's asked to be, by a step each sample,
// so that it changes the same however the frames are split.
struct Glide {
    float now = 0.0f;
    float target = 0.0f;
    float step = 0.0f;

    // Asks it to glide to a loudness over a number of seconds. The bed
    // moves it on, sample by sample.
    void to(float loudness, float seconds);
};

// The cave's drone and the lamp's steady hiss.
class Bed {
public:
    // Makes the bed, silent until it's asked for each part.
    Bed();

    // Asks for the drone to glide to a loudness, 1 for its own.
    void droneTo(float loudness, float seconds) {
        drone_.to(loudness, seconds);
    }

    // Asks for the lamp's hiss to glide to a loudness, 1 for its own.
    void hissTo(float loudness, float seconds) {
        hiss_.to(loudness, seconds);
    }

    // Sets the drone's and the hiss's loudness at once, with no glide.
    void setAt(float drone, float hiss);

    // Tells the hiss how much oil is left, from 1 to 0, so that its flame
    // flickers more as it runs low.
    void setOil(float oil) { oil_ = oil; }

    // Adds the bed's next frames to the left, right and echo's sums, the
    // first of them being sample number at of the sound.
    void mix(float* left, float* right, float* send, int32_t frames,
             int64_t at);

private:
    // Works out how the drone swells in each ear, and how the flame
    // flickers, for the next few samples.
    void control(int64_t at);

    Glide drone_;
    Glide hiss_;
    float oil_ = 1.0f;
    uint32_t droneSeed_ = 0x2468aceu;
    uint32_t hissSeed_ = 0x13579bdu;
    float brown_[2] = {0.0f, 0.0f};    // the drone's noise, each ear's
    float rumble_[2] = {0.0f, 0.0f};   // the drone's noise, smoothed
    float swell_[2] = {0.0f, 0.0f};    // how much each ear swells now
    float swellStep_[2] = {0.0f, 0.0f};
    float low_ = 0.0f;                 // the hiss's filter, low part
    float band_ = 0.0f;                // the hiss's filter, middle part
    float flicker_ = 1.0f;             // the flame's flicker now
    float flickerStep_ = 0.0f;
    float flickerAim_ = 1.0f;          // where the flicker is heading
};

} // namespace synth
