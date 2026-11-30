// The mixing desk. Voices stay in the order they started, and each has
// noise of its own, so that the same sounds started at the same samples
// make the same samples, to the bit, however the frames are split. The
// prototype rounded loud peaks off; this desk turns the whole mix down
// for a moment instead, so that it never clips.
#include "sound/desk.h"

#include <algorithm>
#include <cmath>

namespace synth {

namespace {

// How loud the mix is made, from the prototype.
constexpr float kMaster = 0.8f;

// How much of the echo's sum goes into the echo, from the prototype.
constexpr float kEchoIn = 0.06f;

// How quickly the limiter lets go after a loud peak, each sample: by
// about a quarter of a second.
constexpr float kLimitRelease = 0.99992f;

// Says whether a voice is still playing and hasn't been cut short.
bool live(const Voice& v) { return v.release < 0 && v.pos < v.len; }

// Returns a noise seed for a voice of a sound, never 0.
uint32_t seedFor(uint32_t sound, int32_t voice) {
    uint32_t x = sound * 2654435761u + static_cast<uint32_t>(voice + 1) *
                                           0x9e3779b9u;
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    return x == 0 ? 1u : x;
}

} // namespace

// Makes a desk, on, with nothing playing and the bed silent.
Desk::Desk() { voices_.reserve(kMostVoices * 2); }

// Starts a recipe's voices as one sound, placed and scaled.
void Desk::start(const Recipe& recipe, const Placing& placing) {
    if (!on_ || recipe.count == 0) {
        return;
    }
    for (int32_t tries = 0; tries < kMostVoices; ++tries) {
        int32_t liveVoices = 0;
        for (const Voice& v : voices_) {
            liveVoices += live(v) ? 1 : 0;
        }
        if (sounds() < kMostSounds &&
            liveVoices + recipe.count <= kMostVoices) {
            break;
        }
        cutOldest();
    }
    const uint32_t sound = nextSound_++;
    for (int32_t k = 0; k < recipe.count; ++k) {
        Voice v = recipe.voices[static_cast<size_t>(k)];
        place(v, placing.pan);
        v.gain *= placing.volume;
        v.wait += placing.wait;
        v.sound = sound;
        v.seed = seedFor(sound, k);
        voices_.push_back(v);
    }
}

// Returns how many sounds are playing, not counting those cut short. A
// sound's voices start together, so they sit side by side.
int32_t Desk::sounds() const {
    int32_t count = 0;
    uint32_t last = 0;
    for (const Voice& v : voices_) {
        if (live(v) && v.sound != last) {
            ++count;
            last = v.sound;
        }
    }
    return count;
}

// Cuts the oldest sound playing short.
void Desk::cutOldest() {
    uint32_t oldest = 0;
    for (const Voice& v : voices_) {
        if (live(v)) {
            oldest = v.sound;
            break;
        }
    }
    for (Voice& v : voices_) {
        if (oldest != 0 && v.sound == oldest) {
            cutShort(v);
        }
    }
}

// Makes the next frames, left and right taking turns.
void Desk::render(float* out, int32_t frames) {
    while (frames > 0) {
        if (!on_ && (silent_ || fade_ == 0)) {
            fallSilent();
            std::fill(out, out + 2 * frames, 0.0f);
            return;
        }
        silent_ = false;
        // While fading out, a chunk ends where the fade does, so that
        // nothing moves on after it, however the frames are split.
        int32_t n = std::min(frames, kChunk);
        if (!on_) {
            n = std::min(n, fade_);
        }
        renderChunk(out, n);
        out += 2 * n;
        frames -= n;
    }
}

// Clears everything playing and every echo, once the sound has faded out.
void Desk::fallSilent() {
    if (!silent_) {
        voices_.clear();
        echo_.clear();
        limit_ = 0.0f;
        silent_ = true;
    }
}

// Makes up to kChunk frames: the voices, the bed, the echo, then the
// master's loudness, the limiter and the fade.
void Desk::renderChunk(float* out, int32_t frames) {
    std::fill(left_, left_ + frames, 0.0f);
    std::fill(right_, right_ + frames, 0.0f);
    std::fill(send_, send_ + frames, 0.0f);
    Voice* all = voices_.data();
    const size_t count = voices_.size();
    size_t kept = 0;
    for (size_t at = 0; at < count; ++at) {
        if (mixVoice(all[at], left_, right_, send_, frames)) {
            if (kept != at) {
                all[kept] = all[at];
            }
            ++kept;
        }
    }
    voices_.resize(kept);
    if (hasBed_) {
        bed_.mix(left_, right_, send_, frames, now_);
    }
    for (int32_t i = 0; i < frames; ++i) {
        send_[i] *= kEchoIn;
    }
    echo_.process(send_, wetL_, wetR_, frames);
    // The master's loop works on copies of the desk's state, which Debug
    // and AddressSanitizer builds reach far more quickly.
    float limit = limit_;
    float least = leastLimit_;
    float loudest = loudest_;
    int32_t fade = fade_;
    const bool on = on_;
    for (int32_t i = 0; i < frames; ++i) {
        const float l = (left_[i] + wetL_[i]) * kMaster;
        const float r = (right_[i] + wetR_[i]) * kMaster;
        const float sizeL = l < 0.0f ? -l : l;
        const float sizeR = r < 0.0f ? -r : r;
        const float peak = sizeL > sizeR ? sizeL : sizeR;
        loudest = peak > loudest ? peak : loudest;
        limit = peak > limit ? peak : peak + (limit - peak) * kLimitRelease;
        const float hold = limit > kCeiling ? kCeiling / limit : 1.0f;
        least = hold < least ? hold : least;
        if (on && fade < kFadeFrames) {
            ++fade;
        } else if (!on && fade > 0) {
            --fade;
        }
        float outL = 0.0f;
        float outR = 0.0f;
        if (fade > 0) {
            const float gain =
                hold * (static_cast<float>(fade) / kFadeFrames);
            outL = l * gain;
            outR = r * gain;
            // Never needed, since the limiter keeps it under the ceiling,
            // but a sample out of range would harm the speakers.
            outL = outL < -1.0f ? -1.0f : (outL > 1.0f ? 1.0f : outL);
            outR = outR < -1.0f ? -1.0f : (outR > 1.0f ? 1.0f : outR);
        }
        out[2 * i] = outL;
        out[2 * i + 1] = outR;
    }
    limit_ = limit;
    leastLimit_ = least;
    loudest_ = loudest;
    fade_ = fade;
    now_ += frames;
    if (!on_ && fade_ == 0) {
        fallSilent();
    }
}

} // namespace synth
