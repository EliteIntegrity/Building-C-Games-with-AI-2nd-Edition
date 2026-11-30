# My Review, Chapter 3

10 November 2026. Written as the evening went, step by step, and finished when the session ended.

## Step 1: The First Fight

Committed on `prototype` as "Prototype: a fight against the Pale Crawler" (da87bc4). The screenshots it took of its own work are in `shots-step1`.

- **"Quickly" wasn't quick.** One casual prompt became 4,880 lines in 16 files, in 71 minutes and about 529,000 tokens. "Surprise me with the details" was read as permission to polish: art drawn in code, a lamp-lit cave, animations, screen shake, sounds made from sine waves, and help boxes. It looks far better than programmer art.
- **A standing order had a price.** "Don't add or download a library without asking" stopped it adding a font library. It couldn't ask in the middle of the job, so it wrote its own font and shape drawing instead, about 820 lines. A rule written for a careful project cost a vibe session a great deal. (Our builders run to the end without stopping to ask, unlike an interactive session, and the chapter should say so.)
- **It kept the rules apart from the screen, unasked.** `battle.cpp` is "the rules only", at 183 lines. The bulk is `game.cpp`, at 1,510 lines: the screen, the animation and the input together. That's the file to watch as the evening layers on features.
- **It built its own instruments.** A `--shots` mode plays a scripted fight in a hidden window and saves ten pictures, which it used to check its own drawing. It also simulated 20,000 fights per strategy without being asked, and reported that the fight can't be lost: two Braces cover any bite. That's useful, and it's a job nobody gave it.
- **It filled a gap sensibly.** The brief gave Trim the Wick "+1 Light" but never said what Light was for, so the Light starts at 0 and does nothing. It said so.
- **It followed the standing orders:** no line over 80 characters, warnings at level 4 with none reported, and a section added to `AGENTS.md` on the code's layout and the screenshot mode.

## Step 2: The Lamp

Committed as "Prototype: the lamp" (b0f2a39), with its pictures in `shots-step2`.

- **Much cheaper than step 1:** 16 minutes and about 104,000 tokens, because the scaffolding already existed. The prototype grew to 5,098 lines, and `game.cpp` grew by 145 lines to 1,655.
- **The rules stayed in the rules.** The lamp, the burn and the dark's extra damage went into `battle`, with a `sight()` that decides what the player may see. It even added a standing order of its own: the screen must never show more than `sight()` allows. That's the same rule as the real architecture's `seenIntention()`, reached without being told.
- **It answered the design question, unasked.** Simulating 20,000 fights again, it found that Trim the Wick doesn't matter yet: the Crawler dies before the lamp dims, and a practised player knows its pattern anyway. That matches the design's intention for a first enemy, and it's exactly the kind of finding Chapter 27's balance runs are for.
- **Its gap-filling differs from the design in two places.** The Light has no upper limit, where the design caps it at 10. And the losing screen's text changed to "THE CRAWLER WINS". Both are fine in a prototype, and both would be wrong in the real game, which is why the real game works from written rules.
- **It left the old screenshots alone,** because it hadn't made them in this job, as the standing orders say.

## Step 3: Drip Bats and Card Rewards

Committed as "Prototype: Drip Bats and card rewards" (f51aed5), with its pictures in `shots-step3`.

- **It built more than it was asked for.** The request was two bats and a card reward after a win. It also made the fights into an endless run, with health carried over, the fights alternating and a losing screen. That's the next request, half-done before it was made. The extra work was good, but nobody asked for it.
- **The big file is growing fastest.** `game.cpp` grew by 544 lines to 2,199, a third of the prototype. Several enemies, the reward screen and the end of a run all went into the one file that draws, animates and reads the mouse. This is the Vertical Extremes pattern, with `game.cpp` in the place of `main`.
- **The rules got tables.** Cards and enemies are now rows in tables in `battle.cpp`, and a new `run.*` holds the run. That's the start of data-driven design, arrived at in a hurry.
- **Its gap-filling made design decisions:** no healing between fights, an endless run, random offers with no skip, the dark's +2 stacking with anger, and support cards playable on anything. Each was a reasonable guess, and each is a decision the design should have made.
- **The pictures are still good,** but small faults are creeping in. The angry bat's "ANGRY: +2" sits over the bat, and the dead Crawler's segments still show "1"s behind the reward screen.
- **Its simulations are now real design feedback.** Runs end by slow attrition after about 10 fights if you attack and 27 if you guard, and which cards you pick hardly matters. A designer would want to know all three.

## Step 4: A Five-Fight Run

Committed as "Prototype: a five-fight run down to The Unlit" (3642246), with its pictures in `shots-step4`.

- **The boss looks the part.** The Unlit is a hunched shape of darkness whose arm reaches across the cave, with a five-stop track of the run at the top of the screen.
- **It chose the boss's numbers itself,** by simulation: Grasp 10 and 14, so that careful play wins about 84% of runs and reckless play about 3%. It also found that nobody dies before the boss, so the first four fights are only a warm-up.

## Reading the Prototype

At the end of the evening it's 6,753 lines in 18 files. It took 174 minutes and about 896,000 tokens.

**What it proved:**
- The fight is fun to look at and to play.
- The lamp works as a rule: dimming hides the enemy's plan, and the dark hurts.
- The run's shape works: fights, rewards, and a boss that decides it.
- Its look, drawn entirely in code, is good enough that John wants it compared carefully with painted art before it's replaced (decision 10).

**What it isn't** (each finding comes from the code itself):
- **One file does too much.** `game.cpp` is 2,415 lines, over a third of the game: the drawing, the animation, the input, the rewards and the run's screens. It grew by 145, 544 and 216 lines over the three follow-ups. That's the Vertical Extremes pattern, with `game.cpp` in the place of `main`.
- **Each new enemy means changing the screen in several places.** `game.cpp` has eight `switch` statements, four of them on the kind of enemy or the kind of move. The first two follow-ups each had to edit them, and a fifteenth enemy would too.
- **The cards are data, but rigid data.** Every card is the same set of fields: damage, damage in the dark, Guard, Light and draw. Blind Swing's one special case needed its own field, `damageInDark`. The design's statuses, Gear, triggers and conditions would each need another field, or another `switch`.
- **Its randomness isn't repeatable across computers.** It shuffles with `std::shuffle` and seeds from `std::random_device`, so the same seed would deal a different deck in the browser. A replay or a saved game couldn't work. This is exactly the trap Chapter 7's contract is written to avoid.
- **It has no tests,** apart from the simulations it wrote and then deleted.
- **Its gap-filling made the design decisions instead of the designer.** Light has no cap, there's no healing, Snuff does no damage, and support cards can be played on anything.

**Its good instincts** are worth keeping in the real game:
- It kept the rules apart from the screen from the first step.
- It invented `sight()`, the same idea as the real `seenIntention()`.
- It built its own instruments: the screenshot mode and the simulations.
- It always said what it had decided without being asked.

## Verdict

The prototype did its job: it found out whether the idea is fun, and it is. Its code isn't the place to build the real game, because every feature the design adds would go into the 2,400-line file or need another rigid field. Its look and its instincts are worth keeping. The branch stays as it is, for reference, and Chapter 4 starts again from `main`. Saved as stage 03.

**A correction, 19 November 2026.** The rework's writer of Chapter 3 found that the counters given here for steps 3 and 4 are running totals since the first follow-up, not each step's own cost: the harness's notices and the commit times on `prototype` agree that step 3 took about 21 minutes and 73 tool uses, and step 4 about 14 minutes and 83. The whole session was about two hours. The token figures were right.
