// The synth the sounds are made with, from the prototype: a voice is one
// wave and some noise, shaped and filtered, and the cave's echo rings
// after them. Its names are in the namespace synth, the sound's own.
#pragma once

#include <cstdint>
#include <vector>

#include "sound/sound.h"

namespace synth {

// How many samples a second the sound is made at.
inline constexpr int kRate = kSampleRate;

// How many samples pass between updates of a voice's pitch and filter.
inline constexpr int kControl = 32;

// How many samples a voice cut short takes to fade out: 5 thousandths of
// a second, quick enough not to be heard as a fade, slow enough not to
// click.
inline constexpr int32_t kRelease = 240;

// The shape of a voice's wave.
enum class Wave : uint8_t { Sine, Triangle, Square };

// Which part of a voice's filter is heard.
enum class Filter : uint8_t { None, Low, Band, High };

// One voice playing: a wave and some noise, shaped and filtered, as the
// prototype had it, with noise of its own and a way to be cut short.
struct Voice {
    int wait = 0;            // samples to wait before starting
    int pos = 0;             // samples played so far
    int len = 1;             // samples in all
    Wave wave = Wave::Sine;
    Filter filter = Filter::None;
    float tone = 1.0f;       // how much of the wave is heard
    float noise = 0.0f;      // how much noise is heard
    float freq0 = 440.0f;    // the pitch at the start, in hertz
    float freq1 = 440.0f;    // the pitch at the end
    float cut0 = 2000.0f;    // the filter's setting at the start
    float cut1 = 2000.0f;    // the filter's setting at the end
    float damping = 0.7f;    // the filter's damping; lower rings more
    float attack = 0.005f;   // seconds to fade in
    float curve = 2.0f;      // how sharply it fades away
    float gain = 0.2f;
    float echo = 0.3f;       // how much of it the cave echoes
    float panL = 0.707f;
    float panR = 0.707f;
    float phase = 0.0f;      // where the wave is in its cycle
    float step = 0.0f;       // how far the wave moves each sample
    float env = 0.0f;        // the loudness now
    float envStep = 0.0f;    // how the loudness changes each sample
    float coef = 0.1f;       // the filter's coefficient
    float low = 0.0f;        // the filter's low part
    float band = 0.0f;       // the filter's middle part
    uint32_t seed = 1;       // its own noise, never 0
    uint32_t sound = 0;      // which sound it belongs to, counting up
    int32_t release = -1;    // samples left of being cut short, or -1
};

// Makes a voice whose wave glides from one pitch to another.
Voice tone(Wave wave, float from, float to, float seconds, float gain);

// Makes a voice of filtered noise, its filter gliding as it plays.
Voice hiss(Filter filter, float from, float to, float seconds, float gain);

// Returns a number of seconds as a number of samples.
int samples(float seconds);

// Returns white noise from -1 to 1, stepping a seed on.
float whiteNoise(uint32_t& seed);

// Sets how much of a voice goes to each speaker, from -1 for the far left
// to 1 for the far right, keeping its loudness the same across.
void place(Voice& v, float pan);

// Adds a voice's next frames to the left, right and echo's sums, and says
// whether it has more to play.
bool mixVoice(Voice& v, float* left, float* right, float* send, int frames);

// Cuts a voice short: it fades out over kRelease samples, or stops at once
// if it hasn't begun.
void cutShort(Voice& v);

// A delay line, the building block of the cave's echo: the echo runs
// each sample through it as a ringing delay, or one that smears it.
struct Delay {
    std::vector<float> buf;
    float* at = nullptr;  // the line's samples, for speed in Debug builds
    int32_t size = 0;
    int32_t pos = 0;
    float store = 0.0f;

    // Makes the line a number of samples long, all silent.
    void setLength(int32_t samples);
};

// A cave's echo, the prototype's: four ringing delays side by side, then
// two that smear the sound, for each ear, as in the Freeverb design.
class Echo {
public:
    // Sets up the delays, a little longer for the right ear than the left.
    Echo();

    // Returns the echo of a chunk of samples, for the left and right ears.
    void process(const float* in, float* outL, float* outR, int32_t frames);

    // Lets every delay fall silent at once.
    void clear();

private:
    Delay left_[4];
    Delay right_[4];
    Delay leftPass_[2];
    Delay rightPass_[2];
};

} // namespace synth
