# Wickstand: Decisions

Each entry says what was decided and why. New entries go at the end, with the next number. When a decision changes, add a new entry that says which one it replaces, and mark the old one "Replaced by" that number, rather than rewriting it. What the decisions add up to is in `docs/ARCHITECTURE.md`.

## 1. Start Again from `main`

*November 19, 2026*

**Decided:** The real game starts again from `main`. The `prototype` branch is kept only to look at, and it's never merged. The pieces that worked come over by copying, as listed under "From the Prototype" in `docs/ARCHITECTURE.md`: the vector math and random numbers, the pictures drawn by code, the sound's voices, echo and recipes, and the way it draws.

**Why:** The prototype was written to find out whether the game was fun, not to last, and it showed where its shape would hurt:

- One `Game` class of about 1,950 lines held the rules, the effects, the menus, the words and the card layout. Every job had to load all of it, and any two jobs would edit the same file.
- The look leaked into the rules. The rules moved the particles, footprints, shake and banners, using the same random stream that flung the sparks, so adding a puff of dust changed where sparks landed. The lamp's flicker, timed by a clock that also ran on the title screen, fed the light's reach, so time spent on the title changed the run.
- Each update advanced the game by the frame's length, so a run played a little differently at different frame rates, and no run could be replayed.
- To measure where the caver's damage came from, the design session had to copy `game.cpp` and add counters to it.
- The balance numbers sat inside function bodies all through `game.cpp`, and there were no tests.

## 2. Seven Parts, with Dependencies One Way

*November 19, 2026*

**Decided:** The code is seven parts: base, rules, flow, art, look, sound and app. Each is a folder under `src` and a static library, and each may use only the parts listed for it in `docs/ARCHITECTURE.md`. Only the app and the look may use SDL. The flow takes commands such as Confirm and Pause, never keys.

**Why:** A part small enough to read in one go lets an AI instance work on it without loading the rest, and it keeps two instances out of each other's files. Parts without SDL can be tested without a window or speakers. Linking SDL only where it's allowed makes the build refuse an SDL include anywhere else, and a test catches any other include that crosses the table, so the borders hold without anyone having to remember them.

## 3. The Rules Report What Happened as Events

*November 19, 2026*

**Decided:** Each step of the rules adds plain structs to a list of events: a swing, a hit, a death, the caver hurt and by what, a bat's tell and swoop, a ring, a spark, a level, the oil, a drip, the fall and the win. The other parts read the world to see how things are, and the events to learn what happened. The rules never call out to them.

**Why:** The sound, the look, the bot, the balance tool and the tests all need to know what happened, and none of them should have to change the rules to find out. The design session had to copy `game.cpp` and add counters to it to measure where damage came from. With events, the balance tool counts from outside.

## 4. Fixed Steps of 1/120 Second

*November 19, 2026*

**Decided:** The rules advance in fixed steps of 1/120 second, never by the length of a frame. The flow runs as many steps as are due each frame, and it drops the time that passes while the run is held.

**Why:** A run must repeat exactly from its seed and inputs, whatever the screen, because the bot, the tests and bug reports all rely on it. Steps as long as each frame made the prototype play a little differently at different frame rates. At 1/120 second, the steps fall evenly across the frames of 60, 120 and 240 Hz screens. If motion judders on a 144 Hz screen, the look can blend the last two steps.

## 5. The Same Run on Every Build

*November 19, 2026*

**Decided:** A run's record replays exactly on every build of the same version, on Windows and in the browser alike, as Wickdown's runs do. A record holds the game's version, the seed and every call made on the run. For that to hold, the rules and base's math keep the habits listed under "The Same Run on Every Build" in `docs/ARCHITECTURE.md`:

- fractions get only plain arithmetic and `<cmath>`'s exact functions, with sine, cosine, arctangent and exponential from base's own versions;
- no two random draws share a statement;
- no unordered containers or random distributions from `std`, sorts break ties by id, and whole numbers have fixed sizes where size matters;
- steering reaches the rules as whole numbers;
- neither compiler fuses a multiply and an add, or uses fast math.

**Why:** One record is then a bug report on either build. Keeping runs the same within one build only would save little. The habits cost about 100 lines of math in base and some care as the rules are written. Finding every `std::sin` and every double draw in 2,500 lines of rules after the browser build shows a difference would cost far more. The stored records the tests need also prove, on any build, that a job that shouldn't change play didn't. The look and the sound never feed back into a run, so they're free to use `<cmath>`.

## 6. A Random Stream for Each Use

*November 19, 2026*

**Decided:** Each run makes separate random streams from its seed: one for the chamber's layout, one for play and one for drips. The look and the sound keep streams of their own. The rules decide the drips, from their stream, and report them as events.

**Why:** In the prototype, the effects and the sparks shared a stream, so a new puff of dust moved where sparks landed. With a stream for each use, changing the layout never reshuffles the spawns, and nothing drawn or heard can change how a run plays. A drip belongs to both the look and the sound, which never talk to each other, so the rules decide it, and the ripple you see and the plink you hear are the same drip.

## 7. Creatures React to the Lamp's Steady Reach

*November 19, 2026*

**Decided:** The light the rules know is the lamp's steady reach: its fall over the run, the upgrades and oil, the flare, the dip when the caver is hurt, and the changes at a run's start and end. The flicker and the stalagmites' shadows are only drawn, so a crawler in a shadow still creeps as if it were lit.

**Why:** The prototype played this way, and it keeps the rules simple. The flicker is a few percent either way, too small to matter to play, and leaving it out keeps the rules from depending on anything the look does. If shadows should count one day, the check goes in the rules' lamp file and nothing else changes.

## 8. What Exists Only on Screen Stays in the Look

*November 19, 2026*

**Decided:** The look owns everything that never affects play: the particles, floor marks, flashes, shake, red edges, trailing health, banners and notes; what it remembers about each creature by its id; and the floor dressing, made from the chamber's seed. Every creature keeps one id for life so that the look can do this.

**Why:** In the prototype, the rules moved all of these, which made the rules bigger and let the look disturb them. Kept in the look, these things can change freely without any risk to play, and an instance working on the look never needs to open the rules.

## 9. Every Number in `tuning.h`

*November 19, 2026*

**Decided:** Every number the design gives lives in one struct in `src/rules/tuning.h`, whose defaults are the design's values, each next to the design's words. The rules take their numbers from it, never from figures written into their own code.

**Why:** In the prototype, the numbers sat inside function bodies, so checking them against the design meant reading all of `game.cpp`. In one place, they can be checked at a glance, and the balance runs change only that file. Because it's a struct rather than constants, the balance tool can run with changed copies side by side, without a rebuild.

## 10. Every Word in `words.h`

*November 19, 2026*

**Decided:** Every word the player reads, including each upgrade's name and card sentence, lives in `src/look/words.h`. The rules hold no English.

**Why:** One test can then check that every word uses only the font's characters and fits its place, a check the design session did by hand. Anyone changing the wording finds it all in one file, and the rules stay free of it.

## 11. Tests Use doctest

*November 19, 2026*

**Decided:** The tests use doctest 2.5.3, copied unchanged with its license into `third_party/doctest`.

**Why:** Wickdown's tests use it, so tests are written one way across both games. It's a single header under the MIT license, and nothing has to be downloaded or installed to build with it.

## 12. A Frame Runs at Most a Quarter of a Second's Steps

*November 19, 2026*

**Decided:** In any one frame, the flow runs no more than a quarter of a second's steps, which is 30 of them. Time beyond that is dropped, just as time is while the run is held. This adds to decision 4 rather than replacing it.

**Why:** A frame can come long after the one before, such as after a stop at a breakpoint. Catching all that time up at once would throw the run seconds ahead in a single frame. And if a slow build ever took longer to run its steps than the time they stand for, each frame would owe more steps than the last, and the game would grind to a halt instead of catching up. With the cap, a stall only pauses the run, and a slow build plays in slow motion. A quarter of a second is far longer than any frame in normal play, so nothing else changes. Records are untouched too, since they hold the steps that ran, not the time behind them.

## 13. The Bats' 160-Pixel Limit Wins over the Light's Edge

*November 20, 2026*

**Decided:** A Drip Bat circles 10 to 40 pixels beyond the light's edge, but never more than 160 pixels from the caver, and where the two disagree, the 160 pixels win. The near edge of a bat's circle is the lesser of 10 pixels past the light's edge and 160 pixels from the caver, and its far edge the lesser of 40 pixels past it and 160 (`circleMost` in `src/rules/tuning.h`), as "A bat's circle" in `src/rules/systems.h` sets out. So while the light reaches 150 pixels, at the start of a run, the bats circle 160 pixels out, only 10 past its edge. And once Bright Lamp, the lost cavers' oil or a new level's flare makes it reach farther, they circle 160 pixels out inside the light, rather than at its edge.

**Why:** A bat the player can't see can't be dodged. The view is 640 by 360 pixels, so its top and bottom edges are only 180 pixels from the caver, and a light can reach 330 pixels. A bat circling at the edge of that light would be off the screen, and its tell, the player's only warning of its swoop, would go unseen. The design promises that a circling bat is "always on the screen" and that every swoop can be dodged, and the limit keeps both promises. It costs the bats their place at the light's edge, and it means a brighter lamp keeps them no farther off than 160 pixels, so Bright Lamp's help against the bats stops there.

## 14. Late in a Run, the Bats Queue for Their Turns

*November 20, 2026*

**Decided:** Only one bat at a time takes its turn, its tell and its swoop. When more bats' waits are over than turns can come, they queue: the next turn goes to a bat whose mate has died, then to the one whose wait ran out longest ago, then to the one with the lowest id, as `moveBats` in `src/rules/systems.h` sets out. So late in a run, with six or eight bats out, a bat circles for longer than the design's 2 to 4 seconds between its own swoops. The balance runs will judge whether that's right, and whether `mostBats`, the circling wait or the tell should change.

**Why:** The design asks for two things that can't both hold once many bats are out: "Only one bat is in its tell or its swoop at a time", and "Each one circles for 2 to 4 seconds between its own swoops." A turn takes about a second, and a bat's whole round of waiting, telling, swooping, fluttering and climbing back takes about six, so eight bats want more turns than one at a time can give. One at a time keeps every swoop readable and dodgeable, so it wins, and the bat that has waited longest goes first, so that none waits forever. In a probe of whole runs in which the bats couldn't be felled, a bat waited up to about 4 seconds longer than its own wait with six out, and up to about 7 with eight. That may suit the last minutes, or it may make the bats too slow to matter then. Only the balance runs can tell.

## 15. What a Machine Can Check in the Standing Orders, It Checks

*November 20, 2026*

**Decided:** Each rule in `AGENTS.md` that a machine can check is a check that CTest runs beside the tests: no line of code over 80 characters and no file over 500 lines; every file of tests built into the test program; and the contract's files as last committed, each against the hash of its text in `tests/contract.txt`, so that a change to one stands out in the diff as a change to that list. Each check also runs on planted faults, to show that it finds them, and on nothing, to show that it fails rather than pass. A third preset, `windows-asan`, builds the tests with AddressSanitizer and runs them. One command, `check.cmd`, builds every preset and runs every check, and stops at the first step that fails, and a job isn't done until it passes. The look, the flow's tests and the contract's two long files of tests, the bats' and the chamber's, were split to fit the 500 lines, with every test moved unchanged. Changing the contract that far, and no further, had leave of its own, and the split files' lines in `tests/contract.txt` changed with them, so the check of sizes lets no file off.

**Why:** A rule kept only in a file is only as good as everyone's memory of it. Four files had grown past 500 lines, two of them in the contract, and the check of borders, given a folder by a path that wasn't full, read no file at all and passed. A check that passes on nothing is telling a lie, and so is a run of the tests after a failed build, which tests the last build that worked. AddressSanitizer catches the reads past the end of an array and the uses of freed memory that a test can pass over without noticing.

## 16. The Dev Screen's Commands Are Calls on the Run

*November 20, 2026*

**Decided:** The dev screen's three commands, which set the caver's health, give it a level of any upgrade and skip the clock ahead to a time, are calls on the run, `setHealth`, `giveUpgrade` and `skipTo` in `src/rules/run.h`, each given a whole number. The record keeps each as a line of its own, such as `skip 150`, and a replay makes it again. They act only while the run is being played and no offer waits, and at other times change nothing but the record, as a choice with no offer waiting does. A gift raises an upgrade a level as its card would, Stout Heart's and Field Dressing's healing and all, but pays for no level, makes the caver no safer, and gives nothing past an upgrade's most levels. A skip sets the clock a step short of its time, and the lamp's reach afresh for it, so that the next step of play is the one that reaches the time, and whatever comes then comes, as the first ring does at 2:30. Nothing due in the time skipped comes, so a skip past a ring's time loses that ring. The game's version stays 0.4.0, since no record made before plays differently, and a build from before these calls reads a record that holds one as no record at all, rather than as another run.

**Why:** A bug found in play shrinks to a seed and a record only if the record holds everything that made the run. A dev screen that changed the world behind the run's back would leave a record that replays to some other run. Whole numbers keep the record exact, as they do the steering. Holding the commands to play keeps each one simple, acting on a world that's being played. A skip that set the clock to the time itself would step past it, since a step moves the clock on first, and what comes at a time, such as a ring, comes in the step that reaches it. And a skip that left the reach as it was would bring the next step's creatures out at the old edge of the light.

## 17. The Dev Screen Saves Records Beside the Game

*November 20, 2026*

**Replaced by 19.**

**Decided:** The dev screen saves the record so far in a folder named `records` beside the game's program, under a name of its seed and the steps it holds, such as `seed-7-step-18001.txt`. The app saves it before the run moves on, so that it holds the run the dev screen showed. The dev screen is in every build for now.

**Why:** The dev screen is for us, and beside the program a record sits with the replay tool, in the build's own folder, which git ignores. A test can save a file there too without writing anywhere outside the game's folder. SDL's folder for the user's files, where the save will go, is for what a player keeps. The name says which run a record is of and how far it goes, so two saved from one run never clash.

## 18. The Replay Tool Counts Seconds by the Record's Steps

*November 20, 2026*

**Decided:** The replay tool, `tools/replay.cpp`, prints the fingerprint a record's run reaches, written as a stored fingerprint is, or the fingerprint after every 120 of the record's steps, with the steps and the run's clock beside it, and again once the last call is made. CTest replays every golden run with it, as the check `replay`.

**Why:** Two replays of one record make the same calls in the same order, so after each 120 steps they should stand alike, and the first line where they differ is the second they part. The run's clock is no measure of that, since it stops on the title and while the run is held, and jumps at a skip. And a fingerprint written just as a `.fingerprint` file holds it can be compared with a stored one by eye, or saved as one.

## 19. A Saved Record Is Named by Its Calls Too

*November 20, 2026*

**Decided:** This replaces 17. The dev screen saves the record so far in a folder named `records` beside the game's program, under a name of its seed, the steps it holds and the calls it holds, one to a line, such as `seed-7-step-18001-call-240.txt`. The app saves it before the run moves on, so that it holds the run the dev screen showed. The dev screen is in every build for now.

**Why:** The run is held while the dev screen is up, so under 17's name of the seed and steps alone, two saves with a command between them, or a card chosen, fell on one step and took one name, and the second overwrote the first without a word, though 17 promised that two saved from one run never clash. Every call made on a run adds to the steps its record holds or to its calls, a row of identical steps being one call, and neither count ever falls. So two records saved from one run share a name only when they're the same record. The rest of 17's reasons stand. Beside the program, a record sits with the replay tool, in the build's own folder, which git ignores, and a test can save a file there too without writing anywhere outside the game's folder. SDL's folder for the user's files, where the save will go, is for what a player keeps.

## 20. The Sound's and the Art's Fronts Are Fixed Before Their Builders Start

*November 26, 2026*

**Decided:** Before one builder works on the look and another on the sound, each in a working copy of its own, the fronts they build behind, `src/sound/sound.h` and `src/art/art.h`, are written down and put in the contract, with the tests of what each promises, `tests/sound_front_tests.cpp` and `tests/art_front_tests.cpp`. Where the design was silent, these were chosen:

- **The sound's names** are the design's table row by row, a row of two sounds, such as a bat's shriek and its mate's, getting two names, and the three under it all: the drip, the drone and the lamp's hiss. A sound that varies, such as the squelch, deeper for an elder, or the chime, climbing its scale, is one name, varied as it's played.
- **What the sound hears** of a frame is a `Hearing`, copied out of the flow: the events and the moments, the run's stage, whether it's held, where the caver is, its health and most health, and how much oil is left, falling evenly over the ten minutes. The sound keeps nothing of the flow's, so the app can hand it a frame under the speakers' lock and let go.
- **The same hearings make the same samples, to the bit, however the frames are split between calls,** since SDL asks for different numbers of frames on different machines. Every sample is from -1 to 1.
- **Turned off, the sound fades to silence within a tenth of a second,** every sample then 0, and what it hears while off starts nothing, so turning it on again brings back no burst of what happened meanwhile. The sound's switch is `setOn`, which the app calls. The moments SoundOff and SoundOn are for the look's note at the foot, and whether the sound is off is the save's to keep, not the sound's.
- **The sound and the art are each behind a front that can't change,** so the sound keeps everything it's made from behind a pointer, and the art is plain functions, so that their builders add what they need without touching either front.
- **The art's pictures** are those the architecture lists for it, as the prototype had them, with the shapes the look draws the rest from: a disc, a ring, two glows and the vignette. The caver, the creatures, the stalagmites and the floor's dressing are drawn by the look from the shapes, as the prototype drew them. Each picture is drawn at any size the look asks for, from 1 to 1,024 pixels a side, and at 8 pixels or more a side it shows something.
- **The font** has the prototype's characters, a small letter is drawn as its capital, and a character it lacks as a question mark. Each letter's edge is the letter grown by a pixel each way, corners too.
- **The flow's moments** are `Moment`s in `flow.h`, and the flow notes a card moved and a card taken today. Pausing and the M key have no screen or key behind them yet, so their moments wait for them, and so does the save.

Today the sound is silent and every picture a plain white box. The app opens the speakers and hands the sound each frame, and the look makes every picture into a texture as it starts, at the prototype's sizes for now, though it draws none of them yet. So the game looks and sounds as it did, and no golden run's fingerprint changed.

**Why:** Two builders working at once, each in a copy of its own, can't agree on what they share as they go. Written down first, with tests that pin it, the sound's builder writes a recipe for each name and the look's builder draws a picture for each, and neither can drift from what the other, the app and the tests rely on. The tests can check only what needs no speakers and no screen, so whether each sound and picture is right is left to people, as before.

## 21. The Save Survives the Game Changing

*November 26, 2026*

**Decided:** The save, in `src/flow/save.h`, keeps the best time, the runs won and whether the sound is off, as five lines of text: a heading, the game's version, the best time in whole seconds, the runs won, and `sound on` or `sound off`. The flow holds it and tallies a run that ends by a fall or a win in it once: a run is "A new best!" only if it lasted longer than the best, in the whole seconds the results show, and a win adds one to the runs won. The app keeps it in SDL's folder for the user's files, `SDL_GetPrefPath("Wickstand", "Wickstand")`, and writes it in any frame it changes, through a file beside it and a rename. This completes what decision 20 left waiting.

- **A save of this version** must be exactly what this version writes, so a missing, repeated or unknown line counts as damage.
- **An older version's save** keeps every line it can read, drops the rest, and fills any gap as a fresh save has it.
- **A newer version's save** isn't read, since this version can't know what its lines mean. Versions are compared number by number, so 0.10.0 is newer than 0.4.0.
- **A newer or damaged save is set aside,** renamed beside it as `save-newer.txt` or `save-damaged.txt`, or with a number if that's taken, rather than overwritten, and the game starts fresh. Why goes in the log only, for now, not on the title. A save that can't be read or set aside is left alone, and nothing is saved that session. Whatever the file holds, the game starts.
- **Runs that used the dev screen count toward the save** while the dev screen is ours, so a skip to 9:45 can bring a win.
- **The folder's two names,** the maker's and the game's, stay "Wickstand" and "Wickstand", and mustn't change once the game ships, or players lose their saves.
- **Pausing:** while a run is under way, Esc or P pauses it, even with the cards up, and the cards come back as they were. On the pause screen, Enter or P goes on, R starts again in a new chamber, and Esc quits, but not in the browser. R notes no going on, and a run started again ended in no fall or win, so it isn't tallied. On the title and after a run has ended, Esc quits, as before. The run pauses itself when the window loses focus.
- **M** turns the sound off or on from any screen but the dev screen, and the save keeps which. M no longer lights the lamp on the title.
- **`--save-folder <folder>`** on the command line keeps the save elsewhere, so that the tests never touch the player's.

**Why:** A save that a later version of the game can't read, or that stops the game starting, costs a player more than the best time it holds. Naming the version lets a later version read an older save for all it can keep, and refuse a newer one rather than guess. Setting a bad save aside rather than overwriting it keeps whatever was in it, for a bug report. Writing through a file beside it means a crash part-way leaves the old save whole. Whole seconds are what the results show, so a run is a new best only when the player can see that it was. Pausing over the cards lets a player leave the game at any moment, and Esc in play pausing rather than quitting means one press never throws a run away.

## 22. The Sound's Recipes and Mix

*November 26, 2026*

**Decided:** Every sound the sound's front names has a recipe, made from waves and noise with the cave's echo, from the prototype's recipes, with the pick's whoosh exactly the prototype's, as three fingerprints taken from the prototype's own code prove. Where the design was silent, these were chosen:

- **Hot Wick's sizzle** is thinned out, since it hurts a creature every step: a sizzle starts no sooner than 0.28 to 0.42 seconds after the last, while anything burns, louder the more creatures burn, and placed where they are.
- **A chord, a rumble, a strike, the fall, the win, a tick, the notes and the two blips** start at most once a frame, since a second copy would only be louder. Any other sound starts up to three times in a frame, each one after the first softer and 7 to 20 milliseconds later.
- **"No more than 48 sounds play at once"** means 48 sounds started, each of one or more voices, with a cap of 64 voices, so that the mixing stays quick enough for Debug and AddressSanitizer builds. The oldest are cut short to make room.
- **A limiter** turns the whole mix down for a moment rather than let it go over 0.89, so it never clips. In a busy minute of play, the loudest sample is 0.51, so it doesn't act there.
- **The heartbeat and the lamp's sputters wait** while the run is held, by the cards, the dev screen or the pause screen. The drone and the hiss go on.
- **Drips and the glowcap's heal stay silent** until the rules report them, though their recipes are ready. The sound doesn't make drips up, since the look's ripples must be the same drips (decision 6).
- **The bat's swoop has no sound,** since the design's table gives it none, and its squeak already warns.

The whole mix is about as quiet as the prototype's, around -28 dBFS in busy play. Whether it sounds right is left to John's ears, with the sounds tool's files.

**Why:** A sizzle every step would be a hiss, and a chord twice in a frame only a louder chord. A cap on voices, not only sounds, keeps the slow builds' tests quick. A limiter instead of the prototype's rounding keeps every sound's shape and still never clips. A heartbeat beating on through a pause would say the run was still going.

## 23. The Look's Lit Cave, and Its Stand-Ins

*November 26, 2026*

**Decided:** The art draws all of its pictures in code, from shapes, gradients and noise, at any size the look asks for. The look draws the world first, then multiplies a light map at half the view's size over it, a nearly black, cold dark with the lamp's warm pool and the stalagmites' shadows cut out of it, and then adds everything that glows on top. Where the design was silent, or the flow wasn't ready, these were chosen:

- **The look packs the art's pictures** into one texture of its own, with a disc and a ring at every whole size up to 64 pixels, so circles stay crisp.
- **The flicker** is only drawn, never in the rules (decision 7). The lost cavers' remains are drawn upright.
- **The run's end is a stand-in.** The results come as soon as a press can go again, a second after the end, rather than 3.4 or 4.5 seconds after it, the view doesn't drift up after a fall, and they don't list the upgrades taken yet. The HUD hides while they're up, and a banner still showing, such as the win's, gives way to them. That waits until the flow keeps the results' timing.
- **The title's three lines on how to play** stand as the look's own wording, with the second made shorter so that the third can name Esc and M once they had keys behind them.
- **A stalagmite right beside the caver** throws a very large wedge of shadow, as the design has it. Whether it reads too harshly is left for John to judge when he plays.
- **Joined up with the save:** the title shows the best time and the runs won once a run has ended; the run's end shows the best time, or "A new best!" when the run has just set it, and the runs won; the pause screen takes the cards' place while it's up, with the upgrades taken so far and their levels; and the note at the foot answers M with "Sound off" or "Sound on" on any screen, in real time, though the run's effects wait while it's held.

**Why:** Packing the pictures lets a frame's shapes be drawn together, and a light map multiplied over the world gives the dark its depth without drawing everything twice. The stand-in end screen let the look be built before the flow's timing, and each of its gaps is named here, so none is forgotten. The note answers a key, so it mustn't freeze with the run, as a banner does.

## 24. The Cards Show Their Numbers, Worked Out in the Look

*November 26, 2026*

**Decided:** After John's second playtest, each upgrade's card names the number it changes and shows what it is now and what it will be if the card is taken, such as "Damage a swing" over "12 > 15.6". The look works these out in `look/cards.h`, from `tuning.h` and the world, with the levels already taken, and a test checks every number a card can show against what the rules' own `statsFor`, `lampReach` and `raiseUpgrade` make of the same levels. Where a choice was needed:

- **Bright Lamp shows the light's reach as it settles** at that time in the run, in whole pixels, without the flare of the new level or the dip of a hurt. Its reach falls through the run, so the card's number does too.
- **Stout Heart and Field Dressing show the health out of its most,** as the HUD does, such as "23/50 > 33/60". Backswing shows the swings each time, 1 or 2, and Second Wind the health healed a minute, 15 a level.
- **"12 > 15.6" uses the font's ">"** as an arrow, since the font has no arrow and art's front, which lists its letters, is in the contract.
- **Heavy Pick's sentence lost "A swing starts at 12."** The number beneath it now says what a swing deals, at any level.
- **The upgrades taken so far stand beneath the cards,** in four columns as wide as the row of cards, each with its icon, name and levels, as the pause screen shows them, under "Your upgrades". The heading and the cards moved up to make room, and the line on how to choose moved down.

**Why:** The rules' stats are worked out by `statsFor`, in `systems.h`, which isn't in the rules' front, so the look can't call it. Making it part of the front would change the contract for a few lines of arithmetic. Working them out in the look keeps the rules as they are, and the test against the rules' own functions means the two can't drift apart without a failure. John asked to see what he was choosing, and a number now and once taken says it at a glance, where a sentence says only how much a level adds.

## 25. A README for Each Part, a Map Made from the Files, and a Handover

*November 26, 2026*

**Decided:** At about 13,000 lines, the code is kept readable by four documents:

- **Each part has a README** in its folder, `src/<part>/README.md`, which says what the part does, its files and what each holds, what it may use, where to start reading, and what to know before changing it. What `AGENTS.md` said about one part moved into that part's README, so the standing orders keep the rules, the commands and where to read more.
- **The map of the code,** `docs/MAP.md`, names every file of code, folder by folder, with the first paragraph of its first comment. `tests/map.cmake` makes it, never a person, and CTest's check `map` fails when the map and the files disagree, when a file of code has no first comment, and when a part has no README or its README doesn't name one of its files. Like the other checks, it runs on planted faults, in `tests/map`, and on nothing.
- **What counts as a file's first comment** is the comment at its very top, after only a batch file's `@echo off`, and the map takes its paragraph up to the first line that holds the comment's mark alone. A few first comments, such as the checks' and the tools', were split so that their first paragraph stands alone, with how to run them in the next.
- **The map leaves out** what isn't the game's code or can't hold a comment: `third_party`, what the builds make, the checks' planted faults, the presets, whose JSON has no comments, the stored records, the lists and the documents. A kind of code whose comments it can't read yet, such as a web page, fails the check until its comment mark is added to `tests/map.cmake`.
- **The handover,** `docs/HANDOFF.md`, is a fresh session's first read: what the game is, how to build and test it, what matters most, where it stands and what's left, ending with a first task, to explain back how one part works before changing anything. Every session ends by bringing it up to date.

**Why:** Code that has grown past what anyone has read is code nobody can safely change. A fresh instance needs to find its way in without reading all of it, and a list of files written by hand goes stale the first time someone adds a file and forgets it. Made from the files' own first comments and checked on every run, the map can't go stale, and a README that must name each of its part's files can't quietly lose one. Moving each part's notes beside its code keeps `AGENTS.md` short enough to be read before every job, as it asks.

## 26. What the Browser Changes, behind the App

*November 26, 2026*

**Its dev screen that saves no record in a browser is replaced by 28, its first press starting the sound by 30, and its save kept after every write by 29.**

**Decided:** Before the web build itself, what the browser changes is written behind the app, so that Windows plays exactly as it did, no golden run's fingerprint changed, and the web build has only to compile and link it. This settles "Where the browser keeps the save", once under "Still Open".

- **One struct, `Device`, in `src/flow/device.h`, says what the device allows:** whether the game can quit, whether no sound may play until a key or a button is pressed, and whether the dev screen can save records beside the game's program. Its defaults allow everything, as Windows does. Only `src/app/main.cpp` fills one in, `kThisDevice`, by which build it is, so the flow and the look read what's allowed and never ask which computer they're on. The flow takes it as it's made, and the tests try each kind. It replaces `kCanQuit`, the first of it. The flow's old shorthand, `Flow(seed, canQuit)`, stays, since the tests of the sound's front, in the contract, make a flow with it.
- **`--as-browser`** on the command line makes the device a browser's on Windows, so that the test of the program itself can try what the app does with one: no speakers until a first press, no quitting and no record saved. The save is kept as the build keeps it either way.
- **Sound waits for the first key or button,** since a browser lets no page make a sound before one. Where it waits, the title says "Press any key to hear the cave" in place of "Press any key to light your lamp", the app opens no speakers, so nothing can be heard, and the first press or click starts the sound and does nothing more, not even lighting the lamp, muting or bringing up the dev screen. The pointer moving isn't a press. The speakers open in the same frame, and the sound hears nothing before they do, so nothing waits to burst out. While the save has the sound off, there's nothing to wait for, so the first press lights the lamp as on Windows, and the speakers open after it, silent until M turns the sound on.
- **The save is kept in the browser's local storage.** In a browser, SDL's folder for the user's files is `/libsdl/Wickstand/Wickstand/`, in memory only. So there the whole folder, the save and any set aside beside it, is packed as one item of text under the folder's own path, after every write and every save set aside, and unpacked into the folder as the game starts, before the save is read. The rest of the save's handling, versions, damage and setting aside, is the same code on both, already tested. The pack holds only letters, digits, spaces and line ends, each file's name and bytes in hexadecimal, since a damaged save's bytes can be anything. A pack that can't be read is left as it is, and nothing is saved that session, as with a save that can't be read. Where the storage can't be reached, as when the player has turned it off, the game plays on and keeps nothing.
- **The dev screen saves no records in a browser,** since the program has no folder beside it there. Its last line says "Records can't be saved here", dimmed, and Enter on it asks for nothing.
- **The window can be any size, on Windows too.** The minimum of 640 by 360 is gone, so a window, or a browser's page, smaller than the view shrinks it by a step that isn't whole, as the layout already did. Each frame fits the view to the window's size as it is then, with black bars. In a browser, the window fills the page (`SDL_WINDOW_FILL_DOCUMENT`) and is resized with it. Decision 27 has the page size the canvas instead.
- **A hidden page stops time.** A browser sends no frames to a page whose tab is hidden, and SDL reports it hidden, which the app now treats as losing focus, as it does a window minimized: the run pauses itself. SDL hands the app the events that came while no frames did before the next frame is drawn, so the pause comes before that frame's long stretch of time. How the fixed step meets that: the rules never read a clock, and the flow turns real time into steps. While the run is paused, the time that passes is dropped, so a minute away runs no steps at all, and going on runs only the next frame's. And if no pause came, a frame still runs no more than a quarter of a second's steps (decision 12), and takes no more than a second of time, so a minute away could never be caught up. Records hold steps, not time, so none of this reaches a replay.
- **Touch is out of scope.** Wickstand is played with a keyboard or a gamepad, as the design says, with a mouse for the cards, so the browser build is for computers, and nothing is designed for touch. SDL may pass a tap on to the game as a click, which does what a click does, and no more.

**Why:** The flow and the look should never test which computer they're on, or a test could try only the one it runs on. A struct the app fills in once keeps every difference in one place and lets the tests try both on Windows. Waiting for a press is what a browser forces anyway, and saying so on the title, in the game's words, turns a silent title into a promise. Swallowing that first press keeps it from doing two things at once, such as lighting the lamp before the player hears the strike. Keeping the speakers closed until then, rather than open and blocked, means nothing can be heard early and no sound builds up meanwhile. Local storage is read and written at once, so the game starts with its save read, as on Windows, where the browser's other storage, IndexedDB, needs a wait before the game can begin. Packing the whole folder keeps every file the Windows code writes, set aside ones too, without a second copy of that code. Dropping the window's minimum costs a window too small to read, which the player chose, but a browser's page can't be held to a size, so one rule for both is simpler.

## 27. The Web Build

*November 27, 2026*

**Its preset built only after `emsdk_env.bat`, and its four kinds of test left to Windows, are replaced by 28, and its page is now `page.html`.**

**Decided:** The browser's build is a fourth preset, `web`, made with Emscripten 7.0.0 from the same parts and settings as the Windows builds. This settles "How the browser build's tests reach the golden runs", once under "Still Open".

- **The preset is listed only where Emscripten's tools are set up,** by `emsdk_env.bat`, which sets `EMSDK`, so `check.cmd` builds three presets in a plain shell and all four after it. It's optimized (`-O3`), and sets `EM_FROZEN_CACHE=1`, in the preset for CMake's own trial compiles and through a launcher for every compile and link, however the build is run, so Emscripten reads its prebuilt libraries, SDL 3.4.2 among them, from its cache in `C:\_tools` and never writes there. Without it, each link adds files to that cache.
- **The game is a page of its own,** `src/app/page.html.in`, in place of Emscripten's, built with its script and WebAssembly into `out/build/web/Wickstand`, which holds all a web server needs to send. The page's style sizes the canvas to fill the browser's window, and SDL, seeing a canvas sized by its page, follows it. SDL's own `SDL_WINDOW_FILL_DOCUMENT`, which decision 26 chose, isn't used: SDL 3.4.2 hides the page's other elements by moving them into a hidden div, and when it makes the window again for WebGL it puts the canvas back before an element that has moved, which stops the game as it starts; and when the page's zoom returns to 100%, it leaves the canvas at the zoomed size. The window is drawn in the screen's own pixels (`SDL_WINDOW_HIGH_PIXEL_DENSITY`), as on Windows, so a screen set to 150% gets a sharp view, not a stretched one. The page marks the canvas's size `!important`, since SDL 3.4.2, making the window again on such a screen, sets a size of one pixel on the canvas itself, and would then hold the game at its first size.
- **The tests and the replay tool run in Node,** the same engine as Chrome's and Edge's, built from the same libraries as the game. The tests keep their files in memory, as the game does in a browser, so nothing they write reaches the disk. The golden runs are packed into the tests at `/wickstand/tests/records`, and the tests' source paths are mapped to `/wickstand` (`-ffile-prefix-map`), so the golden runs' test finds them where it always looks, unchanged. The replay tool reads the computer's own files (`-sNODERAWFS`), so it replays any record named on its command line. Both end with their main's code (`-sEXIT_RUNTIME`), so a failure fails CTest, and the checks' scripts run them through launchers beside them, `tests.cmd` and `replay.cmd`, which start Node.
- **Four kinds of test are left to Windows,** since they hold only there: the tests of the replay tool, which start it as a process, which a browser can't; three of the program's tests, which end by quitting from the pause screen, which a browser's device can't; and the whoosh's samples, which match Windows' to the bit, though the sound takes sines and powers from each build's own library, which may differ in the last bit and never reach a run. All their other checks passed in Node when tried.
- **No fast math, in Clang's words too.** The build refuses Clang's parts of fast math, `-ffp-model=fast` or `aggressive`, `-funsafe-math-optimizations`, `-fassociative-math`, `-freciprocal-math`, `-fapprox-func`, `-fno-signed-zeros`, `-ffinite-math-only` and `-fno-honor-nans` or `-infinities`, beside those it refused already, in the links' settings as well as the compiles', since Emscripten hands a link's `-ffast-math` to its optimizer, and in `EMCC_CFLAGS`, which Emscripten adds to every command.

**Why:** A preset beside the others keeps one way of building and one command for checking, and listing it only where Emscripten is set up keeps `check.cmd` passing on any Windows PC. A shared cache that the build never writes keeps `C:\_tools` as it was installed. Sizing the canvas from the page avoids SDL's faults and leaves the page's layout in the page. Running the tests in Node, with the records packed in, proves the rules give the golden runs' fingerprints under Clang and WebAssembly without changing a test, and memory files keep a test run from writing anywhere. The browser itself was tried in headless Edge, where four fingerprints the dev screen showed, through a stall and a hidden tab, matched a Windows replay of the same run.

## 28. The Web Kept in Step

*November 27, 2026*

**Its guard against fast math is joined by a check of every compile and link in the browser's build, and its one command's fallback for no Emscripten is kept for none at all, by 30.**

**Decided:** The browser's build is checked with the Windows builds every time, and nothing about it rests on anyone remembering to. This replaces three parts of 26 and 27: the web preset built only after `emsdk_env.bat`, the four kinds of test left to Windows, and the dev screen that saves no record in a browser.

- **The one command builds the web wherever Emscripten is installed.** `check.cmd` sets up Emscripten's tools itself, from `C:\_tools\emsdk`, or the folder `WICKSTAND_EMSDK` names, as `emsdk_env.bat` would, with the Node and Python that Emscripten's own config file, `.emscripten`, names. It doesn't run `emsdk_env.bat`, which writes a file into that folder, which is shared and never changed. A shell that has Emscripten set up already keeps its own. Where there's no Emscripten, it says so as it starts and again as it ends, builds the three Windows presets, and still gives their pass. Where Emscripten is set up but CMake lists no web preset, it fails.
- **Every test runs in Node, expecting only what its device allows.** The tests read the app's own `kThisDevice`, in `src/app/devices.h`, rather than the compiler's name. The program's tests light the lamp after the first press where the sound waits for one, and expect Escape on the pause screen to quit only where the device can quit. The tests of the replay tool start it as a program of its own, which only Windows can, so the build says whether one program can start another, as `WICKSTAND_STARTS_PROGRAMS`. Where it can't, they're skipped, and their calls on SDL's process functions, which Emscripten's SDL hasn't got, are never built, so the tests' link no longer lets a function be missing. The whoosh's exact samples are checked where the math library gives the sines and powers it gave when they were taken, which the test asks of the library itself. A new test, of how loud each eighth of the whoosh is, to a ten-thousandth, runs on every build. So Windows and Node run the same 341 test cases, and Node skips three of them, each for the reason its name gives.
- **The same run, compared.** A seventh check, `tests/same_run.cmake`, replays every golden run a second at a time with two replay tools, and fails at the first second where any record's fingerprints differ, naming it and both lines. The web build runs it twice, against the replay tools of `windows-release` and `windows-debug`, which `check.cmd` builds before the web's. It runs on planted faults, two folders of what replay tools printed, and on nothing, as the other checks do.
- **A record from the browser.** Where the game's program has no folder of its own, as in a browser, the dev screen's Save hands the record to the player as a download, under its usual name, and says "Handed to you to download as" above it. The `Device`'s `recordsDownload` says so, in place of `savesRecords`, and the Save line is never dimmed. Given `--as-browser` on Windows, the download is a file in SDL's folder for the user's downloads, or in the folder that `--downloads-folder` names, as the tests' is. Node, which has no page, does the same. A record downloaded from headless Edge replayed on Windows to the fingerprint the browser's dev screen showed.
- **Fast math, however it arrives.** `src/base/exact.h`, which every one of base's headers includes, fails the build of any file that uses base if Visual C++ was given `/fp:fast` or `/fp:contract`, or Clang any of the settings it names as fast math: `-ffast-math`, `-Ofast`, `-ffp-model=aggressive`, `-ffinite-math-only`, or `-fno-honor-nans` with `-fno-honor-infinities`. That catches a setting given to one part alone, which the check of settings in `CMakeLists.txt` can't see. Clang names none of its other shortcuts, such as `-ffp-contract=fast`, or `-ffp-model=fast`, which no longer means all of fast math, so only that check refuses them, when they're given to every part. CTest builds a file with each setting the guard must refuse, as `exact-finds-...`, and one with the strictest exact setting, which it must allow, as `exact-allows-...`.
- **The page is `page.html`.** The check of the map reads a web page's first comment, from the `<!--` that begins it to its first blank line, so the page no longer ends in `.in`.

**Why:** A check that runs only when someone remembers to set something up stops running. Setting Emscripten up from its own config file keeps `check.cmd` working when Emscripten is updated, and leaves `C:\_tools` as it was. Tests that ask what the device allows, rather than which compiler built them, hold the same promises everywhere and say plainly where one can't apply, so the two platforms' counts differ only by the tests skipped. Comparing every second, not only the end, finds where two builds part, which is what a bug report needs. A record the browser can't save is a bug report that can't be sent, and a download is the browser's own way of giving a file. And the guard in base is the one place that sees the settings each file was really built with.

## 29. Two Tabs Share One Save

*November 27, 2026*

**Decided:** Two tabs of the game on one site must never lose each other's progress. This was John's decision, as the owner, on finding 1.1 of Codex's review of Part 4, `docs/reviews/part4.md`. They merge rather than lock. Each write reads the latest stored save first and applies this session's own changes to it: the higher best, every win earned in either, and the sound as this session set it, if it was turned off or on here, or else as the other left it. Saves set aside are kept, and writing stops at an item this version can't read.

- **Merging** is `mergeSave`, in `src/flow/save.h`, from the latest save, the save as this session last read or wrote it, and the save as it stands now. Wins are counted as those earned since that last read or write, so none is counted twice. The flow then has the written save's best and runs won, so "A new best!" goes by the best any tab has set, and keeps its own sound, as the player hears it.
- **The latest save** is brought back from the browser's local storage into the tab's folder in memory, which then holds just the files the storage keeps, so a save another tab set aside is kept and packed again, and one it renamed isn't brought back to life. The same code runs on Windows, with no store, where the latest is the file itself, so two copies of the game sharing one folder merge too.
- **A save or a pack this version can't read,** from a newer version, damaged, of a later form, or with anything after its last file, stops writing for the session, and is left as it is, as decision 21 has a save that can't be read left.
- **Tested** with two sessions sharing one store in memory, `tests/app_tabs_tests.cpp`, and in headless Edge, where a stale tab's M kept another tab's new best.

**Why:** Locking would leave one tab unable to save at all, which a player can't see or mend, while a merge keeps both tabs playing, and the save's three parts each have an obvious merge. Local storage is read and written at once, so a write is a single read and write a moment apart; two tabs writing in that same moment could still miss each other, which is far rarer than a tab left open.

## 30. What Part 4's Review Changed

*November 27, 2026*

**Decided:** The rest of Codex's review of Part 4, `docs/reviews/part4.md`, is fixed, each with a test that failed without its fix, wherever the tests could reach, and the browser's findings shown in headless Edge. Nothing changes a run, and no golden fingerprint changed.

- **A press the browser counts starts the sound.** A browser lets a page start its sound only inside the handler of a key or a click it counts as the player's own, which Escape isn't, while SDL hands the game each press only in the next frame, and SDL 3.4.2 never starts a context it made suspended where the browser can say which presses count. So the page makes the browser's audio context in that handler, where SDL finds and uses it, starts it again at each such press while it's held back, and notes that one has come. The app tells the flow, with each press, whether it lets the sound start, and one that doesn't does nothing while the sound waits, so the title keeps asking. With the sound off in the save, the first press still lights the lamp. On Windows, and in Node, any press lets the sound start. This replaces "the first press or click starts the sound" in decision 26.
- **The page says why the game didn't start.** The game tells the page once `SDL_AppInit` has finished, and only then is the note hidden, and tells it why if it couldn't start, which the note says, as it does if the game's script can't be loaded.
- **The first frame after a pause drops its time,** even if the run went on before it came, since SDL can hand over a page hidden, shown and P before one frame.
- **The browser's stored save is read whole,** by its length, so a 0 in it can't cut it short, and a pack naming a file twice isn't read.
- **The web's links know what they read and make:** each golden run packed into its tests, with a list of them, made again as one is added or taken away, and the game's script and every program's WebAssembly as outputs of its link.
- **The same run's check checks what agreed:** each transcript must hold a line for each whole second of its record and one for its end, as the replay tool's check has it, through `tests/seconds.cmake`, and one tool given twice is refused.
- **Fast math, however it's given.** In the browser's build, every compile and link runs through `tests/exact.cmake`, which refuses one given any setting of fast math as Emscripten would really receive it, from its command line, a file of arguments, or `EMCC_CFLAGS` as it runs, which catches what no macro names, such as `-ffp-model=fast` given to one target. `exact.h` stays as the second guard, and every trial that must be refused must fail, and fail by a guard's words.
- **A web page's template counts as a web page** in the checks of sizes and of the map, so a page named `page.html.in` again can't slip past either.
- **A broken Emscripten fails the one command,** naming what it lacks, where one is there by any of its files, and only none at all leaves the web out.

**Why:** Each was a way for a fault to hide: a silent lamp after Escape, a blank page after a failed start, a stale stretch of time spent on the first frame back, a save read from half its item and then written over, tests run against old records, two broken transcripts agreeing, a setting slipping past the guards, a page the checks didn't read, and a broken install passing for none.

## 31. The Bot Sees Only the Screen

*November 27, 2026*

**Decided:** The bot, in `tools/bot`, is a player in code that plays whole runs through the flow, with no window and no sound, a frame of one step's time at a time. `tools/bot/README.md` says what it sees and what its rules are. Where the brief or the design left a choice, these were made:

- **It's given a `Sight`, never the world.** `see` makes one from the flow each frame, holding only what the screen shows: the screen that's up, where the caver is and its health as the HUD counts it, the light's reach, the creatures on the view that are lit or near enough for their eyes to shine, with what a bat is seen doing, the sparks, and the cards with the levels taken. Places are the chamber's own, from its middle, where the caver starts, which a player knows only roughly; the bot uses that only to keep from wandering to the wall, since it doesn't see the wall.
- **The check of borders holds it there.** Given the bot's folder, it fails when `sight.h` includes more than base and the standard library, when the bot's rules include more than what they see, the flow's commands and base, when they include base's random numbers, and when any of the bot's files breaks a habit the rules keep. So the rules can't be handed the world, nor reach for a chance or a clock, and they give the same commands on every build. A test also changes everything behind the screen in a world, and sees that the bot sees and does the same.
- **It holds the walking keys,** -100, 0 or 100 across and down, one of the eight ways or none, as a player's keys give them, rather than steering at any angle. A record then folds its rows of steps as a player's does, about 16,500 lines for a ten-minute run.
- **It takes cards by plain rules, not at random:** a lean first, then healing when at half health or less, then the upgrade it has the fewest levels of, the leftmost of any that tie. The design's balance aims speak of a bot that "takes upgrades at random", but the brief gave it no chance of its own. The rules draw the offer at random, so the leftmost of a tie is a random card, which is near enough, but it isn't the same bot, and the next job should say so.
- **It's measured against two players,** one that stands still and one that walks by chance, drawn afresh each half second from a stream of the run's own seed, both taking cards by the bot's rules. They live in `batch.cpp`, outside the bot's rules, since the second needs chance.
- **A batch names a run still going, or a crash, by its seed, and goes on.** A run that hasn't ended a minute after its time, counted in frames, is still going. Anything a run throws is caught, and on Windows, a fault such as reading memory that isn't the program's is caught too, by Visual C++'s structured exceptions. In Node, which ends a program at a throw as Emscripten builds them here, a crash ends the tool, and its console's last line names the seed it was playing, so the tests of a crash are skipped there, by `WICKSTAND_CATCHES_THROWS`.
- **A summary's lines are the same on every build,** and the time a batch took goes on the console, not in the summary.

**Why:** A bot that read the rules' state could dodge what a player can't see, and its balance runs would tune the game for a player who doesn't exist. Holding it to the screen by a check, rather than by care, keeps that true as the rules change. Keys rather than angles keep its records small and its play a player's. Plain card rules keep the same screen giving the same commands, so a bot's run is a record like any other. And a batch that stopped at its first crash would hide every crash after it.

## 32. The Bot Reacts as a Person Does

*November 27, 2026*

**Decided:** This was the lead's decision, as the owner, on seeing the bot's first hundred runs. (Corrected on November 28: this record first called it John's.) The bot acts on what it saw a quarter of a second ago, 30 steps, `kReactionSteps` beside its rules in `tools/bot/bot.h`, so that a reader can change it and see what it does. `Bot` keeps the screens it has yet to act on, and does nothing until it has seen that many. Everything is late, the presses as well as the walking, since a person's hands are. The cards ignore presses for 0.4 seconds, longer than the reaction, so a press meant for one offer never takes a card from the next. The game isn't tuned to it here; that's for the balance runs.

Over seeds 1 to 100, with the bot leaning toward no upgrade:

| | Acting at once | A quarter of a second late |
|---|---|---|
| Won | 85 | 19 |
| Lasted, on average | 9:43 | 5:54 |
| Fell, on average | 8:12 | 4:57 |
| Level reached | 9.8 | 8.9 |
| Hurt by Pale Crawlers, Elders and Drip Bats | 90%, 9%, 0% | 92%, 5%, 3% |

Of the 81 runs that fell late, 33 fell before 4:00, after the first ring at 2:30 and as the Elders came at 3:30, and 29 more by 6:00. The players it's measured against barely changed: standing still, every run fell, at 1:52 on average, and walking by chance, at 2:03.

**Why:** A bot that steps aside the moment a bat begins to hang still can't be hit, and one that walks away from a crawler the moment it turns can't be cornered, so its balance runs would tune the game for reflexes no person has. A quarter of a second is a person's reaction to something seen. Late, the bot still steps out of nearly every swoop, since a bat hangs still for 0.6 seconds before it, but it walks into crowds it sees too late, and that's where it falls.

**Changed, November 27, after the first balance runs:** This was the lead's decision, as the owner. The bot is late by two times now, each a named constant beside its rules in `tools/bot/bot.h`. It acts on each screen a tenth of a second after it came, 12 steps, `kSwarmSteps`: the caver, the crawlers, the sparks, the cards and every other screen. But a bat hanging still or swooping it meets only a quarter of a second after it began, 30 steps, `kReactionSteps`, as before. `metLate` puts the two screens together, the one it's watching with each bat in its turn from the older one, and `Bot` does nothing until it has seen a tenth of a second of screens. The cards still ignore presses for longer than either.

Over seeds 1 to 500, by the numbers before the lamp was changed (decision 33), taking the cards by the bot's rules, with the same bot late by different times:

| The bot | Won |
|---|---|
| Everything a quarter of a second late, as before | 63 |
| Everything at once | 424 |
| The swarm at once, a bat's turn a quarter of a second late | 449 |
| The swarm a tenth of a second late, a bat's turn a quarter of a second late, as now | 357 |
| Everything a quarter of a second late, but hunting only while the pick is ready | 97 |
| Everything a quarter of a second late, but never hunting | 218 |

**Why it changed:** A person is slow to a surprise, but quicker with what they're already watching. A bat's tell comes without warning, so a quarter of a second is right for it. But a person follows the caver and a swarm they've been watching for minutes closely, and steers ahead of creatures that come on steadily, so the same quarter of a second there made a bot that walked into crowds no person would. The quarter second cost the old bot almost nothing against the bats and nearly everything against the crawlers: seeing the swarm at once and the bats as late as before, it was hit by 27 swoops in 30,256 and won 449 runs in 500, more than acting at once on everything. It lost by walking into crowds it saw late and by hunting out of time with its pick, which cost it 33 of its 50 health in the first minute; hunting only when the pick was ready, that fell to 3. John won every run he reported, and found the game "a little too easy", which fits a player who wins most runs, not one in eight, so the old bot measured the game for a player worse than its owner. A tenth of a second is a judgment, about the time seeing itself takes, not a number measured from a person. The win rate swings steeply with it, from 449 runs to 357 to 63 as the lag goes from nothing to a tenth to a quarter of a second, so the bot should be checked against John's own runs, from the records he saves (decision 33).

## 33. The First Balance Runs

*November 27, 2026*

**Decided:** This was the lead's decision, as the owner, on the first balance runs, which measured the design's aims with batches of 500 runs over seeds 1 to 500. Four things changed:

- **The lamp ends at 48 at ten minutes,** not 58: `lampEndReach` in `tuning.h`, with the design's words and the rules' tests that quote them. It still starts at 150, so it falls by 102 over the ten minutes instead of 92. Every swoop can still be dodged: the rules' test of it passes with the light as small as it now gets. Five of the six golden runs changed, all but the one that waits on the title, and their fingerprints were saved afresh.
- **The game's version is 0.5.0,** since the lamp's change changes how a run replays, and a change of the rules or the tuning that can do that changes the version, so that an older record is refused with its clear message, never replayed under rules it wasn't made with. Every stored record names the new version, and one golden record is kept as it was made under 0.4.0, in `tests/old_records`, with a test that the replay tool refuses it.
- **The bats' aim is a person's share,** measured from the records of John's own runs, since no bot can measure it (`docs/DESIGN.md`).
- **A batch can take the cards at random,** with `--cards random`, for the aim for winning, which speaks of a bot that "takes upgrades at random". Each card is drawn in `batch.cpp`, from a stream of the run's seed, as the chance player's walking is, since the bot's own rules may have no chance, and the draw keeps to any lean. Without it, the cards are taken by the bot's rules, as before.

With the bot of decision 32, over seeds 1 to 500:

| | The lamp ending at 58 | At 48 |
|---|---|---|
| Won, taking the cards at random | 263 | 202 |
| Won, taking the cards by the bot's rules | 357 | 252 |
| Fell, on average, taking them at random | 6:40 | 6:53 |
| Hurt by Pale Crawlers, Elders and Drip Bats, at random | 91%, 8%, under 1% | 91%, 9%, under 1% |
| Standing still: fell, on average, and by 3:00 | 1:57, 458 | 1:56, 463 |

**Why:** John won every run he reported and found the game "a little too easy", and in his first playtest the shrinking lamp never pressed him, and he didn't need the lost cavers' oil. A lower lamp makes the last minutes darker, and the creatures come out of the dark nearer, since they come from just beyond its edge. Of the harder games tried with the bot taking the cards at random, the lamp ending at 48 cost it 61 wins in 500, and at 40, 83; crawlers 3 health tougher each minute instead of 2 cost it 35, and a quarter more crawlers changed nothing. The bats' share says how well a player dodges, not how the bats are tuned: the bot that saw the swarm at once was hit by 27 swoops in 30,256, one that stands still by two swoops in three, and shortening the tell from 0.6 to 0.4 seconds barely changed the bot's wins, from 263 to 276, or its share, from 0.9% to 0.8%. A person watching the swarm misses tells that a bot never does, so only a person's runs can say what share the bats deal. No upgrade changed: with the lamp at 58, the bot taking the cards at random and taking one upgrade whenever it was offered won 3 to 8 runs in 10 with every one, as the design's aim asks, from Long Haft's 38% to Second Wind's 65%.

## 34. The Bot Uses Its Reach, the Screen Shows the Pick's Arc, and John's Runs Are Measured

*November 28, 2026*

**Wide Swing takes two levels of 120 degrees, not five of 48, by 39, so Backswing's twin meets the swing with one level of it, and the arc is round with two without Backswing.**

**Decided:** This was the lead's brief, from the long job's inspection and John's fourth playtest, whose records are in the lead's evidence for Chapter 27. No rule or number of the game changed, so a record replays as before, the golden runs' fingerprints stand, and the version stays 0.5.0. Where the brief left a choice, these were made:

- **The screen shows the pick's arc,** faint, around the caver while the run is played: an edge at the pick's reach, as wide as its arc, and the sides of the stretch, brighter at the edge than at the sides, and drawn with what glows, so it never hides what's beneath it. It's worked out in the flow, by `pickArc` in `flow/arc.h`, since both the look and the bot's sight may use the flow, and a test holds it to the rules' own `statsFor` at every level of Long Haft, Wide Swing and Backswing, and to the way the pick really swings.
- **The arc points where the next swing goes:** at the creature whose edge is nearest within reach, as the pick aims, or the way the caver faces when none is within reach. John asked for an arc showing which way the caver faces and where the pick hits, but the pick doesn't swing where the caver faces: it swings at the nearest creature within reach, whichever way that is. An arc fixed to the caver's facing would show the pick hitting where it doesn't. The look turns it toward each new aim in about a twentieth of a second, so that it never jumps from one creature to the next.
- **Backswing draws a twin behind,** and the two become one circle once they meet, which takes two levels of Wide Swing with Backswing, or five without.
- **The bot reads its reach from the arc.** Its sight holds `reach`, from `pickArc`, the same function the look draws with, on every screen but the title and the run's end, where no arc is drawn. Its hunting counts a crawler as within reach once its edge is 10 pixels inside the reach, `kReachRoom`, which is the old fixed 22 pixels at the starting reach of 32. So until Long Haft is first taken, the bot plays exactly as it did, byte for byte; afterwards it lets crawlers come no nearer than its reach needs. Wide Swing and Backswing change only what a swing hits, which needs nothing of the bot, since the pick aims itself. The bot's other distances, such as keeping 110 pixels clear of the crawlers, are about keeping out of reach of them, not about the pick, so they stay.
- **A bat's tell is harder to miss,** as John asked: its eyes flare red rather than pale gold, and a white ring two pixels wide closes in on it, from 48 pixels across to 12, where it was gold and closed from 32 to 10, blinking on four times before it swoops, each blink tied to the tell's own steps, so a paused run holds it. Between blinks it dims to 30%, never quite going, so that it can't be lost in a blink.
- **Each Pale Crawler keeps a tint of its own,** from its id, up to 12% lighter or darker and 8% warmer or cooler, so the swarm reads as many creatures. Elders keep their gray and their mottling. What the tell, the arc and the tints are, as numbers, is in `look/signs.h`, with a test.
- **The replay tool tallies records,** as `replay --tally <record>...`, from `tools/tally.h`, which the tests build too: how each run ended and when, its level, the damage a minute and the share each kind of creature dealt, the swoops begun in play that hit and those dodged, and the creatures felled a minute, and for several records, all of them together, since the bats' aim is a share of all a person's damage. Only what happens in play counts, since the bats still circle over a fallen caver. It was the lead's ask, after the trial below, so that John's next records can be measured by one command.

**John's fourth playtest, measured.** His three records, saved from the dev screen on version 0.5.0, were replayed in a trial, outside the repository, which added up every hurt by what dealt it, the swoops and how many hit, and how soon his keys changed after each tell began. `replay --tally` on the three gives the same numbers, to the last figure shown:

| | Run 1: Bright Lamp and Hot Wick | Run 2: Quick Hands and Heavy Pick | Run 3: Stout Heart and Long Haft | His three together | The bot, seeds 1 to 100, random cards |
|---|---|---|---|---|---|
| How it ended | won | won | fell at 9:33 | 2 won, 1 fell | 41 won, 59 fell, at 6:25 on average |
| Level reached | 24 | 27 | 22 | 24.3 on average | 10.2 on average |
| Damage taken a minute | 7.0 | 18.5 | 38.0 | 20.9 | 16.4 |
| The Drip Bats' share of it | 72% | 40% | 11% | 26.5% | 0.5% |
| Swoops that hit | 8 of 96 | 12 of 107 | 6 of 273 | 26 of 476, 5.5% | 10 of 6,089, 0.2% |

- **The bats' share of a person's damage is 26.5%,** within the design's aim of a quarter to a third, counting all his damage together, as the aim reads. Run by run it swings widely, from 72% in a run where little else hurt him to 11% in the run he fell in, running from the swarm, so three runs say only that the bats aren't far off.
- **His reaction can't be read from his keys.** After a tell began, his keys changed within 0.3 seconds 41% of the time, and after any moment 46%, so a tell didn't make him change them sooner. The bot's changed within 0.3 seconds after 93% of tells, against 73% after any moment, its quarter second showing plainly. His keys don't show him reacting to tells: he was nearly always walking already, and a caver walking across a swoop's path is clear of it. His keys were up for only 28 of the 476 swoops, and for 5 of the 26 that hit him.
- **He fights far harder than the bot.** He felled 189 creatures a minute and gathered 209 sparks a minute, nearly everything that comes out of the dark, and reached level 24 on average. The bot fells 53 and gathers 41 a minute, and reaches level 10, keeping clear of a swarm that grows behind it. That's a bigger difference than the bats, and it's the bot's, not the game's.

**The bot's reaction, tried longer.** A trial, outside the repository, played the bot that reads its reach over seeds 1 to 100, with random cards, late to a bat's tell by four times, the bot's own quarter second among them, and measured each as John's runs were measured:

| Late to a tell by | Won | Swoops that hit | The bats' share | Damage a minute | Felled a minute | Level |
|---|---|---|---|---|---|---|
| 0.25 seconds, 30 steps, as now | 41 | 10 of 6,089, 0.2% | 0.5% | 16.4 | 53 | 10.2 |
| 0.35 seconds | 50 | 35 of 6,454, 0.5% | 1.8% | 16.0 | 47 | 10.1 |
| 0.45 seconds | 42 | 53 of 5,971, 0.9% | 2.6% | 15.0 | 38 | 9.1 |
| 0.55 seconds, nearly the whole tell | 50 | 64 of 6,516, 1.0% | 3.3% | 13.8 | 35 | 9.0 |
| John, for comparison | 2 of 3 | 26 of 476, 5.5% | 26.5% | 20.9 | 189 | 24.3 |

Each lag shows in the bot's keys as plainly as the quarter second does, so the measure that found no reaction in John's keys would have found one. Even acting on a tell 0.55 seconds late, the bot is hit by a fifth as many swoops as John, and its wins over 100 seeds move by no more than chance. So the bot's reaction time stays a quarter of a second, as the lead decided: no lag a person has makes the bot dodge as John does. What a lag can't play is a person who doesn't notice a tell while watching the swarm, as John said of himself, "mustn't focus too narrowly", and that would be a rule of its own, not a number.

**The win aim, measured again over 2,000 seeds.** The bot that reads its reach, taking the cards at random, won 816 runs of seeds 1 to 2,000, 40.8%, with a 95% range of 38.6% to 43.0%: 402 of the first thousand, as many as the long job's bot, though the 521 of them that took Long Haft were played again and some ended otherwise, and 414 of the second. So the aim of 4 to 6 in 10 is met only at its floor, and not by a margin that chance couldn't take away, and the lead reads it as met at 40.8%.

**Every upgrade judged again, over seeds 1 to 1,000.** The bot that reads its reach plays every run as the long job's bot did until it first takes Long Haft, so only the long job's runs that took Long Haft were played again: 12,222 of the 25,000 in base-random and the 24 take and never batches. As a check, 160 seeds that never took it, from three batches, were played again too, and every one came out the same, its line and its record byte for byte. Each take batch is judged against its never batch seed by seed, as the long job judged them: better or worse when the difference between the seeds only one of the two won, squared, is at least four times their number, and the same otherwise.

| Upgrade | Always taken, before | Now | Never taken, before | Now | Seeds only each won, now | Verdict and z, before | Now | 3 to 8 in 10 |
|---|---|---|---|---|---|---|---|---|
| Quick Hands | 330 | **358** | 436 | **426** | 175 to 243 | worse, -5.1 | **worse, -3.3** | yes |
| Heavy Pick | 391 | **384** | 433 | **404** | 205 to 225 | worse, -2.1 | **same, -1.0** | yes |
| Bright Lamp | 546 | **553** | 254 | **248** | 402 to 97 | better, +13.3 | **better, +13.7** | yes |
| Wide Swing | 314 | **301** | 454 | **475** | 119 to 293 | worse, -6.9 | **worse, -8.6** | yes |
| Long Haft | 289 | **319** | 466 | **466** | 131 to 278 | worse, -8.8 | **worse, -7.3** | yes |
| Light Boots | 355 | **364** | 438 | **450** | 162 to 248 | worse, -4.2 | **worse, -4.2** | yes |
| Stout Heart | 401 | **404** | 390 | **387** | 199 to 182 | same, +0.6 | **same, +0.9** | yes |
| Lodestone | 352 | **355** | 421 | **423** | 152 to 220 | worse, -3.5 | **worse, -3.5** | yes |
| Hot Wick | 332 | **320** | 463 | **479** | 115 to 274 | worse, -6.8 | **worse, -8.1** | yes |
| Backswing | 445 | **434** | 413 | **426** | 156 to 148 | same, +1.9 | **same, +0.5** | yes |
| Second Wind | 536 | **538** | 308 | **302** | 332 to 96 | better, +11.1 | **better, +11.4** | yes |
| Field Dressing | 443 | **456** | 389 | **398** | 136 to 78 | better, +3.7 | **better, +4.0** | yes |

- **Every upgrade always taken now wins 3 to 8 runs in 10,** as the aim asks. Long Haft, the one that didn't, rises from 289 to 319, now that the bot uses its reach. Wide Swing, at 301, and Hot Wick, at 320, are now nearest the floor.
- **Taken against never taken:** 3 better, 3 the same and 6 worse. Heavy Pick moves from worse to the same, a verdict the inspection had called unsettled. Long Haft is still worse, at −7.3 from −8.8: its reach helps the bot, but not enough to make it worth taking every time. Wide Swing and Hot Wick moved a little the other way, through their runs that took Long Haft, the only ones that changed, and both were already settled as worse.
- **These verdicts judge a bot that takes about 9 upgrades a run,** where John took 21 to 26 in his. An upgrade's worth to a player who levels that often, and fights as he does, may be another matter.

**The lead's decisions, November 28,** on this job's report: the bot's reaction stays a quarter of a second. There are no more balance changes in Part 5: the bot's fighting is its known limit, since it plays as a careful beginner, keeping clear of the swarm and felling about a quarter of what John fells, and John's play is the measure of the game. The arc pointing where the pick will swing stands, and John judges it in play. The win aim is read as met at 40.8%. The long job isn't run again in full, since replaying only the runs that took Long Haft was checked byte for byte. And the replay tool tallies records, as above.

**Why:** The long job found that the bot's "in reach" distance was fixed, so Long Haft fell below its aim while the bot it was judged by couldn't use it, and the brief said the bot must read its reach from what the screen shows. Until now the screen didn't show it at all, so a player couldn't see what Long Haft, Wide Swing and Backswing bought, as John found, and the bot couldn't read it either. Drawing the arc and reading it from the same function gives the player and the bot the same view, and a test against the rules keeps both true. The tell and the tints are John's own asks from his playtest, and he judges them in his next one, as he does the arc.

## 35. What Part 5's Review Changed

*November 28, 2026*

**Decided:** Codex's review of Part 5, `docs/reviews/part5.md`, is fixed, each finding with a test that failed without its fix wherever the tests could reach, on the lead's brief. Five findings needed the owner's decisions, and the lead gave them as the owner. No rule or number of the game changed, so every golden record's fingerprint stands and the version stays 0.5.0. No file of the contract changed either: none of the fixes needed one.

- **The bot sees only what the look shows a person (1.3).** What the screen shows is worked out once, in `flow/shown.h`, with no SDL and no clock, and the look draws by it as the bot sees by it: where the view is, where the lamp is and how far its flicker can take its reach, how far the eyes shine, when each creature's eyes blink, how high a bat hangs through its tell and how wide its ring is. The eyes blink by the run's own steps now, not the look's clock, so the flow counts its run's steps itself. Where the look's reach flickers, the bot sees only within the least reach the flicker ever gives, and where the view shakes, only within the least view a shake ever leaves, 6 pixels in from each edge, which every shake stays within, as `look.cpp` checks as it builds. Through an eye's blink, the bot remembers where the creature was last seen, until the blink ends, as a person would, by the sight it saw last; one it never saw before the blink it doesn't see. It sees a bat's tell from the moment any of the tell's ring is on the view, though the bat's middle is off it. A test holds what the bot sees to what the look would draw at every flicker and every jolt, at the edges of the light, of the eyes and of the view.
- **Each bat is seen once (1.4).** Each creature the bot sees carries its id, as a person follows one by eye, and `metLate` resolves each bat once: a bat in its turn on the newer screen is met only as the older screen showed that same bat, and otherwise the newer screen stands. So a bat seen fluttering away isn't still dodged as it swooped, and the hunt no longer leans the dodge. A test follows a bat from its tell through its swoop to fluttering.
- **A random card is drawn only for a press the cards take (1.5),** once for each card taken, among the cards the lean allows, in one draw, and never for a card a lean takes. If every card offered is the one leaned from, the run takes it all the same, since a card must be taken, and its line says how many times. A test replays each run's draws from a fresh stream and finds one draw for each card taken.
- **The batch tool reads any 64-bit seed (1.6),** and any count of runs from 1 to the most a count holds, by `std::from_chars`, and refuses runs that would carry the seeds past the last there is. Each run's line gives the clock's own steps beside its time, so the long job averages exact steps as the batch does (4.2). `--about` prints the version and the upgrades' names.
- **A record is published whole (1.8):** written under a name of its own, closed and checked, and only then given its name, before its run's line goes in the summary, and the summary is closed and checked too.
- **The long job checks each part before it believes it (1.1, 1.2, 1.10).** Each part is read and checked on its own as it's finished and again on every resume and every check: one first line naming its own seeds, lean and version, one closing line counting its own rows, one row for each of its seeds, a whole record for each run that won or fell, and no file left half-written. Each part is bound to the job's copy of the tool by a `part.txt` naming the tool's hash and the part's words, the copy is hashed against `job.txt` before it's used, and `job.txt` takes the version and upgrades from the copy itself, with no commit, which nothing proved. A resumed job that finds a finished part wrong stops and changes nothing. Verdicts come only from a job with no problem. `-Check` checks a job's folder reading only, and its planted faults are in `tests/longjob`. Bad `-Seeds`, `-Part` and `-Workers` are refused before anything is made. `docs/LONGJOB.md` says the rest.
- **The tally counts time played (1.7):** its rates are by the steps the record's own steps played, not the clock a skip jumped, and a record the dev screen helped says so. Each swoop is followed to its end: it hit, missed, crossed a caver nothing could hurt, or was cut short by the run's end or the record's. "Dodged" is gone, since a tally can't say a person dodged. Records never lit are counted apart from those still going.
- **The arc (1.9, 3.2).** A whole turn is drawn closed, with no sides, whichever way it's aimed, and a new run's arc takes its own aim at once, even straight from the pause screen. The arc shows where the next swing will go and its twin where that swing's Backswing will follow; it doesn't show a Backswing already waiting from the last swing, as `docs/DESIGN.md` and the look's README say, and tests compare it with the real swing at exact reach, in a tie across kinds with the bat's id lower, and with the target changing during a Backswing's wait.
- **The check of borders holds the bot's headers by name (2.1),** whether written in quotes or angle brackets, with angle-bracket faults planted.
- **A frozen bot run (3.1).** CTest's `batch` has every build's batch tool, Windows's and Node's, play seed 64 afresh, with the cards at random, into a folder emptied first, and fails unless its summary, its record and the record's fingerprint are those frozen in `tests/batch/frozen`. It steers, takes five cards and falls at 2:32. It was frozen last, once the bot's changes were in. The replay tool itself runs in CTest too, in Node as on Windows, refusing the 0.4.0 record and tallying (4.1).
- **The documents (4.1, 4.3)** say Node skips seven tests, that a throw ends the batch tool in Node, and that the check of borders reads the bot's folder. The standing-still aim reads: a bot that stands still falls within 3 minutes on average, and at least 9 runs in 10 fall by then. Over seeds 1 to 500 it fell at 1:56 on average, and 463 of 500, 92.6%, by three minutes, so it's met.

**The job, after.** Findings 1.3, 1.4 and 1.5 change what the bot does, so they change what a batch plays, though not a single recorded run. With all three in, the win aim's batch was played again over seeds 1 to 2,000, in six parts at once, from a frozen copy of the Release batch tool:

| Over seeds 1 to 2,000 | Decision 34 | Now |
|---|---|---|
| Won, taking the cards at random | 816, 40.8%, 38.6% to 43.0% | **859, 43.0%, 40.8% to 45.1%** |
| Of seeds 1 to 1,000, and 1,001 to 2,000 | 402 and 414 | **441 and 418** |
| Fell, on average, at random | 6:49 | **7:02** |
| Won, taking the cards by the bot's rules | not played | **1,171, 58.6%, 56.4% to 60.7%** |
| Fell, on average, by the bot's rules | not played | **7:29** |

The ranges are 95% ones. Every run of both batches won or fell, none still going or crashed, and each part's records were all written whole. Seed 64 played the same in the batch as the frozen run of CTest's `batch`, line and record. Taking the cards at random, the bot now wins 43 runs in 100, inside the aim of 4 to 6 in 10 by more than it was, though its range still reaches the floor. Over seeds 1 to 100, tallied with `replay --tally`, it won 43, was hit by 14 swoops of 5,943, 0.2%, and the bats dealt 0.8% of its damage, where decision 34's bot won 41, was hit by 10 of 6,089 and the bats dealt 0.5%; it took 13.9 damage a minute, against 16.4, and felled 40.9 creatures a minute, against 53, so the bot that sees less fights a little less and lasts a little longer. Taking the cards by its own rules it wins more, as base-rules did against base-random in the long job, 516 to 402. The long job's take and never verdicts, and decision 34's, were judged by the bot before these fixes; whether to play them again is the owner's to decide.

**The old long job, checked.** The new checks of 1.1, 1.2 and 1.8 were run on the long job of November 27 and 28, in `C:\Temp\wickstand-longjob`, by `-Check`, reading only. Its frozen copy of the tool still matches the hash in its `job.txt`, and every one of its 260 parts passes every check of a part and every check of a batch but one: none has a `part.txt` binding it to the tool, since the job ran before binding existed, so the check finds 260 problems, one a part, and, as it should, measures no aim and judges no upgrade. Its parts are whole, then, by every check that can be made of them, but can't prove which tool played them, beyond the copy kept beside them. The long job itself wasn't run.

**Why:** The review found ways for a bot's balance runs to be believed when they shouldn't be: a bot that saw a crawler whose eyes the screen didn't show, and dodged a bat it had seen fly away; card draws that a press's timing could shift; a long job that could certify parts that disagreed, or that a different tool had played; and a check of the batch that passed if the tool wrote nothing. The owner's decisions keep the bot a person, at the least the screen always shows, and the checks now prove what they claim.

## 36. The Results in Their Own Time, Clear of the Scene, and What the Bot Sees in a Shadow

*November 29, 2026*

**Decided:** On the lead's brief, from Chapter 29's look check, in the lead's evidence for Chapter 29, which found the run's end the one screen that reads worse than a look the owner approved, and the bot seeing a creature in a stalagmite's shadow. No rule or number of the game changed, so every golden run's fingerprint stands and the version stays 0.5.0. No file of the contract changed either.

- **The results come in their own time,** as the design has them: 3.4 seconds after a fall, 4.5 after a win, while the scene of the run's end plays with the HUD up, the lamp guttering out and the eyes closing in, or the banner, the swelling light and the sparks flying in. Enter after the first second skips ahead to them, and on them Enter goes again, so one press never does both, and only Enter does either. Back quits throughout, where the game can. This ends decision 23's stand-in, under which they came as soon as Enter could go again, a second after the end.
- **The view drifts up as they come,** after a fall and after a win, as the prototype's did, so that the caver lies 92 pixels below the view's middle, below every line of the results. The drift eases over a second, and then the words fade in over 0.4 seconds. The prototype faded its words in while its view drifted, which here let the eyes round a fallen caver pass under the upgrades for half a second, so the words wait for the drift.
- **The results list the upgrades taken,** under the runs won, by `drawTaken`, the code that lists them beneath the cards and on the pause screen, in the cards' four columns, each with its icon, name and levels. Fewer than four are set in the middle, and with none taken, nothing is listed.
- **Every line of the run's end is placed in `look/fit.h`, and a test holds it clear of the scene.** The heading, the line of how long the caver lasted and the tally moved up 10 pixels, so that with all five rows of the tally and all twelve upgrades in three rows, the lowest line ends at least 47 pixels above the caver, and the line on how to go again starts 47 below it, as it stood before. 47 pixels is how far the scene can reach after a fall: the helmet rolls 9 pixels from the caver, now `kHelmetRolled` in `flow/shown.h`, and once the lamp is out, the eyes shine no farther than 37.7 pixels from it, `eyesReach(0)`. After a win, the creatures have fled, and only the caver stands there, in its light.
- **The drift is the look's own,** on the results only, where the bot presses nothing and a batch has stopped, so the view in `flow/shown.h`, which the bot sees by, doesn't follow it.
- **What the bot sees in a shadow stays as it was.** The brief said the bot sees a creature in a stalagmite's shadow though the screen draws it dark, and asked for it to be unseen to the bot, as to a player. But the screen doesn't hide it: its body is dark there, but its eyes shine, as they do in the dark beyond the light, at 35% of their brightness inside 85% of the light's reach and at their full brightness nearer its edge, which is what the design's "What lies in a stalagmite's shadow is in the dark too" says. By decision 35, eyes shining are what the bot may see, so the bot seeing that creature was already what a player sees. The one difference left is a blink, 0.14 seconds, when nothing of it shows, and through which the bot, by decision 35, would remember it where it was. The job first did as the brief asked, hiding the eyes in a shadow inside the light from the look and the bot alike, by shadows worked out in `flow/shown.h`, with the shadows' sides moved onto the lines from the lamp past each stalagmite's sides. That made the wedges harsher, and its batch won 790 of 2,000, 39.5%. The lead, told what the screen draws, decided to undo it: the look and the bot are as they were in a shadow, the shadows are drawn as before, since moving their sides changed what the screen shows by as much as 21 pixels beside a big stalagmite with the caver against it, and the design's line is as it was.

**The job, after.** With the shadows undone, nothing the bot sees changed, and the win aim's batch was played again over seeds 1 to 2,000, the cards at random, in ten parts of 200 at once, from a frozen copy of the Release batch tool, to show it:

| Over seeds 1 to 2,000, the cards at random | Decision 35 | With the eyes hidden in a shadow, undone | Now |
|---|---|---|---|
| Won | 859, 43.0%, 40.8% to 45.1% | 790, 39.5%, 37.4% to 41.6% | **859, 43.0%, 40.8% to 45.1%** |
| Of seeds 1 to 1,000, and 1,001 to 2,000 | 441 and 418 | 402 and 388 | **441 and 418** |
| Fell, on average | 7:02 | 6:54 | **7:02** |

The ranges are 95% ones. Every run won or fell, none still going or crashed, and every record was written whole. It counts exactly as decision 35's batch did, as it should, since nothing the bot sees or does differs from decision 35's bot. CTest's frozen run of the bot, seed 64 with the cards at random, was played again last, as `tests/batch.cmake` says, and it's the one frozen before, byte for byte: it steers, takes five cards, falls at 2:32 and replays to `65fd751de7a0e03a`, so `tests/batch/frozen`, its planted faults and the check are as they were, and the batch played seed 64 the same.

**Why:** The run's end was the one screen that read worse than both its references, with the save's two lines and the Elder line on the caver and among the fallen caver's eyes, and the design already asked for the drift, the upgrades taken and the timing. Doing them as the prototype did, with every place in `fit.h` and a test of what they must stay clear of, keeps it readable whatever a run leaves on the screen. In a shadow, the bot sees what a player sees, a creature's eyes, so hiding them would have made the wedges harsher for the player to close a gap the bot didn't have.

## 37. Ready to Ship: the Version on Show, a Crash Log, and the Release in One Script

*November 29, 2026*

**Decided:** On the lead's brief for Chapter 30, Wickstand is made ready to ship, as its sibling Wickdown is in the same chapter. It was a brief and a review, with no contract first, so each test was written before its code. No rule or number of the game changed, so every golden run's fingerprint stands and the version stays 0.5.0, and no file of the contract changed. Where the brief left a choice, these were made:

- **The version on show.** The title shows "Version 0.5.0", small and dim in its bottom right corner, below the lines on how to play and clear of the note at the foot, by `fit::versionLine` in `look/fit.h`, whose test holds it to its place. The game makes two logs, and both name the version: SDL's, which goes to the debugger, to the console of whatever started the game, or to a browser's console, begins "Wickstand 0.5.0 starts" and says "Wickstand 0.5.0 drew its title" once the title is first drawn; and every crash log names it on its second line.
- **A crash leaves a log.** Each of SDL's four callbacks does its work inside `guarded`, in `main.cpp`, which catches any error that comes out of it, leaves a crash log, `crash.txt`, in the saves folder, says so in SDL's log, and returns that the game must stop. On Windows, `catchFaults`, in `app/crash.h`, does the same for a structured exception that nothing handles, such as a read of memory that isn't the game's, and for `std::terminate`, as the game ends. The log holds the game's version, the run's seed, the steps and calls its record holds, what the game was doing, the error on one line, and the run's record. Its text is the flow's, `flow/crash.h`, so that the tests and the replay tool use it without SDL.
- **Nothing about the player or the computer.** The log writes no path of its own. In the error's own words, the saves folder, the game's folder and the player's home folder are written as `<saves folder>`, `<game folder>` and `<home folder>`, and the user's name, from the home folder's last part and the `USERNAME` and `USER` variables, as `<user>`, whatever case their letters are in and whichever way their slashes lean, the longest first (`withoutPlaces`). A fault names its code and the module it came in, by the module's file name alone, with how far in, such as `Wickstand.exe+0x1a2b`. Nothing else is gathered: no computer's name, system, graphics card or time.
- **To the moment before the error.** The run notes each call in its record before making it, so an error during a call, as the flow steps the run or takes a press, which `inCall` marks, has been noted already, and the log's record leaves that call out, a row of steps losing its last step (`beforeLastCall`). An error elsewhere, as in drawing or in the sound, keeps the whole record. The replay tool reads a crash log as the record it holds, from its line `wickstand record` on, so `replay crash-1.txt`, `--seconds` and `--tally` play it to the moment before the error.
- **The next start tells of it once.** It renames `crash.txt` beside the others, as the first free of `crash-1.txt`, `crash-2.txt` and so on, keeps the folder in the browser's storage where it's kept there, and its title says, under the best time, "Last time the game stopped on an error." and, on a second line, "Its log is %APPDATA%/Wickstand/Wickstand/crash-1.txt". At first it was one line, but Part 6's look check, on November 30, found it 1,014 of the window's 1,280 pixels wide, breaking the title's narrow centred column, so it was split a sentence to a line, 10 units apart, as a card's sentence is, by `fit::crashLines`, each line inside the title's column, `fit::kTitleWidth`, as wide as its widest line on how to play, and the first standing 2 units higher, at 132, so that both end above the caver, as the test held the one line before. A place still too wide for the column, as a long `--save-folder` can make it, breaks after a slash, or between its letters where a folder's name alone is wider, and its lines run on down the title. The words are still `kCrashTold`'s, said once in `look/words.h`, broken where its first sentence ends. The slashes lean forward, since the font has no backslash, which Explorer reads all the same, and a folder given by `--save-folder` is named as it is. Later starts find no `crash.txt`, so they say nothing, and every log is kept.
- **What may leave nothing.** A fault deep inside a driver, or one that leaves too little of the program to run, such as the stack used up or memory past mending, may end the game before the log is written, and so may a fault on the sound's thread while the main one changes the record. The filter for faults is tried by hand only, since the tests' own process can't fault and go on; the throw is tried by a test.
- **In a browser,** a throw isn't caught, since Emscripten builds code to catch one only when told to, and a fault in WebAssembly is a trap that ends the program, so an error stops the game there with no crash log. The page says "The game stopped on an error", with the last line logged, and that reloading the page starts it again, with the best time and runs won kept, since the save is kept in local storage after every write. It can't be tried there, so the crash's test is skipped in Node, by `WICKSTAND_CATCHES_THROWS`, as a batch's crash is.
- **The release is one script,** `release.cmd`, which sets up Visual Studio's and Emscripten's tools by `tools/tools.cmd`, which `check.cmd` now shares, configures and builds `windows-release` and `web`, makes their folders by `tools/release/release.cmake`, and checks them by `tests/release.cmake`. In `out/release`, `Wickstand-0.5.0-windows` holds `Wickstand.exe`, `SDL3.dll`, `LICENSES.txt` and `README.txt`, and `Wickstand-0.5.0-web` holds `index.html`, `index.js`, `index.wasm`, `LICENSES.txt` and `README.txt`. `check.cmd` runs it last, once every preset has passed, and then the release's check on planted faults and on folders that hold nothing. Without Emscripten there's no release, and the check's end says so.
- **The notices come from this computer's own copies,** never the internet: SDL's own from `third_party/SDL3/LICENSE.txt`, for Windows' SDL 3.4.4, whose package holds no other; and what SDL carries from the source of SDL 3.4.2 that Emscripten built the web's SDL from, in its cache in `C:\_tools`, which the script only reads. Which pieces each build carries was read from SDL3.dll's own strings and imports and from the list of SDL's sources in Emscripten's port: HIDAPI, under the BSD-style license, the second of the three it offers; yuv2rgb; stb_image, under the MIT license, the first of the two it offers; Khronos's headers; and on Windows, where SDL3.dll uses no C library of Visual C++'s, Sun's fdlibm, SDL's own math library, and Microsoft's DirectX headers. Doug Lea's malloc, miniz and SDL's CRC code are in the public domain and ask for no notice, which `LICENSES.txt` says. The web's also holds Emscripten's notice, musl's, its C library, and LLVM's, for libc++, libc++abi and compiler-rt. The game's font, pictures and sounds are made in its own code, so no typeface or recording asks for one, and doctest is in the tests only.
- **The Release build carries Visual C++'s runtime inside each program** (`/MT`), where Debug builds, and so `windows-asan`, keep its DLLs. Before, the shipped `Wickstand.exe` needed `MSVCP140.dll`, `VCRUNTIME140.dll` and `VCRUNTIME140_1.dll`, which a PC without Microsoft's Visual C++ Redistributable lacks, and this PC has, so starting it away from the project couldn't have shown it. So the release's check reads what `Wickstand.exe` and `SDL3.dll` import, with Visual Studio's `dumpbin`, and fails on any DLL that's neither Windows' own nor the folder's, and it found those three before the change. The golden runs, and the same run's check of `windows-release` against the web, show the change made no run differ.
- **The release's check** copies the Windows folder to the temp folder, starts its game from there unseen and silent, under SDL's offscreen video and dummy audio drivers, with its save in a folder of its own there, stops it after six seconds, since nothing can press a key, and passes only if its log says it drew its title and it left no crash log. It checks that each folder holds just its files, that each `LICENSES.txt` holds each part's notice and each `README.txt` the version and the controls, and that the web folder holds every file its page names, and the WebAssembly its script loads, each the same as the web build made it. It doesn't open the page in a browser: the web's tests run in Node with every build, and headless Edge tried the page before (decisions 27 and 30).
- **The players' READMEs,** `tools/release/README-windows.txt` and `README-web.txt`, with the version filled in, say what the game is, how to start it, the keyboard's and the mouse's controls as `docs/DESIGN.md` gives them, that there's no gamepad yet, where the save and the crash logs are kept, and that a crash log holds nothing about the player. They don't mention the dev screen, which "Still Open" leaves open.

**Why:** A player's bug report is worth only what it carries, and a crash that leaves nothing carries nothing. A crash log holding the record turns a crash into a seed and a record, as the dev screen does a bug found in play, and leaving out the call the error came in means the replay stops just short of it, rather than crashing the tool too. Writing the player's places as stand-ins, rather than leaving the error out, keeps what the error says while sending nothing of theirs, and a log of a fixed name, renamed as it's told, tells once without a second file to keep in step. A release made by hand drifts, and a check that starts the game on this PC from the build's own folder proves only that this PC can run it, which is how the runtime's DLLs went unseen. Gathering the notices from the copies the builds were made from, never from the internet, means each notice is the one for the code that ships.

## 38. What Part 6's Review Changed

*November 30, 2026*

**Decided:** On the lead's brief, from Codex's review of Part 6, `docs/reviews/part6.md`, with the owner's decisions on findings 1.1, 1.3, 1.4, 1.6, 1.7, 1.8, 1.9, 3.1 and 4.1. Each fix has a test that the code before it fails, or, for the fault's path, that the code before it couldn't run, having no child process to fault. No rule or number of the game changed, so every golden run's fingerprint, the frozen batch and every stored record stand, and the version stays 0.5.0. No file of the contract changed.

- **A crash log never carries an error's own words (1.1).** What went wrong is always one of the game's own phrases, in `flow/crash.h`: "an unexpected error" for any error the game catches, since it raises none of its own; "a fault", with its code and how far into the game's program or SDL3.dll it came, as numbers, or "outside the game's program and SDL3.dll"; and "std::terminate, as for a throw that no code could catch". A fault's module is found by where the start found the two in memory, not by asking Windows, and named by those fixed words, never by a file's name. So nothing needs finding and replacing, and `withoutPlaces`, `placesToHide` and the stand-ins went. The error's own words go only in SDL's log, which stays on the computer. The Windows README now says exactly what a log holds, and no more.
- **To its last finished call (1.2).** The flow keeps a crash log ready, a `ReadyLog`, which the app hands it: after every call it makes on the run that finishes, a step, the lamp lit, a card taken, a dev screen's call or a new run's first call, the log follows the run's record. So a call an error came in is never in it, a call that finished is never taken out of it, however much of the flow's work after it was left undone, and a new run replaces the old only once its first call has finished. `inCall` and `beforeLastCall` went with the old way.
- **The fault's path (1.3).** The log's text is made ready while the game is well: the record's text up to its last call is kept once, and only added to, and two copies of the lines that change with a step, the counts and the last call's line, are filled in turn, the one last made whole handed out. A fault, on any thread, only writes that text out, with Windows' own calls, `CreateFileW`, `WriteFile`, `FlushFileBuffers` and `MoveFileExW`, behind one guard, an atomic that holds the writing thread's number: a second fault on that thread ends the game at once, and one on another waits for the first to end it. Then `TerminateProcess` ends the game, with no dialog of Windows', where `std::abort` once could have shown one. Nothing on that path allocates, locks or logs, though Windows' file calls may use its heap inside them, so a fault inside Windows' own heap may still leave nothing. An error the game catches writes the same text by the same path, and returns that the game must stop whatever happens. It's proved by real faults, in `tests/app_fault_tests.cpp`: the test program starts itself again as a child, given `--fault-child`, which plays the game with the game's own filter and faults, on the game's thread, on another, by `std::terminate`, and with a saves folder that can't be written; each must end within ten seconds, and each but the last leave its log whole. They're skipped where one program can't start another, and under AddressSanitizer, which takes every fault for itself.
- **A log cut short (1.4).** A crash log is written to a file of its own, `crash-<process>.part`, and given its name, `crash.txt`, only once it's whole and closed, never in place of another. Its last line, "the crash log is whole", says so, and the replay tool replays a crash log only with it, refusing one without, with a plain message, never in part. Its own lines, the seed, steps and calls, must agree with its record too. The next start renames `crash.txt` beside the others, never in place of one, and any `.part` left whole, as when `crash.txt` was taken, and leaves one cut short as it is. When 999 are kept, the oldest by its time goes to make room, so the newest is always told.
- **The browser's note (1.5).** The page hears the errors the game meets as it runs, as well as a script that can't load: a WebAssembly trap, which Emscripten's runtime throws on in a frame without calling `onAbort` or `onExit`, or an error in the game's own script, shows the note and keeps the first reason given; another script's error, such as an add-on's, doesn't. CTest's `page` check, `tests/page.cmake`, runs the page's script in Node against stand-ins for its note and canvas, with a real trap, on a planted fault and on nothing.
- **The run's end (1.6 and 1.7).** The flow now times the results itself: `resultsUp` when they come, `resultsFor` as the view drifts up over a second, and `wordsFor` as their words fade in over 0.4 seconds, which the look draws by. The words wait for the drift, and for the scene to settle by the run's own steps, however the frames come: after a fall, until the lamp is out, 2.6 seconds of the run after it, and after a win, until its light has swelled, 2 seconds. Enter goes again only once the words are in full, `canGoAgain`, so it never goes again in the press that skipped, or before a frame showed them. Space is a command of its own now, `Choose`, which does as Enter does everywhere but at a run's end, where it does nothing, as decision 36 gave Enter alone. The first Enter after the first second still skips the end's scene. Without a skip, nothing changes: the results come at 3.4 and 4.5 seconds, and the words follow the drift. Skipped at the earliest, a fall's words came at 2 seconds with the lamp still lit, the eyes round the caver reaching past the 47 pixels the layout's test allows, and after a stalled frame sooner still in the run's time; now they wait for the lamp to go out. No panel was added behind the words. The pictures, before and after, are in `%TEMP%\wickstand-results-pictures`.
- **The crash log on the title (1.8).** The title keeps its two lines, and no more: the second is "Its log is" and the place, which, too wide for the column, keeps its start and its file's name, with "..." in its middle, by `fit::crashLines`; any letter the game's font lacks, such as one beyond ASCII, shows as "?". SDL's log names the place in full.
- **The notices (1.9 and 3.1).** `tools/release/release.cmake` holds the release's inventory, and each notice says which copy it was read from. A file that names its license only, as `d3d12.h` names MIT with its copyright line, gets that line with the license's standard text, MIT's written out in `tools/release/MIT.txt`; Khronos's Vulkan and EGL headers, which say Apache 2.0, get their copyright lines and the Apache License's text; OpenGL's headers MIT's, and Mesa's notice is added. The web leaves out HIDAPI's backends and SDL's own malloc, which Emscripten's SDL doesn't build, as its port's recipe and config show, and names its allocator, Emscripten's own dlmalloc. Every SDL notice but SDL's own was read from Emscripten's SDL 3.4.2 source, the only SDL source here, and the lead confirmed them against SDL 3.4.4's source, the revision SDL3.dll carries, byte for byte, as `evidence\ch31\sdl-3.4.4-notices.md` records. The release's check holds each notice to an approved hash, in `tests/release/notices.txt`, so a body cut with its copyright line left in is found.
- **The release's check (3.2 and 3.3).** The game logs that it drew its title only once `SDL_RenderPresent` has shown it. The check starts the Windows folder with only Windows' own folders on its PATH, and it must still be running when the check stops it; `dumpbin` must read both programs and name their DLLs. The web folder's page, script and WebAssembly are copied by name and each compared with the web build's. New planted faults: an unexpected DLL import, a program `dumpbin` can't read, a game that logs its title and exits with an error, one that starts only with a folder outside Windows on its PATH, a page changed with its script's name left in, a notice's body cut, and an LLVM section missing.
- **The credit (4.1).** It's settled: decision 22 of the book's plan gave the line both READMEs and both notice files carry, "Made by John Horton for the book Building C++ Games with AI", with the book's repository's terms, and no paragraph of copyright terms. It was committed in `2d6b4e9`, and the last commit before this job is `ccee6c3`.

**Why:** A list of a player's places to find and replace is only as good as the list, so a crash log that never writes an error's words has nothing to miss. A log made ready while the game is well is the only kind a fault can write safely, and a log that says it's whole, and is only named once it is, can't pass for a shorter run. Timing the results' words by the run's own steps keeps them clear of the scene the layout's test assumes, without changing the run's end the owner approved.

## 39. Wide Swing Takes Bigger Steps

*November 30, 2026*

**Decided:** The owner's decision, after his sixth playtest, on the lead's brief: Wide Swing has two levels, not five, and each widens the pick's arc by 120 degrees, not 48, so the arc is a full circle at level 2. How often it's offered stays 2, as it was. Nothing else in the game changed.

- **The numbers,** in `tuning.h`: `wideSwingDegrees` is 120, and Wide Swing's most levels 2. The design's table says "The arc is 120 degrees wider, making a full circle at level 2", as do the comment beside the number and the rules' test that quotes it, and the upgrades' levels now come to 42 in all, not 45. The sentence on the card, "Your pick sweeps a wider arc.", names no number, so it stands; the number beneath it reads 120 > 240 on the first card and 240 > 360 on the second, with two pips.
- **Backswing's twin meets the swing with one level,** each stretch 240 degrees wide, so with Backswing the arc is one ring from Wide Swing's first level, and without it from its second. Before, that took two levels with Backswing and five without (decision 34). `docs/DESIGN.md` says so where it describes the arc.
- **The arc on the screen and the bot's sight follow by themselves,** since both are `pickArc`'s, in `flow/arc.h`, which works the arc out from the tuning as the rules' `statsFor` does. Its test against `statsFor` now runs every level each upgrade has, up to its most, and a new test holds Wide Swing's steps: 240 degrees at the first level, a whole turn at the second, and one ring at the first with Backswing. It failed before the change, as did the rules' test of the new sentence and the test that every upgrade at its most adds up as the table says, which now sets Wide Swing at 2. The bot reads only the arc's reach, which Wide Swing never changes, and its sight's test now holds that at every level of Wide Swing, with Backswing and without. The look's test of the arc's stretches now measures them at the new widths.
- **The version is 0.6.0,** since a run that takes Wide Swing now plays differently. The documents say the version changes but not to what, so it's the brief's. Every stored record names 0.6.0: the golden runs, the replay check's and the same run's planted records, and the batch check's frozen and planted runs. The record in `tests/old_records` stays as it was made under 0.4.0. The save's test of versions newer than this one now starts at 0.6.1.
- **No golden run's fingerprint changed.** None of the six takes Wide Swing: replayed under the old tuning and the new, each reaches the same levels and the same fingerprint, with no level of Wide Swing, so only their version lines changed. Nor does the batch check's frozen run of seed 64, which takes Quick Hands, Long Haft, Stout Heart and Lodestone, and replays to `65fd751de7a0e03a` as before, nor any planted record.
- **A record made before the change** names version 0.5.0, so the replay tool refuses it, `--tally` too, saying that a record replays only on its own version: the dev screen's saved records, crash logs and John's playtest records among them. To replay or tally one, build a commit of 0.5.0, such as `ccee6c3`. A save written by 0.5.0, with the best time, the runs won and the sound, is read as an older version's and kept. A 0.5.0 game given a save 0.6.0 has written sets it aside as newer, as `save-newer.txt`, and starts with a fresh one.

**Measured, as decision 34 measured every upgrade.** With the bot as it is, decision 35's, which sees only what the look shows, three batches were played with the batch tool, from a frozen copy of the Release tool built from this change, the cards at random as the long job takes them: seeds 1 to 1,000 with Wide Swing always taken, `--take wide_swing`, and never taken, `--shun wide_swing`, and seeds 1 to 2,000 with no lean, for the win aim. The take batch is judged against the never batch seed by seed, as decision 34 judged each upgrade's: better or worse when the difference between the seeds only one of the two won, squared, is at least four times their number, and the same otherwise. Every run of the three batches won or fell, none still going or crashed, and every record was written whole. The batches are kept outside the repository, in the system's temporary folder, with the pictures of the arc in a run, before the change and after, at each level of Wide Swing, with Backswing and without, taken with the look check's picture program.

| Wide Swing, over seeds 1 to 1,000 | Decision 34: 48 degrees a level, five levels | Now: 120 degrees a level, two levels |
|---|---|---|
| Won, always taken | 301 | **408** |
| Won, never taken | 475 | **513** |
| Seeds only each won, always to never | 119 to 293 | **142 to 247** |
| Verdict and z | worse, −8.6 | **worse, −5.3** |
| Always taken, 3 to 8 runs in 10 | yes | **yes** |
| Fell, on average, always and never taken | not given | **7:02 and 7:20** |

| Over seeds 1 to 2,000, the cards at random | Decision 34 | Decision 35 | Now |
|---|---|---|---|
| Won | 816, 40.8%, 38.6% to 43.0% | 859, 43.0%, 40.8% to 45.1% | **924, 46.2%, 44.0% to 48.4%** |
| Of seeds 1 to 1,000, and 1,001 to 2,000 | 402 and 414 | 441 and 418 | **467 and 457** |
| Fell, on average | 6:49 | 7:02 | **7:10** |

The ranges are 95% ones, worked out as decisions 34 and 35 worked theirs.

- **Always taken, Wide Swing now wins 408 runs in 1,000,** up from 301, well inside the aim of 3 to 8 in 10 and no longer nearest its floor. Of the 1,000 runs, 610 took both levels, 284 one, since the run ended before a second was offered, and 106 none, never offered it, and those 106 played exactly as the never batch's same seeds, line for line.
- **It's still worse taken than never, but by much less:** z of −5.3 against −8.6, and the seeds only one batch won 142 to 247, where they were 119 to 293. It doesn't overshoot: always taking it doesn't beat never taking it at all.
- **The never batch is the bot's, not the change's.** A run that never takes Wide Swing never meets the change, since a level it never reaches is all that differs, and all 1,000 seeds of the never batch, played again by a frozen tool built before the change, came out the same, line for line, and record for record but for the version line. So the never batch's rise, from 475 to 513, is decision 35's bot, which sees less and lasts longer; decision 34's never batch was played by the bot before it.
- **Taking the cards at random, the bot now wins 924 runs in 2,000, 46.2%,** up from decision 35's 859, 43.0%, with the same bot, so the change alone gained it 65 runs. It's inside the aim of 4 to 6 in 10 by more than before, and its range, 44.0% to 48.4%, no longer reaches the floor. Most of that is likely the cards it no longer spends: before, a card drawn at random could be Wide Swing up to five times a run, each a pick that bought little, and now it's never offered after its second, so those picks go to other upgrades.
- **What's left is the bot's limit, not a number.** The bot plays a careful beginner, keeping the swarm out beyond its reach, which likely leaves few creatures where 240 or 360 degrees would hit and 120 wouldn't; John fights inside the swarm, felling about 190 creatures a minute to the bot's 40 to 50. No other number was tuned, as the brief said. Were Wide Swing to be moved again for the bot's sake, the next step on the same line would be one level that makes the arc a ring at once, costing a single card, as Backswing costs one; but the lead's rule since decision 34 is that John's play is the measure, and his next playtest is where to judge it.

**Why:** John's sixth playtest: "If the striking arc moves automatically, isn't it 180 degree coverage by default? ... Never taking wide swing felt like it was free and meant I could spend level ups on other things." The pick aims itself at the nearest creature within reach, so its 120 degrees already cover what a player most needs, and 48 more rarely caught a creature the swing would have missed, while each level took a card that could have bought something else. The numbers had said the same: decision 34 found Wide Swing the worst of the twelve upgrades, 301 runs won of seeds 1 to 1,000 when always taken against 475 when never, worse at a z of −8.6. Two bigger steps make each card buy a change a player can see, a ring at the second, or at the first with Backswing, and cost three fewer cards to finish.

## Still Open

- **Where a player finds a run's record to send.** The rules can write one down, and the dev screen saves one beside the game, or hands one over as a download in a browser, for us, but the design doesn't yet give the player a way to save or send it.
- **The pick's arc parts from the pick, and stays so.** John's seventh playtest, on November 30, found the arc of decision 34 still wrong, and a poor mechanic: the pick sometimes strikes a creature outside it, and the arc sometimes moves. By decision 24 of the book's plan it's left as it is, a failure the book tells and a challenge for its reader to fix. On a long-term project the owner would keep the arc and fix it. As the lead read the code, they part in three ways. `strikes()` in `rules/pick.cpp` strikes any creature touching the caver, whichever way the swing goes. It also strikes a creature with any part of its body in the sweep and its edge within reach, where the arc is drawn only to the reach. And the pick picks its target only when it's ready to swing, while the arc follows the nearest creature from moment to moment, turned on the screen by `ArcAim::follow()`. Its test holds `pickArc()` to the rules' aim at one instant only.
- **Whether the shipped game keeps the dev screen** is settled, by decision 22 of the book's plan: it stays in the release, unmentioned in the players' READMEs, since the owner's playtests run from the release and save records with it. A player who presses F1 can give the caver any upgrade. Chapter 30 of the book tells a reader how to leave it out of a real release.
- **On what terms Wickstand itself may be shared** is settled, by decision 22 of the book's plan: both READMEs and both notice files carry the line "Made by John Horton for the book Building C++ Games with AI", with the book's repository's terms, and no paragraph of copyright terms (decision 38). The Release build's Visual C++ runtime is Microsoft's, under Visual Studio's terms for code built into a program, which ask for no notice in `LICENSES.txt` but are the owner's to read.
