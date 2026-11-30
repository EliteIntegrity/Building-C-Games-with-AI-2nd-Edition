# The Sound

`src/sound` makes and mixes every sound from waves and noise, with the cave's echo, so there are no sound files. Each frame it hears what happened, from the run's events and the flow's moments, with how things stand, and when it's asked, it fills a buffer with samples. It uses no SDL, so a test or a tool can make sound with no speakers. The app's speakers, in `src/app/speakers.h`, ask it for samples from SDL's own thread.

## What It May Use

The flow, the rules and base. It doesn't link SDL.

## Its Front

`sound.h`, which is in the contract with the tests of what it promises, `tests/sound_front_tests.cpp`, so it changes only when a brief says so. It names each of the design's sounds as a `SoundName`, one recipe each. Each frame it hears a `Hearing`, gathered from the flow by `hearingOf`: the frame's events and moments, the run's stage, whether it's held, where the caver is, its health and how much oil is left. `hear` takes a frame's hearing, `render` fills a buffer with samples, `setOn` turns it off and on, and `soundAlone` makes one sound by itself, for the sounds tool. The save, not the sound, keeps whether it's off.

## Where to Start Reading

1. `sound.h`, the front, and `sound.cpp`, which hands each hearing to the soundscape and each request for samples to the mixing desk.
2. `scape.h` and `scape.cpp`, the soundscape, which decides what each frame starts.
3. `desk.h` and `desk.cpp`, the mixing desk, which plays it.
4. Then `recipes.h` for what each sound is made of, `synth.h` for the voices and the echo, and `bed.h` for what plays under them.

## Its Files

- `sound.h` and `sound.cpp`: the front, the sounds' names, what the sound hears of the flow, and the sound itself.
- `scape.h` and `scape.cpp`: the soundscape. Events and moments start sounds, each panned by where it happens, fully to one side at 260 pixels, and how things stand drives the heartbeat below 30% health, the lamp's hiss and sputters, and the drone. It keeps its own random numbers, so nothing heard can change a run.
- `desk.h` and `desk.cpp`: the mixing desk, every voice playing in the order it started, the bed, the echo, the master's loudness, a limiter that never lets the mix go over 0.89, and the fade when the sound is turned off or on.
- `recipes.h` and `recipes.cpp`: each named sound's recipe, from the prototype's where it had one, with the pick's whoosh exactly as it was there.
- `synth.h` and `synth.cpp`: the synth, from the prototype: a voice is one wave and some noise, shaped and filtered, and the cave's echo rings after them.
- `bed.h` and `bed.cpp`: the bed under every sound, the cave's drone and the lamp's steady hiss, which play on without being started.

The names in the part's own headers are in the namespace `synth`, the sound's own.

## Working on It

- **The same hearings make the same samples,** to the bit, however the frames are split between calls, since SDL asks for different numbers of frames on different machines. A voice keeps its own noise for that reason.
- **A run held** by the cards, the dev screen or the pause screen is heard as held: the heartbeat and the lamp's sputters wait, while the drone and the hiss go on.
- **Its loops over samples work on local copies of their state,** since Debug and AddressSanitizer builds are slow at reading fields, so keep them that way.
- **What's chosen where the design was silent,** such as how Hot Wick's sizzle is thinned out and the cap of 64 voices, is decision 22 in `docs/DECISIONS.md`.
- **Drips and the glowcap's heal are silent** until the rules report them, though their recipes are ready. The sound never makes drips up, since the ripples the look draws must be the same drips.
- **To hear the sounds without playing,** run the sounds tool from a build's folder, as `out\build\windows-debug\sounds.exe`. It writes each sound alone to a WAV file, with a minute of the cave's ambience and a busy minute of seed 7, into a `sounds` folder beside it, or into the folder named after it. It's built in Debug and Release, not in `windows-asan`.

## Its Tests

- `tests/sound_front_tests.cpp`, in the contract: every sound the design's table lists has a name, each plays by itself, the same hearings make the same samples, a sound turned off makes silence, and what it hears of a frame is the flow's own.
- `tests/sound_recipe_tests.cpp`, the sound's own: the pick's whoosh is still the prototype's, pinned sample for sample by three fingerprints where the math library gives the sines and powers it was taken with, as Microsoft's does, and on any build, Node's too, by how loud each eighth of it is, to a ten-thousandth; every sound plays, isn't silent and doesn't clip; Hot Wick's sizzle is thinned out; no more than three of one sound start together and no more than 48 play at once; the heartbeat keeps time; a busy stretch of play never clips; and a paused run is heard as held.
- Whether the mix sounds right is left to people, with the sounds tool's files.
