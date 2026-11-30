# My Review, Chapter 20

12 November 2026. The sound builder made the sound part and wired it through every screen, in a working copy of its own, while John's Sound Engineer and Composer made the sounds and the music.

## The One-Minute Look

- **Files:** 57 changed, adding about 880 lines and taking out about 340, and 15 new. The new ones are the sound part's own, the card table's and the run's choice of cues, the file that keeps the volumes, and the tests.
- **Contracts:** none changed, SDL3_mixer included.
- **Libraries:** none new, beyond SDL3_mixer, which the contract brought.
- **Tests:** none removed. About 55 lines in existing tests changed only to hand each screen a recording Sound. There are 421 test cases, 23 more than before: the contract's 5, and the builder's own.
- **Size:** the largest file it touched is `FightInput.cpp`, at 490 lines, so the next change there will have to split it.

## The Full Read

- **SDL3_mixer is built with the game,** as a static library, so there's no extra DLL. It's added before our warning flags, so our warnings-as-errors rules apply only to our own code, as the brief asked.
- **Each event sounds as the table plays it out.** A hit that Guard stops whole sounds as blocked, a hit on the caver as hurt, and a hit of 10 or more as heavy. Bleed taking health has its own sound, and the lamp goes up, down or out with the Light the table shows.
- **The four music layers start together,** under the mixer's lock, so they loop in step, and they fade as `Mood.h` says.
- **It checked what the tests can't reach.** A test has no speakers, so it ran the real Sound on SDL's disk driver, which writes the mix to a file, and measured it. The levels matched `Mood.h` on the title screen, at Light 2 and at Light 7, and with the volumes turned down.
- **It held sounds for their moment.** A fight's reward, its silver, waits until the table is left, so the coins don't sound over the fight's ending.
- **Its calls all stand:** full music on the title screen, Try a Fight's music by its enemy's zone, the boss's music only in the boss's fight, any healing outside a fight sounding as a rest, and volumes starting at 80 and 60 on a squared curve.

## What Went Back

Nothing.

## The Checks

The one command passed on all three presets in its working copy, with 421 test cases, and again on `main` after the merge, with 926,506 assertions.

## Later: Follow-up 1

Writing the Sound Engineer's second order, cue by cue, showed what this review had missed. `combat.blocked` played for both sides' Guard, so a player couldn't tell being safe from a blow wasted by ear. The caver's bracing also played for every enemy's guard. I added `combat.hit_blocked` to the contract, and sent the builder the follow-up in `followup-1.md`.

- **What came back:** three files changed. The table now chooses a stopped blow's cue by whose Guard stopped it, and plays the Guard cues for the caver alone.
- **Its tests can fail.** It ran its three new checks against the old code first, and all three failed. One of the table tests' own enemies hides behind Guard, loses it and is struck while it lasts, so every case is played out, not assumed.
- **One thing it raised:** an enemy's Guard from a trigger rather than a move, like the Deep Warden's as each turn starts, is now silent. I'm keeping it that way. A turn's start already has the lamp and the deal, and the Guard's number shows on the table.
- **Its line for `AGENTS.md`** went into the sound section, in the owner's own commit, `b1996cf`. While there, I rewrapped two of the build notes' lines that had grown past 80 characters, in `3e8ed6a`.

The follow-up is commit `ca44e0c`, on the sound branch, and `main` moved up to it. The one command passed on all three presets on `main`, with 422 test cases and 926,532 assertions.

## For the Book

- **A builder can test what the tests can't reach.** With no speakers, it recorded the mix to a file and measured it against the contract.
- **An interface you're handed makes a part testable.** Every screen is given its Sound, so the tests hand it one that only listens, and 55 test lines changed for that and nothing else.
- **Timing is part of the meaning.** Coins over a fight's last blow would say the wrong thing, so the builder held them back.
- **A review isn't the last look.** Nothing went back after the review, and the gap showed up only when the work had to be explained to the next department.
