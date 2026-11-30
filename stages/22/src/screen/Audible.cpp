// How a screen plays through its Sound, or through silence until it's
// handed one, as Audible.h says.
#include "Audible.h"

namespace screen
{

namespace
{

// A Sound that plays nothing, for a screen that hasn't been handed one
class Silence : public sound::Sound
{
public:
    // Plays nothing
    void play(sound::Cue) override
    {
    }

    // Sets no mood
    void setMood(const sound::Mood&) override
    {
    }
};

}

void Audible::playThrough(sound::Sound& sound)
{
    sound_ = &sound;
}

sound::Sound& Audible::sound() const
{
    static Silence silence;
    return sound_ != nullptr ? *sound_ : silence;
}

}
