// The speakers, fed with the sound's samples from SDL's own thread, and,
// in a browser, whether its page has let the sound start.
#include "app/speakers.h"

#include <algorithm>

#ifdef __EMSCRIPTEN__
#include <emscripten/em_js.h>

// Says whether the game's page has seen a key or a click that the browser
// counts as the player's own, in whose handler it started the browser's
// audio, or 1 where there's no such page, as in Node. Written in
// JavaScript, for the browser, and declared with C's linkage at the file's
// own scope, where Emscripten's linker finds it, so its name begins with
// the game's.
EM_JS(int, wickstandSoundUnlocked, (), {
    if (typeof Module.wickstandSound !== 'object') {
        return 1;
    }
    return Module.wickstandSound.unlocked ? 1 : 0;
});
#endif

namespace {

// The most frames made in one go, so that the buffer for them stays small.
constexpr int kChunk = 512;

// How many bytes one frame of samples takes, left and right.
constexpr int kFrameBytes = static_cast<int>(sizeof(float)) * kSpeakers;

} // namespace

// Opens the default speakers, fed by a sound.
Speakers::Speakers(Sound& sound) : sound_(sound) {
    if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("Couldn't start the sound: %s", SDL_GetError());
        return;
    }
    const SDL_AudioSpec spec{SDL_AUDIO_F32, kSpeakers, kSampleRate};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                        &spec, feed, &sound_);
    if (!stream_) {
        SDL_Log("Couldn't open the speakers: %s", SDL_GetError());
        return;
    }
    SDL_ResumeAudioStreamDevice(stream_);
}

// Closes the speakers.
Speakers::~Speakers() {
    if (stream_) {
        SDL_DestroyAudioStream(stream_);
    }
}

// Hands the sound what it heard of a frame, holding the stream's lock.
void Speakers::hear(const Hearing& hearing) {
    if (stream_) {
        SDL_LockAudioStream(stream_);
    }
    sound_.hear(hearing);
    if (stream_) {
        SDL_UnlockAudioStream(stream_);
    }
}

// Turns the sound off or on, holding the stream's lock.
void Speakers::setOn(bool on) {
    if (stream_) {
        SDL_LockAudioStream(stream_);
    }
    sound_.setOn(on);
    if (stream_) {
        SDL_UnlockAudioStream(stream_);
    }
}

// Fills the stream with the sound's samples whenever SDL asks.
void SDLCALL Speakers::feed(void* sound, SDL_AudioStream* stream,
                            int additional, int) {
    auto* from = static_cast<Sound*>(sound);
    float buffer[kChunk * kSpeakers];
    int frames = additional / kFrameBytes;
    while (frames > 0) {
        const int made = std::min(frames, kChunk);
        from->render(buffer, made);
        SDL_PutAudioStreamData(stream, buffer, made * kFrameBytes);
        frames -= made;
    }
}

// Says whether the sound may start at a press now.
bool soundUnlocked() {
#ifdef __EMSCRIPTEN__
    return wickstandSoundUnlocked() != 0;
#else
    return true;
#endif
}
