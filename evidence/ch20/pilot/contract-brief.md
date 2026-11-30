Write the contract for Chapter 20: the sound part, which plays the game's sounds and music from what happens in it. They're already made: John's Sound Engineer and Composer delivered them for the game's first build, and they're reused as they are, so the contract names each cue as its file is named.

First, copy what the sound needs into this repository, as they are: the sounds from `C:\LCPPBBG\WITH AI\game\assets\sounds` into `assets/sounds`, the music from `C:\LCPPBBG\WITH AI\game\assets\music` into `assets/music`, and SDL3_mixer 3.2.4's source, with its license, from `C:\LCPPBBG\WITH AI\game\third_party\SDL3_mixer` into `third_party/SDL3_mixer`. That folder is another repository, so read it and copy from it, and change nothing there. As before, write the contract only, with no code behind the headers.

Read `docs/DESIGN.md` and `docs/ARCHITECTURE.md` first, then the delivery notes in `C:\LCPPBBG\WITH AI\evidence\ch20`: `audio-delivery-001.md`, `audio-delivery-002.md`, `music-delivery-001.md` and `Wickdown-Music-Brief-001.md`, which say what each sound and each piece of music is for. Where they're silent, decide, and say so. Sound never changes a game, so nothing in the rules may know it exists.

Later chapters build on these names, so your contract must use them, in a new part, `src/sound`:
- `Cues.h`: every cue, named as its file is, with what plays it.
- `Sound.h`: what the screens tell to play, as they tell a Canvas what to draw, so that a test can hand a screen a Sound that keeps what it's asked to play, and check it with no speakers.
- `Mood.h`: how each place's ambience and music follow the Light: the shown Light in a fight, and the lamp's level elsewhere, with the melody joining at 7 Light.

Then write the tests, with no speakers: every cue has its file, a missing file stays silent, the mood follows the Light at each level, and the recording Sound keeps each request in order. Every earlier test must still pass, and `check.ps1` must stay as the standing orders say for a contract job.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
