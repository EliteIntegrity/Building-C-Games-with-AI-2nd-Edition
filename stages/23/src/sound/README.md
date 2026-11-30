# src/sound

## What It Does

The sound part, from Chapter 20, in the namespace `sound`. Every screen
plays its sounds through one Sound, the `sound::Sound` in `Sound.h`, as it
draws through the Canvas: it plays a cue once, and sets the mood that plays
beneath everything. The cues are in `Cues.h`, each named as its file is in
`assets/sounds`, with what plays it, and the mood, which follows the Light
the player sees, in `Mood.h`, with the music in `assets/music`. The game
hands a screen the real sound, `MixerSound`, in `MixerSound.h`, which plays
through SDL3_mixer, and a screen's test hands it the recording sound,
`RecordingSound` in `tests/contracts/RecordingSound.h`, which keeps each
request in order. The real sound can mix into memory, with no audio
device, so the tests play it there, and check what it played. All four
headers are shared headers, listed in `tests/SharedHeaders.cmake`, and hold
nothing from SDL. A missing sound stays silent, as a missing picture is a
labeled box. The sound part knows nothing about cards or the rules.

The real sound plays each one-shot on a track of its own, from a pool, so
the same cue can play over itself; each place's four layers on four tracks
that start and loop together, and never stop while their place plays, a
layer that joins or leaves only fading, so they stay in step; and each
ambience on its own track, so one can fade out as the next fades in. The
lamp's flicker waits between 2.5 and 6 seconds, from the Sound's own
random numbers, before each flicker, the first among them. The game hands
it the two volumes with `MixerSound::setVolumes()`.

SDL3_mixer 3.2.4 is built with the game, from its source in
`third_party/SDL3_mixer`, as a static library that this part links, by
`CMakeLists.txt` here, which sets its options: only its WAV and Ogg Vorbis
decoders, the second through stb_vorbis, which is in its source, and none
of its tests, examples or install. It's other people's code, so it keeps
its own warning level, `/W2`, and not our `/W4 /WX`. So the top
`CMakeLists.txt` builds C as well as C++, and the AddressSanitizer build
leaves `/RTC1` out of both. Configuring says which of its decoders are on:
"enabled: vorbis_stb wave".

## What It May Use

`platform`, SDL and SDL3_mixer. Only `MixerParts.h`, which only this part
includes, holds SDL3_mixer's types. It never draws with SDL, as the drawing
check holds it to.

## Where to Start Reading

`Sound.h`, what a screen plays through, then `Cues.h` and `Mood.h`, what it
plays. Then the real sound: `MixerSound.h`, `MixerSound.cpp`, and the
pieces behind it, `MixerParts.h` and `MixerParts.cpp`. `Mood.cpp` works out
what plays at each Light.

## Its Files

- `CMakeLists.txt`: the sound part's library, and SDL3_mixer's options.
- `Cues.h`: every cue, named as its file is. A shared header.
- `MixerParts.cpp`: the real sound's tracks, files, fades and flicker.
- `MixerParts.h`: the real sound's pieces, with SDL3_mixer's types.
- `MixerSound.cpp`: the real sound, through SDL3_mixer.
- `MixerSound.h`: the real sound. A shared header.
- `Mood.cpp`: what plays beneath everything at each Light.
- `Mood.h`: the mood, and how it follows the Light. A shared header.
- `Sound.h`: the Sound every screen plays through. A shared header.
