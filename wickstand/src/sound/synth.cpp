// The synth's voices and the cave's echo, carried over from the
// prototype's audio.cpp unchanged in what they compute, so that the pick's
// whoosh is exactly the prototype's. A voice now keeps its own noise, so
// that the samples don't depend on how the frames are split.
#include "sound/synth.h"

#include <algorithm>
#include <cmath>

#include "base/angles.h"
#include "base/easing.h"

namespace synth {

namespace {

// A table of one cycle of a sine wave, which is quicker than std::sin.
struct SineTable {
    static constexpr int kSize = 1024;
    float v[kSize + 1];

    // Fills the table.
    SineTable() {
        for (int i = 0; i <= kSize; ++i) {
            v[i] = std::sin(2.0f * kPi * static_cast<float>(i) / kSize);
        }
    }

    // Returns the sine of a phase from 0 to 1, read from the table.
    float at(float phase) const {
        float x = phase * kSize;
        auto i = static_cast<int>(x);
        float f = x - static_cast<float>(i);
        return v[i] + (v[i + 1] - v[i]) * f;
    }
};

// The sine table every voice shares.
const SineTable kSine;

// Returns a voice's loudness at a sample, from its fade in and fade out.
float envelopeAt(const Voice& v, int pos) {
    float t = static_cast<float>(pos) / kRate;
    float len = static_cast<float>(v.len) / kRate;
    if (t < v.attack) {
        return t / v.attack;
    }
    float u = (t - v.attack) / std::max(len - v.attack, 1e-4f);
    return std::pow(std::max(0.0f, 1.0f - u), v.curve);
}

// Works out a voice's pitch, filter and loudness for the next few samples.
void control(Voice& v) {
    float u = static_cast<float>(v.pos) / static_cast<float>(v.len);
    float freq = v.freq0 * std::pow(v.freq1 / v.freq0, u);
    v.step = freq / kRate;
    float cut = v.cut0 * std::pow(v.cut1 / v.cut0, u);
    cut = std::min(cut, kRate * 0.2f);
    v.coef = 2.0f * std::sin(kPi * cut / kRate);
    v.env = envelopeAt(v, v.pos);
    float next = envelopeAt(v, std::min(v.pos + kControl, v.len));
    v.envStep = (next - v.env) / kControl;
}

// Converts a delay tuned for 44,100 samples a second to this rate.
int32_t scale(int32_t samples44) {
    return samples44 * kRate / 44100;
}

} // namespace

// Makes a voice whose wave glides from one pitch to another.
Voice tone(Wave wave, float from, float to, float seconds, float gain) {
    Voice v;
    v.wave = wave;
    v.freq0 = from;
    v.freq1 = to;
    v.len = std::max(1, static_cast<int>(seconds * kRate));
    v.gain = gain;
    return v;
}

// Makes a voice of filtered noise, its filter gliding as it plays.
Voice hiss(Filter filter, float from, float to, float seconds, float gain) {
    Voice v;
    v.filter = filter;
    v.cut0 = from;
    v.cut1 = to;
    v.tone = 0.0f;
    v.noise = 1.0f;
    v.len = std::max(1, static_cast<int>(seconds * kRate));
    v.gain = gain;
    return v;
}

// Returns a number of seconds as a number of samples.
int samples(float seconds) { return static_cast<int>(seconds * kRate); }

// Returns white noise from -1 to 1, stepping a seed on.
float whiteNoise(uint32_t& seed) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return static_cast<float>(seed) * (2.0f / 4294967296.0f) - 1.0f;
}

// Sets how much of a voice goes to each speaker, as the prototype did.
void place(Voice& v, float pan) {
    float angle = (clampf(pan, -1.0f, 1.0f) + 1.0f) * kPi * 0.25f;
    v.panL = std::cos(angle);
    v.panR = std::sin(angle);
}

// Adds a voice's next frames to the sums, and says whether it has more.
// It computes just what the prototype's did, sample by sample. Between
// updates of its pitch and filter, it works on copies of the voice's state
// with nothing called, since a Debug build calls every helper rather than
// folding it in, and reads every field of the voice afresh.
bool mixVoice(Voice& v, float* left, float* right, float* send,
              int frames) {
    int i = 0;
    if (v.wait > 0) {
        i = std::min(v.wait, frames);
        v.wait -= i;
    }
    const float* table = kSine.v;
    const bool hasTone = v.tone > 0.0f;
    const bool hasNoise = v.noise > 0.0f;
    const Wave wave = v.wave;
    const Filter filter = v.filter;
    const float toneGain = v.tone;
    const float noiseGain = v.noise;
    const float damping = v.damping;
    const float gain = v.gain;
    const float panL = v.panL;
    const float panR = v.panR;
    const float echo = v.echo;
    while (i < frames) {
        if (v.pos >= v.len) {
            return false;
        }
        if (v.pos % kControl == 0) {
            control(v);
        }
        int run = std::min(frames - i, kControl - v.pos % kControl);
        run = std::min(run, v.len - v.pos);
        float phase = v.phase;
        float env = v.env;
        float low = v.low;
        float band = v.band;
        uint32_t seed = v.seed;
        int32_t release = v.release;
        const float step = v.step;
        const float envStep = v.envStep;
        const float coef = v.coef;
        int pos = v.pos;
        const int stop = i + run;
        for (; i < stop; ++i) {
            phase += step;
            if (phase >= 1.0f) {
                phase -= 1.0f;
            }
            float x = 0.0f;
            if (hasTone) {
                float w;
                if (wave == Wave::Triangle) {
                    const float d = phase - 0.5f;
                    w = 1.0f - 4.0f * (d < 0.0f ? -d : d);
                } else {
                    const float at = phase * SineTable::kSize;
                    const auto k = static_cast<int>(at);
                    const float f = at - static_cast<float>(k);
                    w = table[k] + (table[k + 1] - table[k]) * f;
                    if (wave == Wave::Square) {
                        const float hard = w * 4.0f;
                        w = (hard < -1.0f ? -1.0f
                                          : (hard > 1.0f ? 1.0f : hard)) *
                            0.7f;
                    }
                }
                x = w * toneGain;
            }
            if (hasNoise) {
                seed ^= seed << 13;
                seed ^= seed >> 17;
                seed ^= seed << 5;
                const float white =
                    static_cast<float>(seed) * (2.0f / 4294967296.0f) - 1.0f;
                x += white * noiseGain;
            }
            float y = x;
            if (filter != Filter::None) {
                // A state-variable filter, which gives low, band and high.
                low += coef * band;
                float high = x - low - damping * band;
                band += coef * high;
                if (filter == Filter::Low) {
                    y = low;
                } else if (filter == Filter::Band) {
                    y = band;
                } else {
                    y = high;
                }
            }
            y *= env * gain;
            env += envStep;
            ++pos;
            if (release >= 0) {
                y *= static_cast<float>(release) * (1.0f / kRelease);
            }
            left[i] += y * panL;
            right[i] += y * panR;
            send[i] += y * echo;
            if (release == 0) {
                // Cut short, it has faded out, and ends here.
                v.len = pos;
                ++i;
                break;
            }
            if (release > 0) {
                --release;
            }
        }
        v.phase = phase;
        v.env = env;
        v.low = low;
        v.band = band;
        v.seed = seed;
        v.release = release;
        v.pos = pos;
    }
    return v.pos < v.len;
}

// Cuts a voice short, fading it out quickly, or at once if it hasn't begun.
void cutShort(Voice& v) {
    if (v.wait > 0 || v.pos == 0) {
        v.wait = 0;
        v.len = v.pos;
    } else if (v.release < 0) {
        v.release = kRelease;
    }
}

// Makes the line a number of samples long, all silent.
void Delay::setLength(int32_t samples) {
    buf.assign(static_cast<size_t>(samples), 0.0f);
    at = buf.data();
    size = samples;
    pos = 0;
    store = 0.0f;
}

// Sets up the delays, a little longer for the right ear than the left.
Echo::Echo() { clear(); }

namespace {

// Runs a chunk of samples through four ringing delays side by side,
// adding what comes out of each to the sums, in the order of the delays.
void combs(Delay* lines, const float* in, float* sums, int32_t frames) {
    const float feedback = 0.84f;
    const float damp = 0.3f;
    for (int32_t i = 0; i < frames; ++i) {
        sums[i] = 0.0f;
    }
    for (int k = 0; k < 4; ++k) {
        Delay& d = lines[k];
        float* at = d.at;
        const int32_t size = d.size;
        int32_t pos = d.pos;
        float store = d.store;
        for (int32_t i = 0; i < frames; ++i) {
            const float out = at[pos];
            store = out * (1.0f - damp) + store * damp;
            at[pos] = in[i] + store * feedback;
            pos = pos + 1 >= size ? 0 : pos + 1;
            sums[i] += out;
        }
        d.pos = pos;
        d.store = store;
    }
}

// Runs a chunk of samples through two delays in turn that smear them
// without colouring them.
void allpasses(Delay* lines, float* sums, int32_t frames) {
    for (int k = 0; k < 2; ++k) {
        Delay& d = lines[k];
        float* at = d.at;
        const int32_t size = d.size;
        int32_t pos = d.pos;
        for (int32_t i = 0; i < frames; ++i) {
            const float held = at[pos];
            const float out = held - sums[i];
            at[pos] = sums[i] + held * 0.5f;
            pos = pos + 1 >= size ? 0 : pos + 1;
            sums[i] = out;
        }
        d.pos = pos;
    }
}

} // namespace

// Returns the echo of a chunk of samples, for the left and right ears. It
// computes for each sample just what the prototype's did, one delay at a
// time over the chunk, on copies of each delay's place, since a Debug
// build reads every field afresh, and AddressSanitizer checks each read.
void Echo::process(const float* in, float* outL, float* outR,
                   int32_t frames) {
    combs(left_, in, outL, frames);
    allpasses(leftPass_, outL, frames);
    combs(right_, in, outR, frames);
    allpasses(rightPass_, outR, frames);
}

// Lets every delay fall silent at once.
void Echo::clear() {
    const int32_t combs[4] = {1557, 1617, 1491, 1422};
    const int32_t passes[2] = {556, 441};
    for (int k = 0; k < 4; ++k) {
        left_[k].setLength(scale(combs[k]));
        right_[k].setLength(scale(combs[k] + 23));
    }
    for (int k = 0; k < 2; ++k) {
        leftPass_[k].setLength(scale(passes[k]));
        rightPass_[k].setLength(scale(passes[k] + 23));
    }
}

} // namespace synth
