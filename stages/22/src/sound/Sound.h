// The Sound, from Chapter 20, which every screen plays through, as it
// draws through the Canvas.
#pragma once
#include "Cues.h"
#include "Mood.h"

// From Chapter 20: what the screens tell to play, as they tell a Canvas
// what to draw. A screen plays only through a Sound, so the game can hand
// it the real one, the MixerSound in MixerSound.h, which plays through
// SDL3_mixer, and a test can hand it the recording sound, in
// tests/contracts/RecordingSound.h, which plays nothing but keeps each
// request, in order, so the test can check what the screen asked to play,
// with no speakers.
//
// A Sound only plays. It answers nothing and returns nothing, so no screen
// can do anything differently because of it, and nothing in the rules
// knows it exists: sound never changes a game. A cue or a layer whose file
// is missing, or won't play, stays silent, and everything else plays on,
// so the sounds can arrive after the code that plays them, as the pictures
// do.

namespace sound
{

// How loudly the game starts, as percentages of each file's own level:
// every cue, the loops among them, at EFFECTS_VOLUME, and the music at
// MUSIC_VOLUME, which leave room for the busiest moment the Sound Engineer
// measured. Chapter 29's settings change them
constexpr int EFFECTS_VOLUME = 80;
constexpr int MUSIC_VOLUME = 60;

// What every screen plays through, the real sound or the recording one
class Sound
{
public:
    // Lets whatever made a sound destroy it through a Sound
    virtual ~Sound() = default;

    // Plays the cue once, from its start, over whatever is playing, the
    // same cue among them, so five Drew events in a row are five draws. A
    // loop's cue is the mood's to play, so a Sound given one plays nothing
    virtual void play(Cue cue) = 0;

    // Makes this the mood, which plays until another is set, as Mood.h
    // says. The mood it already has changes nothing, so a screen may set it
    // every frame. A layer that joins fades in, and one that leaves fades
    // out, each over FADE_MS, and a new place's music starts from its
    // start as the old place's fades out; the ambience gives way to
    // another the same way. The hiss changes at once, and the lamp starts
    // or stops flickering at once. A Sound starts with no mood, and so
    // silent, until the first is set
    virtual void setMood(const Mood& mood) = 0;
};

}
