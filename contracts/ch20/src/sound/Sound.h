#pragma once
#include <string_view>   // std::string_view, for a cue's name

namespace sound
{

// The two volumes a player can set: the effects, and the music with the
// ambience under it
enum class Channel
{
    Effects,
    Music,
};

// Where the caver is, which picks the ambience and the music: the title
// screen, one of the cave's three zones, or the boss's fight
enum class Place
{
    Title,
    Upper,
    Middle,
    Deep,
    Boss,
};

// The game's ears. The screens tell a Sound what to play, as they tell a
// Canvas what to draw, and it knows nothing about cards or fights. A
// screen plays an effect as it plays out the event the effect belongs to,
// so the sound and the picture keep together. A cue with no sound file
// stays silent, so the game runs before the sounds arrive. The files are
// in the assets folder: a cue "cards.draw" is sounds/cards/draw_01.wav, or
// .ogg, with any more variants as _02 and on; and a place's music is a
// file for each layer, as music/upper/base.ogg, from the names in Mood.h
class Sound
{
public:
    virtual ~Sound() = default;

    // Plays this cue's effect once, over whatever is playing, choosing one
    // of its variants at random if it has more than one. The cues are in
    // Cues.h
    virtual void play(std::string_view cue) = 0;

    // Moves the ambience and the music to this place's, fading out the
    // last place's as this one's fades in. The same place again changes
    // nothing
    virtual void setPlace(Place place) = 0;

    // The Light now, from 0 to 10. The music's layers and the lamp's hiss
    // follow it, as Mood.h says, fading rather than jumping
    virtual void setLight(int light) = 0;

    // A channel's volume, from 0, which is silent, to 100, which plays the
    // files as they were made
    virtual void setVolume(Channel channel, int percent) = 0;

    // Moves the fades on, and plays the lamp's flickers as their time
    // comes, by this many milliseconds
    virtual void update(int milliseconds) = 0;
};

}
