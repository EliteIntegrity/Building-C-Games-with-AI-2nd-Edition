#include "sound.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

constexpr int sampleRate = 44100;
constexpr float pi = 3.14159265f;

// How loud everything plays, before the soft limiter.
constexpr float masterVolume = 0.7f;

// A cheap, repeatable source of white noise between -1 and 1.
class Noise {
public:
    // Starts the noise from a seed, so each seed gives its own noise.
    explicit Noise(std::uint32_t seed = 22222u) : state_(seed) {}

    // Returns the next noise sample.
    float next()
    {
        state_ = state_ * 1664525u + 1013904223u;
        return static_cast<float>(state_ >> 8) / 8388608.0f - 1.0f;
    }

private:
    std::uint32_t state_;
};

// A one-pole low-pass filter, which keeps the low part of a sound.
class LowPass {
public:
    // Filters one sample, letting through what is below cutoff hertz.
    float run(float input, float cutoff)
    {
        const float k = 1.0f - std::exp(-2.0f * pi * cutoff / sampleRate);
        value_ += k * (input - value_);
        return value_;
    }

private:
    float value_ = 0.0f;
};

// Makes a silent clip the given number of seconds long.
std::vector<float> silence(float seconds)
{
    return std::vector<float>(static_cast<size_t>(seconds * sampleRate), 0.0f);
}

// Returns the time in seconds of a sample in a clip.
float timeOf(size_t sample)
{
    return static_cast<float>(sample) / sampleRate;
}

// Scales a clip so that its loudest sample reaches the given peak, and
// fades out its last few milliseconds so it doesn't end with a click.
void normalize(std::vector<float>& clip, float peak)
{
    float loudest = 0.0f;
    for (const float s : clip) {
        loudest = std::max(loudest, std::fabs(s));
    }
    if (loudest > 0.0f) {
        for (float& s : clip) {
            s *= peak / loudest;
        }
    }
    const size_t tail = std::min<size_t>(clip.size(), sampleRate / 200);
    for (size_t i = 0; i < tail; ++i) {
        clip[clip.size() - 1 - i] *= static_cast<float>(i) / tail;
    }
}

// A short bright tick, for picking up a card.
std::vector<float> makeSelect(float tone)
{
    std::vector<float> clip = silence(0.07f);
    Noise noise;
    LowPass low;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        const float n = noise.next();
        const float bright = n - low.run(n, 2500.0f);
        clip[i] = bright * std::exp(-t * 110.0f) * 0.6f +
                  std::sin(2.0f * pi * tone * t) * std::exp(-t * 70.0f) * 0.3f;
    }
    normalize(clip, 0.5f);
    return clip;
}

// A soft brush of card against card, for drawing a card.
std::vector<float> makeDraw()
{
    std::vector<float> clip = silence(0.11f);
    Noise noise;
    LowPass high;
    LowPass low;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        const float n = noise.next();
        const float swell = std::sin(pi * t / 0.11f);
        clip[i] = (high.run(n, 4200.0f) - low.run(n, 900.0f)) * swell * swell;
    }
    normalize(clip, 0.35f);
    return clip;
}

// A quick riffle of cards, for shuffling the discard pile back in.
std::vector<float> makeShuffle()
{
    std::vector<float> clip = silence(0.45f);
    Noise noise;
    LowPass low;
    float lastClick = -1.0f;
    float nextClick = 0.0f;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        if (t >= nextClick) {
            lastClick = t;
            nextClick = t + 0.018f + 0.012f * (noise.next() + 1.0f);
        }
        const float n = noise.next();
        const float click = std::exp(-(t - lastClick) * 380.0f);
        clip[i] = (n - low.run(n, 1500.0f)) * click * (1.0f - t / 0.45f);
    }
    normalize(clip, 0.3f);
    return clip;
}

// A pick biting into a hard shell: a thump, a crack and a ring.
std::vector<float> makePick()
{
    std::vector<float> clip = silence(0.5f);
    Noise noise;
    LowPass low;
    float phase = 0.0f;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        phase += 2.0f * pi * (55.0f + 110.0f * std::exp(-t * 22.0f)) /
                 sampleRate;
        const float thump = std::sin(phase) * std::exp(-t * 13.0f) * 0.9f;
        const float crack =
            low.run(noise.next(), 3000.0f) * std::exp(-t * 40.0f) * 0.9f;
        const float ring = (std::sin(2.0f * pi * 1180.0f * t) +
                            0.6f * std::sin(2.0f * pi * 1770.0f * t + 1.0f) +
                            0.35f * std::sin(2.0f * pi * 2650.0f * t + 2.0f)) *
                           std::exp(-t * 10.0f) * 0.12f;
        clip[i] = thump + crack + ring;
    }
    normalize(clip, 0.8f);
    return clip;
}

// A dull knock of wood on stone, for bracing.
std::vector<float> makeBrace()
{
    std::vector<float> clip = silence(0.32f);
    Noise noise;
    LowPass low;
    float phase = 0.0f;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        phase += 2.0f * pi * (75.0f + 60.0f * std::exp(-t * 30.0f)) /
                 sampleRate;
        const float thud = std::sin(phase) * std::exp(-t * 18.0f) * 0.8f;
        const float knock =
            low.run(noise.next(), 1100.0f) * std::exp(-t * 32.0f) * 1.2f;
        const float body =
            std::sin(2.0f * pi * 330.0f * t) * std::exp(-t * 20.0f) * 0.2f +
            std::sin(2.0f * pi * 510.0f * t) * std::exp(-t * 26.0f) * 0.1f;
        clip[i] = thud + knock + body;
    }
    normalize(clip, 0.7f);
    return clip;
}

// A flame breathing up with a few crackles, for trimming the wick.
std::vector<float> makeWick()
{
    std::vector<float> clip = silence(0.65f);
    Noise noise;
    Noise sparks(777u);
    LowPass low;
    float crackle = 0.0f;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        const float rise = std::sin(pi * std::min(t / 0.55f, 1.0f));
        const float swell = std::pow(std::sin(pi * t / 0.65f), 1.5f);
        const float whoosh =
            low.run(noise.next(), 250.0f + 2400.0f * rise) * swell * 1.4f;
        if (sparks.next() > 0.9985f) {
            crackle = 0.6f * (1.0f - t / 0.65f);
        }
        crackle *= 0.985f;
        clip[i] = whoosh + crackle * noise.next();
    }
    normalize(clip, 0.55f);
    return clip;
}

// The Crawler's mandibles clicking shut on something soft.
std::vector<float> makeBite()
{
    std::vector<float> clip = silence(0.42f);
    Noise noise;
    LowPass high;
    LowPass low;
    float phase = 0.0f;
    const float clicks[3] = {0.0f, 0.04f, 0.075f};
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        const float n = noise.next();
        float click = 0.0f;
        for (const float at : clicks) {
            if (t >= at) {
                click += std::exp(-(t - at) * 260.0f);
            }
        }
        float sample = (n - high.run(n, 1800.0f)) * click * 0.9f;
        const float crunch = low.run(n, 1600.0f);
        if (t > 0.09f) {
            const float u = t - 0.09f;
            const float grit =
                std::sin(2.0f * pi * 43.0f * t) > 0.0f ? 1.0f : 0.3f;
            sample += crunch * std::exp(-u * 16.0f) * grit * 1.3f;
            phase += 2.0f * pi * (50.0f + 70.0f * std::exp(-u * 18.0f)) /
                     sampleRate;
            sample += std::sin(phase) * std::exp(-u * 10.0f) * 0.7f;
        }
        clip[i] = sample;
    }
    normalize(clip, 0.8f);
    return clip;
}

// Plates grinding together as the Crawler curls up.
std::vector<float> makeHunker()
{
    std::vector<float> clip = silence(0.6f);
    Noise noise;
    LowPass low;
    LowPass clack;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        const float n = noise.next();
        const float scrape = 0.55f + 0.45f * std::sin(2.0f * pi * 26.0f * t);
        const float swell = std::sin(pi * std::min(t / 0.5f, 1.0f));
        float sample = low.run(n, 650.0f) * scrape * swell * 1.6f;
        const float knock = clack.run(n, 2000.0f);
        if (t > 0.46f) {
            sample += knock * std::exp(-(t - 0.46f) * 40.0f);
        }
        clip[i] = sample;
    }
    normalize(clip, 0.6f);
    return clip;
}

// Air rushing past as a bat dives, then the scratch of its claws.
std::vector<float> makeSwoop()
{
    std::vector<float> clip = silence(0.55f);
    Noise noise(5150u);
    LowPass low;
    LowPass high;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        const float n = noise.next();
        // The rush builds toward the strike at 0.42 seconds, then dies away.
        const float rush = t < 0.42f ? std::sin(0.5f * pi * t / 0.42f)
                                     : std::exp(-(t - 0.42f) * 12.0f);
        const float air = low.run(n, 300.0f + 2600.0f * rush) * rush * 1.3f;
        float scratch = 0.0f;
        const float bright = n - high.run(n, 2500.0f);
        if (t > 0.4f) {
            scratch = bright * std::exp(-(t - 0.4f) * 28.0f) * 0.9f;
        }
        clip[i] = air + scratch;
    }
    normalize(clip, 0.6f);
    return clip;
}

// Two shrill chirps, for a bat turning angry.
std::vector<float> makeScreech()
{
    std::vector<float> clip = silence(0.3f);
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        float sample = 0.0f;
        for (int k = 0; k < 2; ++k) {
            // Each chirp sweeps quickly upward from its starting pitch.
            const float u = t - static_cast<float>(k) * 0.12f;
            if (u >= 0.0f && u < 0.1f) {
                const float start = 2600.0f + 500.0f * static_cast<float>(k);
                const float phase =
                    2.0f * pi * (start * u + 0.5f * 30000.0f * u * u);
                const float swell = std::sin(pi * u / 0.1f);
                sample += std::sin(phase) * swell * swell;
            }
        }
        clip[i] = sample;
    }
    normalize(clip, 0.3f);
    return clip;
}

// A dull low buzz, for a card the caver can't pay for.
std::vector<float> makeDeny()
{
    std::vector<float> clip = silence(0.18f);
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        const float envelope =
            t < 0.01f ? t / 0.01f : std::exp(-(t - 0.01f) * 14.0f);
        const float wave = std::sin(2.0f * pi * 140.0f * t) +
                           0.33f * std::sin(2.0f * pi * 420.0f * t) +
                           0.2f * std::sin(2.0f * pi * 700.0f * t);
        clip[i] = wave * envelope;
    }
    normalize(clip, 0.35f);
    return clip;
}

// A flame fluttering and dropping lower, for the lamp burning down.
std::vector<float> makeSputter()
{
    std::vector<float> clip = silence(0.45f);
    Noise noise(31337u);
    Noise sparks(4242u);
    LowPass low;
    float crackle = 0.0f;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        // A breathy hiss whose brightness falls away, fluttering as it goes.
        const float cutoff = 200.0f + 1600.0f * std::exp(-t * 6.0f);
        const float flutter = 0.6f + 0.4f * std::sin(2.0f * pi * 14.0f * t);
        const float envelope =
            std::min(t / 0.02f, 1.0f) * std::exp(-t * 6.5f) * flutter;
        const float hiss = low.run(noise.next(), cutoff) * envelope * 1.5f;
        if (sparks.next() > 0.996f) {
            crackle = 0.5f * std::exp(-t * 5.0f);
        }
        crackle *= 0.98f;
        clip[i] = hiss + crackle * noise.next();
    }
    normalize(clip, 0.35f);
    return clip;
}

// A deep falling tone and a puff, for the lamp being put out.
std::vector<float> makeSnuff()
{
    std::vector<float> clip = silence(0.9f);
    Noise noise(9001u);
    LowPass low;
    float phase = 0.0f;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        // The tone sinks as if the dark were drawing in its breath.
        phase += 2.0f * pi * (40.0f + 140.0f * std::exp(-t * 2.5f)) /
                 sampleRate;
        const float envelope =
            std::min(t / 0.05f, 1.0f) * std::exp(-t * 3.5f);
        const float gulp = std::sin(phase) * envelope * 0.8f;
        const float puff =
            low.run(noise.next(), 600.0f) * std::exp(-t * 9.0f) * 1.2f;
        clip[i] = gulp + puff;
    }
    normalize(clip, 0.6f);
    return clip;
}

// One plip of a water drop, u seconds after it lands.
float plip(float u)
{
    if (u < 0.0f) {
        return 0.0f;
    }
    // The pitch slides from 650 Hz up to 1950 Hz; this is its phase.
    const float phase =
        2.0f * pi *
        (1950.0f * u + 1300.0f * (std::exp(-u * 55.0f) - 1.0f) / 55.0f);
    return std::sin(phase) * std::exp(-u * 40.0f);
}

// A water drop falling into a pool, with a faint echo off the cave walls.
std::vector<float> makeDrip()
{
    std::vector<float> clip = silence(0.3f);
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        clip[i] = plip(t) * 0.6f + plip(t - 0.085f) * 0.18f +
                  plip(t - 0.16f) * 0.07f;
    }
    normalize(clip, 0.4f);
    return clip;
}

// A rising chord of soft bells, for winning the fight.
std::vector<float> makeWin()
{
    std::vector<float> clip = silence(2.0f);
    const float notes[4] = {220.0f, 329.63f, 440.0f, 554.37f};
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        float sample = 0.0f;
        for (int k = 0; k < 4; ++k) {
            const float u = t - k * 0.13f;
            if (u > 0.0f) {
                const float f = notes[k];
                const float envelope =
                    std::min(u / 0.008f, 1.0f) * std::exp(-u * 2.4f);
                sample += (std::sin(2.0f * pi * f * u) +
                           0.3f * std::sin(4.0f * pi * f * u) +
                           0.12f * std::sin(6.0f * pi * f * u)) *
                          envelope;
            }
        }
        clip[i] = sample;
    }
    normalize(clip, 0.5f);
    return clip;
}

// A low falling tone and a puff of air, for the lamp going out.
std::vector<float> makeLose()
{
    std::vector<float> clip = silence(1.8f);
    Noise noise;
    LowPass low;
    float phase = 0.0f;
    for (size_t i = 0; i < clip.size(); ++i) {
        const float t = timeOf(i);
        phase += 2.0f * pi * 196.0f * std::exp(-t * 0.5f) / sampleRate;
        const float envelope = std::min(t / 0.04f, 1.0f) *
                               std::pow(std::max(0.0f, 1.0f - t / 1.8f), 1.5f);
        const float tone = (std::sin(phase) + 0.45f * std::sin(2.0f * phase) +
                            0.2f * std::sin(3.0f * phase)) *
                           envelope * 0.4f;
        const float puff =
            low.run(noise.next(), 500.0f) * std::exp(-t * 7.0f) * 0.8f;
        clip[i] = tone + puff;
    }
    normalize(clip, 0.5f);
    return clip;
}

} // namespace

Sound::Sound()
{
    clips_[static_cast<size_t>(Sfx::Select)] = makeSelect(1250.0f);
    clips_[static_cast<size_t>(Sfx::Draw)] = makeDraw();
    clips_[static_cast<size_t>(Sfx::Shuffle)] = makeShuffle();
    clips_[static_cast<size_t>(Sfx::Pick)] = makePick();
    clips_[static_cast<size_t>(Sfx::Brace)] = makeBrace();
    clips_[static_cast<size_t>(Sfx::Wick)] = makeWick();
    clips_[static_cast<size_t>(Sfx::Bite)] = makeBite();
    clips_[static_cast<size_t>(Sfx::Hunker)] = makeHunker();
    clips_[static_cast<size_t>(Sfx::Swoop)] = makeSwoop();
    clips_[static_cast<size_t>(Sfx::Screech)] = makeScreech();
    clips_[static_cast<size_t>(Sfx::Deny)] = makeDeny();
    clips_[static_cast<size_t>(Sfx::Drip)] = makeDrip();
    clips_[static_cast<size_t>(Sfx::Sputter)] = makeSputter();
    clips_[static_cast<size_t>(Sfx::Snuff)] = makeSnuff();
    clips_[static_cast<size_t>(Sfx::Win)] = makeWin();
    clips_[static_cast<size_t>(Sfx::Lose)] = makeLose();
    clips_[static_cast<size_t>(Sfx::Button)] = makeSelect(700.0f);
    voices_.reserve(32);
    mix_.reserve(4096);

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("No sound: %s", SDL_GetError());
        return;
    }
    started_ = true;
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 1, sampleRate};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                        &spec, &Sound::feed, this);
    if (stream_ == nullptr) {
        SDL_Log("No sound: %s", SDL_GetError());
        return;
    }
    SDL_ResumeAudioStreamDevice(stream_);
}

Sound::~Sound()
{
    if (stream_ != nullptr) {
        SDL_DestroyAudioStream(stream_);
    }
    if (started_) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}

void Sound::play(Sfx sfx, float volume, float pitch)
{
    if (stream_ == nullptr || muted_) {
        return;
    }
    SDL_LockAudioStream(stream_);
    if (voices_.size() < 24) {
        voices_.push_back({&clips_[static_cast<size_t>(sfx)], 0.0,
                           static_cast<double>(pitch), volume});
    }
    SDL_UnlockAudioStream(stream_);
}

void Sound::toggleMute()
{
    muted_ = !muted_;
    if (stream_ != nullptr && muted_) {
        SDL_LockAudioStream(stream_);
        voices_.clear();
        SDL_UnlockAudioStream(stream_);
    }
}

void SDLCALL Sound::feed(void* self, SDL_AudioStream* stream, int needed,
                         int /*total*/)
{
    // SDL holds the stream's lock while it calls this, so play() waits.
    Sound& sound = *static_cast<Sound*>(self);
    int frames = needed / static_cast<int>(sizeof(float));
    while (frames > 0) {
        const int chunk = std::min(frames, 4096);
        sound.mix_.assign(static_cast<size_t>(chunk), 0.0f);
        for (Voice& voice : sound.voices_) {
            const std::vector<float>& clip = *voice.clip;
            const double last = static_cast<double>(clip.size()) - 1.0;
            for (int i = 0; i < chunk && voice.position < last; ++i) {
                const auto at = static_cast<size_t>(voice.position);
                const auto frac = static_cast<float>(voice.position - at);
                const float sample =
                    clip[at] + (clip[at + 1] - clip[at]) * frac;
                sound.mix_[static_cast<size_t>(i)] += sample * voice.volume;
                voice.position += voice.step;
            }
        }
        // Keep only the voices that still have some clip left to play.
        size_t kept = 0;
        for (const Voice& voice : sound.voices_) {
            if (voice.position < static_cast<double>(voice.clip->size()) - 1) {
                sound.voices_[kept++] = voice;
            }
        }
        sound.voices_.resize(kept);
        for (float& sample : sound.mix_) {
            sample = std::tanh(sample * masterVolume);
        }
        SDL_PutAudioStreamData(stream, sound.mix_.data(),
                               chunk * static_cast<int>(sizeof(float)));
        frames -= chunk;
    }
}
