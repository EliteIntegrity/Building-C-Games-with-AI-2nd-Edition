# The Sound Engineer's First Delivery, Chapter 20

12 November 2026. John's Sound Engineer delivered order `WD-AUDIO-001` as `Wickdown-Audio-Delivery-001-r01` on John's Desktop: the 22 sounds of the audition batch. Its delivery notes and its listening sheet are kept word for word in `audio-delivery-001/`. The rest of the delivery, 144 MB of masters, stems, source, scenes and measurements, stays with the Sound Engineer, in its own copy in `C:\Sound Engineer\Wickdown\deliveries`.

## What Came Back

- **The 22 sounds the order asked for:** twenty mono one-shots as 16-bit WAV, and two loops as Ogg Vorbis, the lamp's mono hiss and the upper caves' stereo ambience.
- **Every one is a recipe and a seed.** Each was rendered twice to prove it reproduces byte for byte, and the source snapshot rebuilt the whole delivery on its own. There are no recordings, samples or generative-audio models, and `provenance.csv` traces every file layer by layer.
- **Its choices were disclosed, as the order asked.** It kept the loops' 24-bit masters in `masters/` rather than beside the Ogg files, so the `runtime/` folder holds only what the game loads, and offered to move them. It encoded the loops at quality 5, and made the Ogg files repeatable by fixing their serial numbers.
- **The levels are a plan.** It ran from the card being dealt, at −35.5 LUFS, to the heavy hit, at −17, with the interface quietest, the cards and the lamp modest, and the blows loudest, as the brief asked.
- **The blows were built to sit under their ceilings.** Each is a contact, a crack and a dull body, so a hit reads as a blow and not a report. The caver's hurt has a breath in it, filtered air with no pitch, so there's no voice.
- **Nineteen scenes for John to hear,** pre-rendered at the game's own timings: the swing then the hit, the lunge then the blow, a hand dealt, the lamp's life and a busy moment. A browser playing separate files can't place them that precisely.
- **It said plainly that nobody has listened.** It can't hear, so it worked from measurements and pictures over eight rounds and 86 candidates. Its own heading: "Delivery is not acceptance."

## My Check

- **`check_audio.py` passed:** all 22 cues present and named as `Cues.h` names them, 48 kHz throughout, and every file's channels, length and loop as its line in the order asks.
- **All 205 files match their checksums.**
- **The game's decoder agrees with the masters.** The Sound Engineer checked its loops with three decoders, but couldn't test the game's, and asked Wickdown to confirm that it reads 1,536,000 frames for the hiss and 3,456,000 for the ambience. A small program loading them through the game's own SDL3_mixer reported exactly those numbers.
- **A busy moment leaves room.** The worst pile-up the brief describes peaks at −1.4 dBTP with every volume at full, and the game starts with the effects at 80 and the music at 60.

## In the Game

The 22 files went into the game's `assets/sounds`, as they stand, in commit `afa69ed`. A Release build with the sounds and the upper caves' music is on John's Desktop as "Wickdown to play (sound test)".

I recorded what the game played as I began an expedition, entered the first fight and ended its first turn. There was a click as New Expedition was pressed, then the steps and the hand dealt, then the music and the ambience under it all. The loudest moment came as the enemies struck, a Cave Cricket and a Wick Moth. Nothing came near clipping: the whole recording peaks at −8 dBFS. I can measure that every sound plays, and when. Whether it's right is for John's ears, as the delivery itself says.

## John Listens

John couldn't listen at first, because the Composer was recording on the same computer. Once the music was finished, he played the sound test with the new sounds. In his words: "Played the game with sound. Blows my mind how an AI can deduce a sound without hearing it. Shuffle is strong, wick and hit are good. UI clicks are fine. [...]"

So the first batch stands as delivered, with no corrections. His saves from the sound test and the music test are kept in `listening-saves/`. The second order, `WD-AUDIO-002`, quotes him to the Sound Engineer, as `audio-order-002.md` tells.

## For the Book

- **A department that can't hear builds for the one who can.** It made scenes, a listening page and a sheet with a line for each sound, so John's ears go where they matter.
- **A good supplier says what it couldn't check.** It asked the client to confirm the game's decoder, and the client could, in one small program.
- **Delivery is not acceptance.** The checks prove the files are what was ordered. Only listening, in the game, says they're right.
