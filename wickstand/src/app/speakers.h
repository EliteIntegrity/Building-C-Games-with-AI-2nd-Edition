// The speakers: SDL's audio stream, which SDL fills from a thread of its
// own by asking the sound for samples, and the lock the game's threads
// share, which is held whenever the sound is handed new work. And whether
// a browser lets the sound start yet.
#pragma once

#include <SDL3/SDL.h>

#include "sound/sound.h"

// The speakers the game's sound plays through.
class Speakers {
public:
    // Opens the default speakers, fed by a sound that must outlast them.
    // If they can't be opened, as on a PC with none, the game plays on in
    // silence.
    explicit Speakers(Sound& sound);

    // Closes the speakers, so that SDL asks the sound for no more samples.
    ~Speakers();

    // Can't be copied, since it owns the audio stream.
    Speakers(const Speakers&) = delete;
    // Can't be copied, since it owns the audio stream.
    Speakers& operator=(const Speakers&) = delete;

    // Says whether the speakers are open.
    bool open() const { return stream_ != nullptr; }

    // Hands the sound what it heard of a frame, holding the stream's lock,
    // so that SDL can't ask it for samples meanwhile.
    void hear(const Hearing& hearing);

    // Turns the sound off or on, holding the stream's lock.
    void setOn(bool on);

private:
    // Fills the stream with the sound's samples whenever SDL asks, on SDL's
    // own thread, while SDL holds the stream's lock.
    static void SDLCALL feed(void* sound, SDL_AudioStream* stream,
                             int additional, int total);

    Sound& sound_;
    SDL_AudioStream* stream_ = nullptr;
};

// Says whether the sound may start at a press now, by what the device
// lets a page do. A browser lets a page start its sound only inside the
// handler of a key or a click it counts as the player's own, which Escape
// isn't, while SDL hands the game each press only later, in the next
// frame. So the game's page, src/app/page.html, starts the browser's
// audio in that handler itself, which SDL then uses, and this says whether
// such a press has come yet. Where there's no page, as on Windows or in
// Node, any press lets the sound start.
bool soundUnlocked();
