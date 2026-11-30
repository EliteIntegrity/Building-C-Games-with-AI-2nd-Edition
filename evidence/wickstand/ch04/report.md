# Wickstand's Architecture Proposal, Chapter 4

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder on `main` with the design committed as `fa13603`, its standing orders, leave to read the `prototype` branch with git, and the brief in `brief.md`, word for word: the first build's Chapter 4 brief, with the size set at about 8,000 lines. The harness's counters at its hand-back stood at 30 tool uses, 279,959 tokens and 1,029,124 ms, about 17 minutes. It changed no file. What it said, word for word:

---

I've read the standing orders, the design, the whole prototype (through git only) and the bot that measured the prototype for the design. I changed nothing in the folder. Here is the proposal.

---

# Wickstand: Proposed Architecture

The prototype started on one idea, and the real game takes it all the way: the rules of a run are a plain C++ simulation that knows nothing about windows, pictures or sound. The rules advance in fixed steps from a seed and report what happened as events. Every other part only reads them.

The game splits into seven parts whose dependencies run one way, and the build and the tests check that. One AI instance can work on one part without loading the rest, and two instances rarely touch the same file. The tests check the design's own sentences.

## What the Prototype Teaches

**Keep these.** Most can be carried over nearly as they are:

- **Rules with no SDL.** A program can play the game by calling one function. The bot that measured the prototype for the design shows how useful that is.
- **Pictures and sounds made by code:**
  - the font, icons and tiles in `art.cpp`;
  - the voices, echo and recipes in `audio.cpp`, with the whoosh unchanged, as the design asks.
- **The way it draws:**
  - one atlas and batched triangles;
  - the light drawn into a half-size texture and multiplied over the view;
  - glowing things added on top;
  - the view scaled up in whole steps.
- **The random numbers and vector math** in `mathx.h`, which use the PCG32 method.

**Change these.** Each one cost something:

- **One huge class.** A single `Game` class of about 1,950 lines held the rules, the effects, the menus, the words and the card layout. Every job had to load all of it, and any two jobs would edit the same file.
- **The look leaked into the rules**, in two ways:
  - The rules moved the particles, footprints, shake and banners. Those effects drew from the same random stream that flung the sparks, so adding a puff of dust changed where sparks landed.
  - The lamp's flicker was timed by a clock that also ran on the title screen, and it fed the light's reach, which the creatures react to. So time spent on the title changed the run.
- **Variable steps.** Each update advanced the game by the frame's length. A run played a little differently at different frame rates, and no run could be replayed exactly.
- **No way to measure from outside.** To find where the caver's damage came from, the design session had to copy `game.cpp` and add counters to it.
- **Scattered numbers.** The balance numbers sat inside function bodies all through `game.cpp`.
- **No tests**, only throwaway programs.

The parts below fix each of these.

## The Parts

| Part | What it does | May use | SDL | Lines, about |
|---|---|---|---|---|
| app | The program: SDL's callbacks, the window, input devices, speakers, saving | all the parts | yes | 500 |
| look | Draws each frame | flow, rules, art, base | yes | 2,500 |
| sound | Makes and mixes every sound | flow, rules, base | no | 800 |
| flow | Which screen is up and what each press does; runs the steps; keeps the record | rules, base | no | 450 |
| art | Draws the pictures and the font into memory | base | no | 900 |
| rules | The run itself | base | no | 2,400 |
| base | Vectors, angles and random numbers | nothing | no | 200 |

That's a little under 8,000 lines. The tests and tools add about 2,000 more.

- **Each part is a folder** under `src` and a library in CMake.
- **SDL stays in two parts.** Of the parts, only the look and the app link SDL, so an SDL include anywhere else fails to build. A test also checks that every `#include` follows the table.
- **Each part has a front** of one or two headers that the others may include. The rest of its files are its own business.

### Base

This part holds vectors, angles, easing, hashed noise and the seeded random numbers, taken from `mathx.h`. It uses only the standard library.

### Rules

This part decides everything that happens in a run, and nothing about how it looks or sounds.

- **The world is plain data.** It holds:
  - the chamber, laid out from the seed: its wall, its 48 stalagmites and the two lost cavers;
  - the caver, the crawlers, the bats, the sparks and the glowcaps;
  - the lamp, the upgrades taken and the tally.

  Each creature keeps one id number for life, so events can name it and the look can remember things about it.
- **Systems each advance one kind of thing by a step**, each in a file of its own:
  - the caver, the pick and the lamp;
  - the crawlers, with their crowding and the wait before a ring rushes in;
  - the bats: circling, the tell, the swoop, the flutter after it, and taking turns;
  - spawning: the minute-by-minute schedule, the rings, the pairs and the limit of 300;
  - loot: sparks, glowcaps and the lost lamps' oil;
  - upgrades: the stats from levels, and the weighted offer.

  A system takes the world, the numbers, its random stream and the event list, and nothing else. So a test can build a small world by hand and run just one system.
- **The run is the front**, and the only class the other parts use.
  - It owns the world, the numbers, the random streams and the phases: title, lighting, playing, falling, won and over.
  - Its step runs the systems in a fixed order, written down in one place.
  - Its whole interface: make one from a seed, light the lamp, step it with the way the caver is walking, read the waiting offer and choose a card, read the world, and take the events.
- **Events record what each step did:**
  - a swing and how many it hit;
  - a creature hurt or killed, or the caver hurt (by what, and how badly);
  - a bat's tell and swoop, and a ring;
  - a spark gathered, a new level and oil taken;
  - a drip, the fall and the win.

  They're plain structs in a list. The other parts read the world to see how things are, and the events to learn what just happened. The rules never call out to them.
- **All the numbers live in `tuning.h`.** It's one struct whose defaults are the design's values, each next to the design's words. Because it's a struct, the balance tool can try changed numbers side by side without a rebuild.
- **Time moves in fixed steps of 1/120 second**, and the rules never read a clock.
  - Pausing is simply not stepping.
  - A new level holds the run: steps do nothing until a card is chosen.
- **Random numbers come in separate streams** made from the run's seed: one for the chamber's layout, one for play and one for drips. The look and the sound keep their own. So nothing drawn or heard can change how a run plays. The same build, seed, steering and choices always give the same run.
- **The rules' light is the reach the creatures react to.** That covers its fall from 150 to 58 pixels, the upgrades and oil, the flare, the dip when you're hurt, and the changes at a run's start and end. The flicker is only drawn.
- **Drips are decided here**, from their own stream, so the ripple you see and the plink you hear are the same drip.

### Flow

This part tracks which screen is up and what each press does there: the title, the run, the cards, the pause screen and the results.

- **It owns the current run**, making a new one with a new seed each time.
- **It runs the steps.** Given the real time since the last frame, it runs as many steps as are due, unless the run is held. Time that passes while the run is held is dropped, not caught up.
- **It takes commands, never keys**, such as Confirm, Back, Pause, Left, Right, Card 1, Restart, Mute and "the pointer is here, clicked". So it never sees SDL.
- **It keeps the screens' timing from the design:**
  - the cards ignore presses for 0.4 seconds;
  - a press after the first second skips ahead;
  - the results come after 3.4 or 4.5 seconds;
  - the run pauses itself when the window loses focus or the gamepad is unplugged.
- **It notes the moments only the menus know of** for the sound part to play: a card moved, a card taken, paused, resumed, and the sound turned off or on.

It also holds three small things the look and the app need:

- **The record kept between sessions:** the best time, the runs won and whether the sound is off. It has a flag for when it changes, and a way to write it as a few lines of text and read it back.
- **The layout that drawing and clicking share:** the 640 by 360 view, where the cards sit, and how the view fits a window of any size.
- **Whether the game can quit**, since in the browser it can't.

None of it needs SDL, so all of it can be tested.

### Art

This part draws every picture into plain images in memory as the game starts: the font and its dark edges, the upgrade icons, the HUD's heart, spark and skull, the remains, bones and glowcaps, the floor and rock tiles, the soft glows and the vignette. It also measures text. It uses no SDL, so the font can be checked without a window. It comes over from `art.cpp` nearly unchanged.

### Look

This part draws a frame from the flow and the run, without changing either.

- **Effects** are the things that exist only on screen:
  - ichor, dust, embers and falling drops;
  - footprints, stains and ripples;
  - flashes, the shake, the red at the edges, and the lost health that trails behind the bar;
  - the banners and notes.

  Events start them, real time moves them on, and they have their own random stream.
- **Creature looks** are what the look remembers about each creature by its id: the body trailing behind a crawler, the scuttling legs and beating wings, the blinking eyes, and the white flash when it's hit.
- **The floor dressing** is made here from the chamber's seed and shape, since none of it affects play: pebbles, cracks, puddles, fungus, bones and the rubble at the wall.
- **Painting keeps the prototype's order:**
  1. the world;
  2. the light, multiplied over it, with the stalagmites' shadows;
  3. what glows;
  4. the HUD, cards and screens;
  5. the view, scaled up to the window.

  It comes over from `painter.cpp` and `hud.cpp`, pointed at the new parts.
- **Every word the player reads lives in one file**, `words.h`, including each upgrade's name and card sentence. So one test can check them all.

The look is the biggest part, so two instances can share it: one on the world and the light, the other on the HUD and screens.

### Sound

This part makes every sound from waves and noise, with the cave's echo, using the prototype's voices, echo and recipes. Above them, a soundscape decides what plays:

- **Events and the menus' moments start sounds.** Each is panned by where it happens, fully to one side at 260 pixels, and the spark chime climbs its scale.
- **The state, read each frame,** drives the heartbeat below 30% health, the lamp's hiss and sputter, and the drone.

It uses no SDL. It fills a buffer with samples when asked, so a test or a tool can make sound with no speakers.

### App

This part is the program itself: SDL's four callbacks, the window (resizable down to 640 by 360, or full screen), the renderer, the gamepad and the speakers.

- **Input.** It turns keys, buttons and clicks into the flow's commands. It finds keys by where they sit, so WASD works on any keyboard layout. Each frame, it reads the walking direction from the keys and the stick.
- **The record.** It loads and saves the record, on Windows in SDL's folder for the user's files.
- **The sound thread.** SDL asks for sound from a thread of its own. As in the prototype, the app holds the audio stream's lock whenever it hands the sound part new work. That's the only thing the game's threads share.
- **The browser.** Everything the browser does differently lives here.

### One Frame

1. The app passes each key, button and click to the flow as a command. It handles F11 and Alt+Enter itself.
2. The flow advances its screen timers and runs the steps that are due, with the current walking direction.
3. The look takes the frame's events and moments, starts their effects, and draws.
4. The sound takes the same list and queues its voices.
5. The app saves the record if it changed, and stops if the flow says to quit.

### What It Leaves Out

There's no entity-component system, scripting, data files for the numbers, event bus, layer over SDL's renderer, or extra threads of our own. At 8,000 lines, plain structs, plain functions and a list of events do the job, and a fresh instance can read them quickly.

## Testing

### The Test Program

One program, `tests`, is built with the game and run by CTest. It's quick enough to run after every change. It uses no test library: a header of about 50 lines provides its checks, so nothing needs downloading. It holds seven kinds of check.

1. **The rules against the design's sentences.** Each test quotes the sentence it checks. For example:
   - Levels cost 5, 8, 12, 16, 21, 26 and 32 sparks.
   - Crawlers come out at 0.8 a second at the start, 3 at 5:00 and 6.4 by 10:00.
   - A swing hits what's within reach and inside its arc, plus anything within 3 pixels of touching, and nothing else.
   - Nothing can hurt the caver for 0.8 seconds after a hit, or for 0.5 seconds after a card.
   - An offer never holds an upgrade at its most levels.
   - Field Dressing fills any gap in an offer, and it's always the third card below 35% health.
   - Over many offers, an upgrade marked 3 comes up three times as often as one marked 1.
   - A bat hangs still for 0.6 seconds, then swoops through where the caver stood and 20 pixels on. It then flutters for a second at 15 pixels a second.
   - When one bat of a pair dies, its mate takes the next turn.
   - Every swoop can be dodged. Across many bat positions and run times, a caver already walking across a swoop's path when it begins is never touched, so later tuning can't quietly break that promise.
2. **Whole runs.** The bot plays short runs on a few fixed seeds.
   - The same seed and steering give the same events twice over.
   - At every step, no more than 300 creatures are out.
   - No more than one bat is ever in its tell or swoop.
   - Nothing stands inside a stalagmite or the wall.
   - The caver's health stays between 0 and its most.
3. **The flow**, driven by scripted commands and times:
   - Any key lights the lamp.
   - The cards ignore presses for 0.4 seconds.
   - The number keys, the arrows with Enter, and clicks all choose a card.
   - Pausing, starting again and quitting work, and there's no quitting in the browser.
   - A press after the first second skips to the results.
   - The best time, "A new best!" and the runs won all update.
   - M mutes the sound, and the note at the foot says so.
4. **The words.** Everything the player reads uses only the font's characters and fits its place: banners at twice the size inside the view, and each card's sentence inside its card. The design session checked this by hand.
5. **The sound.** Every sound plays, isn't silent and doesn't clip, and the whoosh still matches a fingerprint taken from the prototype's.
6. **The program itself.** A test builds `main.cpp` without SDL's own `main` and calls the four callbacks itself, under SDL's offscreen video and dummy audio drivers. It presses a key and runs a few hundred frames without a failure.
7. **The parts' borders.** A short CMake script reads every `#include` and fails if one crosses the parts table.

### The Tools

Four small programs in `tools` are never shipped:

- **The bot** is a library that the tests and the other tools share.
  - It walks a caver sensibly (clear of crowds, hunting when healthy, gathering sparks and glowcaps, away from the wall) or stands still.
  - It takes cards at random, or always takes one chosen upgrade.

  It comes over from the bot the design was measured with. That bot is only in `build/design-check`, a folder git ignores, so it's worth keeping a copy before that folder is ever cleaned.
- **The balance tool** plays a number of seeds with each kind of bot. It prints each aim from "What the Balance Runs Aim For" next to what it measured, marked as met or not. It measures only from events, so the rules never need counters added. It takes minutes, so it's run when the numbers change, not on every build.
- **The shots tool** plays fixed seeds with the bot under the offscreen driver and saves a PNG at each named moment:
  - the title, the first seconds and a ring;
  - the cards, five minutes and the last minute;
  - a win, a fall, the pause screen and the results.
- **The sounds tool** writes every sound, plus a minute of the cave's ambience, to WAV files to listen to.

What no test can judge is left to you: whether it's fun, whether the text reads well, and whether the mix sounds right.

## Folders and Build

```
src/base    vectors, angles, random numbers
src/rules   run.h, world.h, events.h, tuning.h, and one .cpp per system
src/flow    flow.h, commands.h, layout.h, record.h
src/art     art.h, and the font, icons and tiles
src/look    look.h, words.h, and the effects, world, light and screens
src/sound   sound.h, and the synth, echo, recipes and soundscape
src/app     main.cpp, input, the speakers and the record's file
tools       bot, balance, shots, sounds
tests       check.h, and a file of tests for each part
```

Each part is a static library, and the game, the tools and the tests link only what they need. Warning level 4 comes back, with the prototype's rule that the build stays free of warnings. The browser build will use the same libraries.

## Dividing the Work

1. **The skeleton**, by one instance:
   - the folders, the libraries, the check header and the include check;
   - the base part;
   - the app's fixed steps, with the 640 by 360 view scaled to the window.
2. **A playable slice**, by one instance:
   - the rules for the caver, crawlers, pick, sparks, levels and cards;
   - the flow;
   - a plain look of circles and rings.

   From here on, you can play it.
3. **Four jobs at once**, each in its own files:
   - the bats, rings and spawning;
   - the look, carried over from the prototype;
   - the sound, carried over;
   - the bot and the balance tool.
4. **The balance runs**, which change only `tuning.h`.
5. **The browser build.**

Each job arrives with its tests. It changes another part's front only when its brief says so.

## Three Decisions for You

1. **Fixed steps of 1/120 second, instead of steps as long as each frame.**
   - It makes a run repeat exactly from its seed, steering and choices, whatever the screen. The bot, the tests and bug reports all rely on that.
   - On 60, 120 and 240 Hz screens, the steps fall evenly across the frames.
   - On a 144 Hz screen, motion might judder slightly. If it shows, the look can blend the last two steps.

   I recommend yes.
2. **Creatures react to the lamp's steady reach.**
   - The flicker and the stalagmites' shadows are only drawn, so a crawler in a shadow still creeps as if it were lit.
   - That's how the prototype played, and it keeps the rules simple.
   - If you'd rather shadows counted, the check goes in the rules' lamp file and nothing else changes.

   I recommend yes.
3. **No test library.**
   - A 50-line header does the job.
   - If you'd rather use one, doctest is a single header, but the standing orders say to ask before adding it.

   I recommend yes.

---

**What I read and changed:** I read `C:\LCPPBBG\WITH AI\wickstand\AGENTS.md`, `C:\LCPPBBG\WITH AI\wickstand\docs\DESIGN.md`, the `prototype` branch (using `git show` only) and the design session's bot in `C:\LCPPBBG\WITH AI\wickstand\build\design-check\bot.cpp`. I wrote no code and changed no files.

If you approve, the next job would save this as `docs/ARCHITECTURE.md`, add the parts table and the test commands to `AGENTS.md`, and build the skeleton.
