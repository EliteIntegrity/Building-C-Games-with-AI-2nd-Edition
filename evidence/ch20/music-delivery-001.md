# The Composer's First Delivery, Chapter 20

12 November 2026. John's Composer delivered the upper caves' music as a test of the direction, as Music Brief 001 asked, in the folder `Wickdown-Music-Delivery-001` on John's Desktop. The other four pieces followed that afternoon, in the same folder. Both of its notes are kept word for word: the first as `music-delivery-001/NOTE_upper_only.md`, the name the Composer gave it, and the last as `NOTE.md`. The masters stay with the Composer, in `C:\Claude Compose\Wickdown\Delivery-001`, since they're 265 MB of FLAC that the game doesn't need.

## What Came Back

- **One piece in four layers,** for the upper caves: 75 beats a minute in 5/4, in D Dorian, a 64-second loop.
- **Each layer is what the brief asked for.** The base is the cave holding its breath, the pulse a pick sounding the rock, the harmony the lamp's warmth, and the melody a low clarinet as the reward for good Light.
- **The levels were measured at each Light,** from −39.1 LUFS in the Dark to −17.0 with all four layers. The stems sum exactly to the full mix.
- **Its sources are listed.** Ten of Ableton Live's own instruments are named, and everything else was synthesized in code, with no samples and nothing taken from other music.
- **It asked John five things to listen for:** the seam, a far horn that the clarinet answers only in good Light, the Dark's breathing, the pick taps in the Dim, and the clarinet's place.

## My Check

- **Every file is as the contract names it:** `music/upper/base.ogg`, `pulse.ogg`, `harmony.ogg` and `melody.ogg`.
- **All four are Ogg Vorbis, stereo, at 48 kHz, and exactly 3,072,000 samples long,** which is 64.000 seconds. I read that from each file's own header and last page, so the four layers loop in step.

## The File Size

The brief asked for all twenty files to come in under about 8 MB, for the browser. The Composer measured it instead of trying to squeeze: the upper caves' four files are 3.4 MB at quality 4, so twenty would be about 17 MB. It set out three ways forward. It could keep quality 4, drop to quality 0, which would smear the reverb and the harp, or switch to Ogg Opus.

John found its explanation reasonable and asked me for a nod. I agreed to quality 4 and about 17 MB:

- **The 8 MB was my guess,** made before anyone had measured a 64-second stereo loop.
- **Opus would need three more libraries,** libopus, libopusfile and libogg, which the game's SDL3_mixer build deliberately leaves out. That's more downloads for the reader, for a saving that matters only in the browser.
- **The browser can load each zone's music when the caver gets there,** in Part 4, so the first download stays small. On Windows, 17 MB is nothing.

## In the Game

The four files went into the game's `assets/music/upper`, in commit `b2073be`, with sounds, music and pictures now stored as binary. A Release build with them is on John's Desktop as "Wickdown to play (music test)".

Before handing it over, I checked that the music plays. SDL can write everything a game plays to a file, so I started the build that way and began a New Expedition. The title screen was silent, since its music hasn't arrived. As the map at the top of the cave came up, the upper caves' music faded in, and it settled at about -37 dBFS, as the music's starting volume of 60 should give. I can measure that it plays, though not how it sounds.

## John's Answer

John played the music test and answered the Composer's five questions, on the seam, the far horn, the Dark's breathing, the pick taps and the clarinet, in one line: "[...]" So the upper caves' piece stands as it is, and the Composer makes the other four, at quality 4.

## The Other Four Pieces

The Composer then made the title, the middle, the deep and the boss.

- **One call runs through all five.** The brief didn't ask for it. The lost expedition has a call of four notes, and every piece's melody opens with it, in that piece's key, so the call sinks through the keys as the caver goes down. In the three zones, it's also heard far off near each loop's end, three notes and then nothing. In full lamplight, the melody answers with all four.
- **Each place has its own piece.** The title is in 3/4, wonder turning to unease. The middle is an underground river in 6/8, and the deep a low brass chorale under a solo horn. The Unlit's fight runs at 90 beats a minute, and its base is the Unlit itself, two low tones beating against each other like breath.
- **The boss's Dark is louder on purpose.** When the Unlit smothers the lamp, the music falls about 16 dB, into something still there, not into near-silence, so the base can carry the dread as the brief asked.
- **The levels match.** With all four layers playing, every piece measures −17.0 LUFS.
- **The note's section on size still says the question is open,** though John had settled it after the first piece. It gives the real total, 18.9 MB.

## My Check, Again

- **`check_audio.py` passed.** All twenty files are Ogg Vorbis, stereo at 48 kHz, and each place's four layers are exactly the same length: the title 76.8 seconds, the middle 67.2 and the others 64.0.
- **The game's own decoder agrees.** A small program loaded each file through SDL3_mixer as the game does, and it reported the same lengths for all twenty.
- **The Desktop's folder is a copy.** Every one of its 46 files matches the Composer's own copy in `C:\Claude Compose`.
- **The size costs little memory.** The game streams its music as it plays, and loads only the current place's.

The four pieces went into `assets/music` in commit `13b3987`. The upper caves' files were already there, unchanged. `docs/DECISIONS.md` now gives the music's real size, 18.9 MB, where it had said about 17.

A Release build with all five pieces replaced the sound test on John's Desktop, as "Wickdown to play (all the music)". Its note says how to reach each piece quickly, through Try a Fight, and passes on the Composer's questions about the middle, the deep and the boss. I started a copy of it on SDL's disk driver: the title's music faded in over two seconds and settled at about −28 dBFS, as the full mix at the music's starting volume of 60 should.

## John Listens to All Five

John, 12 November 2026: "[...] The different pieces are distinctive yet coordinated. No glitches or alien sounds detected. They all loop and I like them."

He had listened for one more thing. The Composer had been recording on the computer the rest of us share, so a stray sound from the game could have reached the music. None had.

Then John played the build with all five pieces, and answered the Composer's three questions about how they sound in the game:

- **The middle's water clock in the Dim,** tension or too busy: "[...]".
- **The deep's rockfall in the Dark,** an event or a distraction: "[...]".
- **The Unlit's fight,** with the music falling to its base when the lamp is smothered, the pick strikes and the trumpets: "[...]".

In his words: "[...]" So the music stands as it was delivered, and nothing goes back to the Composer.

The Composer also had an idea for the title screen. Its stems work like the others, so the screen could open in the Dark and light the lamp layer by layer. That belongs with the look, in Chapter 21, and John said yes to it.

## For the Book

- **The best thing a department brings may be what the brief didn't ask for.** The call running through all five pieces was the Composer's own idea, and it's what makes them "[...]"
- **Some questions only the game can answer.** The Composer asked three things about the music in play. The build's note carried them to John, who answered them as he played.
- **A supplier's note isn't the decision log.** The last note still calls the file size open. The decision lives in the game's `docs/DECISIONS.md`, where it was corrected when the real total came in.
- **A department that pushes back with numbers is worth more than one that obeys.** The Composer could have met the budget by spoiling the music. It measured, laid out three choices, and let John decide.
- **A brief's numbers are guesses until someone measures them.** Mine was off by half, and the right response was to say so, not to defend it.
- **Check what can be checked, and leave taste to the listener.** I can't hear the music. I could prove the four layers loop in step, and John's ears do the rest, in the game rather than in a player, as he said: "[...]"
