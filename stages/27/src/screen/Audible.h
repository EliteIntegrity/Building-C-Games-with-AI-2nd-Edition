// A screen that plays sounds, from Chapter 20, only through a Sound, as it
// draws only through a Canvas.
#pragma once
#include "sound/Sound.h"

namespace screen
{

// From Chapter 20: a screen that plays sounds, which it plays only through a
// Sound, as it draws only through a Canvas: the real one, which the game
// hands it, or the recording one, which a test does. Until it's handed one,
// it plays through silence, so a test that doesn't listen to a screen needn't
// hand it one
class Audible
{
public:
    // Plays through this sound from now on, which must outlive the screen
    void playThrough(sound::Sound& sound);

protected:
    // The sound it plays through
    sound::Sound& sound() const;

private:
    sound::Sound* sound_ = nullptr;
};

}
