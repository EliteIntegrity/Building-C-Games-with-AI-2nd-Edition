// The sound: makes and mixes every sound from waves and noise, with the
// cave's echo, so there are no sound files. It hears what happened in each
// frame, from the run's events and the flow's moments, with how things
// stand, and fills a buffer with samples when asked. It uses no SDL, so a
// test or a tool can make sound with no speakers.
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "base/vec2.h"
#include "flow/flow.h"
#include "rules/events.h"
#include "rules/run.h"

// How many samples a second each speaker gets.
inline constexpr int32_t kSampleRate = 48000;

// How many speakers there are, left and right, whose samples take turns.
inline constexpr int32_t kSpeakers = 2;

// The longest a sound turned off takes to fade to silence, in frames: a
// tenth of a second.
inline constexpr int32_t kFadeFrames = kSampleRate / 10;

// Every sound the design's table lists, and the three under it all, each
// made by a recipe of its own. Beside each is what starts it.
enum class SoundName : uint8_t {
    Whoosh,      // the pick swings, a backswing too: each Swing
    Thud,        // a swing hits, louder when it hits more: a Swing whose
                 // count isn't 0
    Squelch,     // a crawler dies, deeper for an elder: CreatureKilled
    Squeak,      // a bat hangs still: BatTell
    Shriek,      // a bat dies: CreatureKilled of a Drip Bat
    MateShriek,  // its mate's longer shriek: BatShriek
    Chime,       // a spark is gathered, the small bell climbing a scale as
                 // sparks come quickly: SparkGathered
    Chord,       // a new level, a rising chord with a shimmer: LevelUp
    Tick,        // moving between cards: the moment CardMoved
    Notes,       // taking one, three bright notes: the moment CardTaken
    Thump,       // you're hurt, a heavy thump: CaverHurt
    Heal,        // a glowcap heals you, a rising tone: none yet, since
                 // the rules have no glowcaps yet
    Sizzle,      // Hot Wick scorches: CreatureHurt by HotWick
    Rumble,      // a ring of crawlers, a rumble in the earth: Ring
    Strike,      // the lamp is lit, a strike and a soft whoomp: Lit
    Whoomp,      // you take a lost caver's oil, the soft whoomp: OilTaken
    Heartbeat,   // one beat of the heart, played over and over while the
                 // caver's health is below 30%, faster as it drops
    Fall,        // the fall, a sinking tone and the flame guttering out:
                 // Fall
    WinChord,    // the win, a warm, slow chord: Win
    PauseBlip,   // pausing, a falling blip: the moment Paused
    ResumeBlip,  // going on, a higher one: the moment Resumed
    Drip,        // water dripping somewhere in the dark: none yet, since
                 // the rules don't report drips yet
    Drone,       // the cave's air, a low drone that swells and fades, a
                 // little different in each ear, always
    LampHiss,    // the lamp's quiet hiss, sputtering more as the oil runs
                 // low, while it burns
};

// How many sounds have names.
inline constexpr int32_t kSoundNames = 24;

// Returns a sound's name for a file of it, in small letters with an
// underscore between words, such as "mate_shriek", or "" for a number that
// isn't a sound's.
const char* soundLabel(SoundName name);

// What the sound hears of one frame of the game: what happened, and how
// things stand, copied out so that the sound keeps nothing of the flow's.
struct Hearing {
    std::vector<Event> events;    // what the run reported, in order
    std::vector<Moment> moments;  // what only the flow knew of, in order
    Phase phase = Phase::Title;   // the stage the run has reached
    bool held = false;   // whether the run is held, by the cards, the dev
                         // screen or the pause screen, so that no time
                         // passes in it
    Vec2 caver;          // where the caver is, from which every sound is
                         // placed left or right: fully on one side 260
                         // pixels away, across
    float health = 0.0f;     // the caver's health, for the heartbeat
    float maxHealth = 0.0f;  // the most health it can have
    float oil = 1.0f;    // how much of the lamp's oil is left: 1 as the run
                         // begins, falling evenly to 0 at 10:00
};

// Returns what the sound hears of the flow's last frame: its events, its
// moments and how things stand.
Hearing hearingOf(const Flow& flow);

// Makes the game's sound from what it hears, as "The Sound" in
// docs/DESIGN.md has it: each sound placed left or right by where it
// happens, no more than three of one starting together, and no more than
// 48 playing at once. The app holds the speakers' lock whenever it calls
// hear or setOn, as SDL does while it calls render from a thread of its
// own, so the calls never overlap.
class Sound {
public:
    // Makes the sound, on, with nothing heard yet. Two sounds made, given
    // the same hearings and asked for the same frames between them, make
    // the same samples, to the bit, however the frames are split between
    // calls to render.
    Sound();

    // Lets go of everything the sound is made from.
    ~Sound();

    // Can't be copied, since the speakers keep a pointer to it.
    Sound(const Sound&) = delete;
    // Can't be copied, since the speakers keep a pointer to it.
    Sound& operator=(const Sound&) = delete;

    // Hears one frame. The sounds its events and moments call for start
    // with the next frame rendered, and how things stand drives the
    // heartbeat, the lamp's hiss and the drone until the next hearing. The
    // moments SoundOff and SoundOn start nothing, and don't turn it off or
    // on, since setOn does that.
    void hear(const Hearing& hearing);

    // Turns the sound off or on. Off, it fades out within kFadeFrames and
    // then makes only silence, every sample 0, and what it hears starts
    // nothing, so turning it on again brings nothing back from while it
    // was off. Whether it's off is kept between sessions by the save, not
    // by the sound, so the app tells it.
    void setOn(bool on);

    // Says whether the sound is on.
    bool on() const;

    // Makes the next frames of sound, left and right taking turns, just as
    // the speakers get them, each sample from -1 to 1.
    void render(float* out, int32_t frames);

private:
    // Everything the sound is made from, kept out of this front so that
    // it can change without changing it.
    struct Mixer;
    std::unique_ptr<Mixer> mixer_;
};

// Makes one sound by itself, as it begins in a sound just made, with
// nothing else playing, in the middle, at its own loudness and pitch: the
// whole frames that many seconds hold, left and right taking turns, with
// its echo, or none for a number that isn't a sound's. It's for the sounds
// tool, which writes each sound to a file, and for the tests.
std::vector<float> soundAlone(SoundName name, float seconds);
