# The Sound Engineer's Second Delivery, Chapter 20

12 November 2026. John's Sound Engineer delivered order `WD-AUDIO-002` as `Wickdown-Audio-Delivery-002-r01` on John's Desktop: the 35 sounds that, with the first batch's 22, make all 57. Its delivery notes and its listening sheet are kept word for word in `audio-delivery-002/`. The rest of the delivery, 304 MB of masters, stems, source, scenes and measurements, stays with the Sound Engineer, in its own copy in `C:\Sound Engineer\Wickdown\deliveries`.

## What Came Back

- **33 one-shots and two loops,** the ambiences of the flooded middle and the deep, each a recipe and a seed as before. They were rendered twice to prove they reproduce, and the first batch was rebuilt from its seeds with the new code, byte for byte the same.
- **One library, not two batches.** Where a new sound is the same thing as an old one, it's made from the same part. The lamp's voice is in the trim and the endings, the pick's steel in the wasted blow, and the worn card in every card sound.
- **The answers it was given, used.** It kept the masters where they were and pinned the first batch's seeds. It levelled the wasted blow 5 dB under the hit and 3 dB under the caver's own block, "which suits a blow wasted."
- **The ambiences fit under the music.** It read the Composer's twenty files from the game's music folder, as the order allowed, and opened nothing else of the game. Neither ambience holds anything under 90 Hz, where the music's base layers live. The middle has no river, since the river is the music's, and the deep has no rockfall. Their loops, 61 and 74 seconds, drift against the music's 67.2 and 64. It even chose the deep's loop so that its own falling stones stay clear of the music's rockfall at 36.5 seconds, the one moment the two meet every time a place begins.
- **Pairs that start together, checked together.** It checked the run's pairs that start at once, the coins with a card and the hurt with the trim, and none peaks above −9 dBTP.
- **Three choices left open, each a line to change.** The deep's drip is a tick high up and a landing far below, and the tick can go. `combat.lost` keeps the lamp's flame guttering as it rolls, which doesn't fit a fight lost in the Dark. And `status.shaken` suits the caver better than a creature. Each is for John's ears.
- **"Delivery is not acceptance,"** again. It has 30 scenes for John, and nobody has listened yet.

## My Check

- **`check_audio.py` passed:** all 35 cues present and named as `Cues.h` names them, each file's channels, length and loop as the order asks.
- **All 336 files match their checksums,** and every file matches the Sound Engineer's own copy.
- **The game's decoder agrees.** As the delivery asked, I confirmed the two loops through the game's own SDL3_mixer: 2,928,000 frames for the middle and 3,552,000 for the deep, the lengths it built.

## In the Game

The 35 files went into the game's `assets/sounds` on `main`, in commit `fef1740`. Every one of the 57 cues now has its sound, and nothing else is there. The one command passed on all three presets with them in.

## John Listens

John played the second batch in the art comparison's build, and wrote the next morning: "[...]" So the batch is accepted as delivered, and the three open choices stay as the Sound Engineer built them: the drip's tick, the lamp still lit as it rolls away, and Shaken's unsteady breath. Stage 20 was saved from `main` at `fef1740`, with all 57 sounds and all the music.

## For the Book

- **A second order goes faster when the first one's answers are in it.** The Sound Engineer asked three things in its first delivery, and all three came back answered. This time it asked only one: the decoder's lengths again, a line to check.
- **One department read another's work, and fitted itself to it.** The ambiences were made against the Composer's actual files, measured, not against a description.
- **Options beat guesses.** Where the direction left room, the Sound Engineer built one way, said so, and kept the other a line away.
