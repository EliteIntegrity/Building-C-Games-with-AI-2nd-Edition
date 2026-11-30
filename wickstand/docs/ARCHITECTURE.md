# Wickstand: The Architecture

This is how the game's code is built: its parts, what each one does, what each may use, and how it's all tested. What the game is comes from `docs/DESIGN.md`, and why the code is shaped this way, decision by decision, is in `docs/DECISIONS.md`. Each part's README, in its folder under `src`, says more about the part and where to start reading it, and `docs/MAP.md` names every file of code with what it's for. When the code and this file disagree, one of them is wrong, so put it right in the same job.

The game is built around one idea: the rules of a run are a plain C++ simulation that knows nothing about windows, pictures or sound. The rules advance in fixed steps from a seed, and they report what happened as events. Every other part only reads them. The code splits into seven parts whose dependencies run one way, and the build and the tests check that. So an AI instance can work on one part without loading the rest, and two instances rarely touch the same file.

## The Parts

| Part | What it does | May use | SDL | Lines, about |
|---|---|---|---|---|
| app | The program: SDL's callbacks, the window, the input devices, the speakers, the save and the crash log | all the parts | yes | 1,800 |
| look | Draws each frame | flow, rules, art, base | yes | 4,000 |
| sound | Makes and mixes every sound | flow, rules, base | no | 2,000 |
| flow | Which screen is up and what each press does there; runs the steps; holds the save, and a crash log's text | rules, base | no | 1,800 |
| art | Draws the pictures and the font into memory | base | no | 1,200 |
| rules | The run itself | base | no | 4,300 |
| base | Vectors, angles, random numbers, and math that gives the same answers on every build | nothing | no | 500 |

That's about 15,600 lines, and the tests, the checks and the tools add about 18,000 more.

- **Each part is a folder** of the same name under `src`, and a static library in CMake.
- **Only the app and the look may use SDL.** The other parts don't link it, so an SDL include in one of them fails to build. That keeps the rules, the flow, the art and the sound testable without a window or speakers.
- **Each part may use only the parts in its row.** A test reads every `#include` and fails when one crosses the table.
- **Each part shows the others only its front,** the headers named for it under "Folders and Build". The rest of its files are its own business, though the tests may include any of them.

### Base

Vectors, angles, easing, hashed noise and the seeded random numbers, from the prototype's `mathx.h`. It also has its own sine, cosine, arctangent and exponential, built from plain arithmetic and square roots alone, so that every build gets the same answers (see "The Same Run on Every Build"). It uses only the standard library.

### Rules

Everything that decides what happens in a run, and nothing about how it looks or sounds.

- **The world** is plain data:
  - the chamber, laid out from the seed: its wall, its 48 stalagmites and the two lost cavers;
  - the caver, the crawlers, the bats, the sparks and the glowcaps;
  - the lamp, the upgrades taken and the tally.

  Each creature keeps one id number for life, so events can name it and the look can remember things about it.
- **Systems** each advance one kind of thing by a step, in a file of its own:
  - the caver, the pick and the lamp;
  - the crawlers, with their crowding and the wait before a ring rushes in;
  - the bats: circling, the tell, the swoop, the flutter after it, and taking turns;
  - spawning: the minute-by-minute schedule, the rings, the pairs and the limit of 300;
  - loot: sparks, glowcaps and the lost lamps' oil;
  - upgrades: the stats from levels, and the weighted offer.

  A system takes the world, the numbers, its random stream and the event list, and nothing else, except that the caver's walk also takes the steering, and the lamp's reach the stage of the run. So a test can build a small world by hand and run just one system. The systems are declared in `systems.h`, which also sets out the order of a step of play.
- **The run** is the front, and the only class the other parts use. It owns the world, the numbers, the random streams and the phases: title, lighting, playing, falling, won and over. Its step runs the systems in a fixed order, written down in one place. Its whole interface:
  - make one from a seed, and light its lamp;
  - step it, with the way the caver is walking given as two whole numbers from −100 to 100;
  - read the waiting offer, and choose a card;
  - for the dev screen, set the caver's health, give it a level of any upgrade, and skip the clock ahead to a time, each given as a whole number, and each acting only in play while no offer waits;
  - read the world, and take the events;
  - write down its record and its fingerprint.
- **Events** record what each step did: a swing and how many it hit; a creature hurt or killed; the caver hurt, by what and how badly; a pair of bats coming out, a bat's tell and swoop, and its mate's shriek; a ring; a spark gathered, a new level and oil taken; a drip; the lamp lit, the fall and the win. They're plain structs in a list. The other parts read the world to see how things are, and the events to learn what just happened. The rules never call out to them.
- **The numbers** all live in `tuning.h`: one struct whose defaults are the design's values, each next to the design's words. Because it's a struct, the balance tool can try changed numbers side by side without a rebuild.
- **Time** advances in fixed steps of 1/120 second, and the rules never read a clock. Pausing is simply not stepping. A new level holds the run, so steps do nothing until a card is chosen.
- **Random numbers** come in separate streams made from the run's seed: one for the chamber's layout, one for play and one for drips. The look and the sound keep their own. So nothing drawn or heard can change how a run plays.
- **The light** the rules know is the reach the creatures react to: its fall from 150 to 48 pixels, the upgrades and oil, the flare, the dip when the caver is hurt, and the changes at a run's start and end. The flicker and the stalagmites' shadows are only drawn, so a crawler in a shadow still creeps as if it were lit.
- **Drips** are decided here, from their own stream, so the ripple you see and the plink you hear are the same drip.
- **The record** of a run is kept as it goes: the game's version, the seed, and every call made on the run, in order, the dev screen's among them. Replaying a record gives the same run on any build of that version.
- **A fingerprint** is a hash of the world, taken at regular moments through a run, so two runs can be compared and a mismatch shows when they parted. It hashes the world field by field, never as raw memory, since the gaps inside structs hold leftover bytes. The chamber's wall and stalagmites never change in play, so a run hashes them once, as it lays them out, and each fingerprint takes in that hash.

### Flow

Which screen is up and what each press does there: the title, the run, the cards, the pause screen and the results.

- **It owns the current run,** making a new one with a new seed each time.
- **It runs the steps.** Given the real time since the last frame, it runs as many steps as are due, unless the run is held. Time that passes while the run is held is dropped, not caught up. A frame runs no more than a quarter of a second's steps, so a long stall, such as a breakpoint, drops time too, rather than racing to catch it up.
- **It takes commands, never keys,** such as Confirm, Back, Pause, Left, Right, Up, Down, Card 1, Restart, Mute, Dev and "the pointer is here, clicked". So it never sees SDL.
- **It's told what the device allows,** as a `Device`, from `device.h`, which the app fills in: whether the game can quit, whether no sound may play until a first key or button, and whether the dev screen hands records over as downloads rather than saving them beside the game. So it never asks which computer it's on, and the tests try it on each (decision 26). Where the sound waits, as in a browser, the first press or click only starts it, and the flow says so, for the title to ask for it and the app to open the speakers then.
- **It works out the pick's arc as the screen shows it,** in `arc.h`: which way the next swing goes, at the creature nearest within reach or the way the caver faces, and how far and wide it reaches, from the upgrades taken. The look draws it around the caver, and the bot reads its reach from it, so what the bot sees is what's drawn (decision 34).
- **It holds the dev screen,** which is for us, not the player, and shrinks a bug found in play to a seed and a record. Dev, on F1, brings it up over any screen and takes it down, and while it's up, the run is held and every press goes to it. It shows the seed, the steps the run has taken, the time on its clock, its fingerprint, and how many crawlers, bats and sparks are out. Its lines set the caver's health, give an upgrade and skip ahead, each by a call on the run, so that the record keeps them, and its last asks the app to save the record so far, under a name of its seed, its steps and its calls, so that no save overwrites a different record.
- **It keeps the screens' timing** from the design:
  - the cards ignore presses for 0.4 seconds;
  - after a fall or a win, the results come after 3.4 or 4.5 seconds, though Enter after the first second skips ahead to them, and on them, Enter goes again (decision 36);
  - the run pauses itself when the window loses focus, is minimized or is hidden, as a browser's page is when its tab is out of sight, and will when the gamepad is unplugged, once there's gamepad support.
- **It holds the pause screen.** While a run is under way, its lamp lit and the run not yet ended, Esc or P pauses it, even over the cards, and the run is held. On the pause screen, Enter or P goes on, R starts again in a new chamber, and Esc quits, where the game can. On the title and once a run has ended, Esc quits.
- **It notes the moments only the menus know of,** for the sound part to play and the look to show: a card moved, a card taken, paused, resumed, and the sound turned off or on. They're the `Moment`s in `flow.h`, and `moments()` hands over the last frame's, as `events()` does the run's events.

It also holds three small things that the look and the app need:

- **The save:** what's kept between sessions, which is the best time, in whole seconds, the runs won and whether the sound is off, in `save.h`. It's held as data, with a flag for when it changes and a way to write it as a few lines of text that name the game's version and read it back. A save of this version must be just as this version writes one, an older version's keeps every line it can make sense of, and a newer version's isn't read, nor is a damaged one (decision 21). A run that ends by a fall or a win is tallied in it once: a longer time than the best is a new best, and a win is one more run won. M turns the sound off or on, on any screen but the dev screen, and the save keeps which. Runs themselves are never saved part-way.
- **The layout** that drawing and clicking share: the 640 by 360 view, where the cards sit, and how the view fits a window of any size.
- **What the device allows,** in `device.h`, since in a browser the game can't quit, plays no sound before a first press and hands records over as downloads.

None of it needs SDL, so all of it can be tested.

### Art

Draws every picture into plain images in memory as the game starts: the font and its dark edges, the upgrade icons, the HUD's heart, spark and skull, the remains, bones and glowcaps, the floor and rock tiles, the soft glows and the vignette. It also measures text. It uses no SDL, so the font can be checked without a window.

Its front, `art.h`, is in the contract. It names each picture as a `Picture`, the shapes the look tints and draws the creatures, the caver and the effects from among them, and draws one with `drawPicture` at whatever size the look asks for. It draws each letter of the font, with its edge, with `drawLetter`, says which characters have letters with `hasLetter`, and measures a line with `textWidth`. The icons are named by art's own list, in the order of the design's table, since art can't see the rules' upgrades.

### Look

Draws a frame from the flow and the run, without changing either.

- **Effects** are the things that exist only on screen:
  - ichor, dust, embers and falling drops;
  - footprints, stains and ripples;
  - flashes, the shake, the red at the edges, and the lost health that trails behind the bar;
  - the banners and notes.

  Events start them, real time moves them on, and they have their own random stream.
- **Creature looks** are what the look remembers about each creature by its id: the body trailing behind a crawler, the scuttling legs and beating wings, the blinking eyes, the white flash when it's hit, and a Pale Crawler's own tint, from its id.
- **Signs that read at a glance,** worked out apart from the drawing in `signs.h`, so that a test can check them: a bat's tell, its eyes red and its white ring blinking as it closes; the stretches of the pick's faint arc, from the flow's `pickArc`; and each Pale Crawler's tint (decision 34).
- **The floor dressing** is made here from the chamber's seed and shape, since none of it affects play: pebbles, cracks, puddles, fungus, bones and the rubble at the wall.
- **Painting** goes in this order:
  1. the world;
  2. the light, multiplied over it, with the stalagmites' shadows;
  3. what glows, added on top;
  4. the HUD, cards and screens;
  5. the view, scaled up to the window in whole steps where it can be.
- **Every word the player reads lives in one file,** `words.h`, including each upgrade's name, its card sentence and what its card's number measures. So one test can check them all. The dev screen's words are there too, though the player never reads them. Where each word goes, and how a line is broken to fit, is in `fit.h`, which the look draws with and the test measures with.
- **Each card's number,** what it is now and what it will be if the card is taken, is worked out in `cards.h` from `tuning.h` and the world, with the levels already taken. The look can't use the rules' `statsFor`, since `systems.h` isn't in their front, so a test checks every number a card can show against what `statsFor`, `lampReach` and `raiseUpgrade` make of the same levels (decision 24).
- **The screens** are drawn over the run: the title, with the best time and the runs won once a run has ended, where the last session's crash log is, if it left one, and the game's version, small in its corner; the cards, with the upgrades taken so far beneath them; the pause screen, which takes the cards' place while it's up and shows the upgrades taken so far; and the run's end, with the best time or "A new best!", the runs won, the upgrades taken, as beneath the cards, and how to go again, or quit, where the game can, fading in as the view drifts up, so that the caver lies below every line of them, after a fall or a win (decision 36). A banner still showing when the results come gives way to them. The note at the foot, such as "Sound off", answers a key on any screen, in real time, though the effects wait while the run is held.
- **The dev screen** is drawn last, over the dimmed run, from the flow's dev screen and the run itself.

The look can be shared by two instances: one on the world and the light, the other on the HUD and screens.

### Sound

Makes every sound from waves and noise, with the cave's echo. Above the voices, a soundscape decides what plays:

- **Events and the menus' moments start sounds.** Each is panned by where it happens, fully to one side at 260 pixels, and the spark chime climbs its scale.
- **The state, read each frame,** drives the heartbeat below 30% health, the lamp's hiss and sputter, and the drone.

It uses no SDL. It fills a buffer with samples when asked, so a test or a tool can make sound with no speakers. Its recipes are in `recipes`, built from the voices and the echo in `synth`; the drone and the lamp's hiss are the bed, in `bed`; the soundscape, in `scape`, decides what each frame starts and where; and the mixing desk, in `desk`, mixes it all under a limiter, so that the mix never goes over 0.89, however busy it gets. A run held by the cards, the dev screen or the pause screen is heard as held, so the heartbeat and the lamp's sputters wait while it is. Its loops over samples work on local copies of their state, since Debug and AddressSanitizer builds are slow at reading fields.

Its front, `sound.h`, is in the contract. It names each of the design's sounds as a `SoundName`, one recipe each, with what starts it. Each frame it hears a `Hearing`, gathered from the flow by `hearingOf`: the frame's events and moments, and how things stand, which are the run's stage, whether it's held, where the caver is, its health and how much oil is left. `setOn` turns it off and on, and the save, not the sound, keeps which it is. `soundAlone` makes one sound by itself, for the sounds tool. The same hearings make the same samples, to the bit, however the frames are split between calls.

### App

The program itself: SDL's four callbacks, the window (resizable to any size, or full screen), the renderer, the gamepad and the speakers, and what the device allows.

- **Input.** It turns keys, buttons and clicks into the flow's commands. It finds keys by where they sit, so WASD works on any keyboard layout. Each frame, it reads the walking direction from the keys and the stick. There's no touch: the game is played with a keyboard or a gamepad.
- **The save.** It loads and writes the save: on Windows, in SDL's folder for the user's files, `%APPDATA%\Wickstand\Wickstand`, or in the folder named after `--save-folder` on the command line, as the tests name one of their own. It writes the save in any frame it changes, and as the game quits, through a file beside it and a rename, so it can't be left half-written. Before each write it reads the latest save, which another session, such as a second tab in a browser, may have written since, and writes this session's own changes on it: the higher best, every win earned in either, and the sound as this session set it, if it did. A save, or in a browser a pack of the folder, that this version can't read is left as it is, and writing stops for the session (decision 29). A newer version's save, or a damaged one, is renamed beside it, as `save-newer.txt` or `save-damaged.txt`, and the game starts fresh, saying why in its log. Whatever the file holds, the game starts.
- **The log and the crash log.** The game's log, through SDL, begins with its name and version, "Wickstand 0.6.0 starts", and says once that it drew its title. An error the game didn't expect, coming out of any of SDL's four callbacks, which each do their work inside `guarded`, leaves a crash log, `crash.txt`, in the saves folder, and the game stops. On Windows, a fault that nothing handles, such as a read of memory that isn't the game's, or `std::terminate`, leaves one too as the game ends, by `catchFaults` in `crash.h`. The log's text is the flow's `crash.h`, a `ReadyLog` the flow keeps ready after every call on the run that finishes, so that an error or a fault only writes it out, behind one guard, with nothing allocated, locked or logged: the version, the seed, what the game was doing, what went wrong in one of the game's own phrases, never the error's own words, and the run's record to its last finished call, which the replay tool plays; and nothing about the player or the computer. It's named `crash.txt` only once whole, and ends with a line that says so, without which the replay tool refuses it. The next start renames it `crash-1.txt`, or the next free number, never in place of one, the oldest going when 999 are kept, so that only that start tells of it, and its title says where it is, as `%APPDATA%/Wickstand/Wickstand/crash-1.txt`. A fault deep inside a driver, or Windows' own heap, may end the game before the log is whole, and leave nothing (decisions 37 and 38).
- **The dev screen's records.** It saves the record the dev screen asks for, as text, before the run moves on: in a `records` folder beside the game's program, or, where the device has records handed over, as in a browser, as a download (decision 28).
- **The sound thread.** SDL asks for sound from a thread of its own. The app holds the audio stream's lock whenever it hands the sound part new work, and SDL holds it while it asks for samples. That's the only thing the game's threads share. The speakers are in `speakers.h` and `speakers.cpp`, and without them the game plays on in silence. They open once the flow says the sound may start: at once on Windows, and in a browser at the first key or click that the browser counts as the player's own, which Escape isn't. The page starts the browser's audio in that press's own handler, which SDL then uses (decision 30).
- **The browser.** Everything the browser does differently lives here (decision 26). `devices.h` fills in the `Device` for the build, a browser's or Windows', which `main.cpp` hands the flow, and `--as-browser` on the command line gives a browser's on Windows, for the tests. In a browser, the page sizes the window's canvas to fill the browser's window, the save's folder, which SDL keeps only in memory there, is kept in the browser's local storage, by `storage.h` and `storage.cpp`, and the dev screen's record is handed to the player as a download, by `handOver` in `files.cpp` (decision 28). The browser's side is written under `__EMSCRIPTEN__`, and the page, `page.html`, is the web build's own (decision 27). It hides its note only once the game says it has started, and says why if the game says it couldn't, or if its script can't be loaded (decision 30). In a browser, an error the game didn't expect isn't caught, as the build is made, so it leaves no crash log: the game stops, the page says it stopped on an error and that reloading it starts it again, and the save, kept in local storage after every write, is as it was (decision 37).

## One Frame

1. The app passes each key, button and click to the flow as a command. It handles F11 and Alt+Enter itself, pauses the run when its window loses focus or goes out of sight, and opens the speakers once the flow says the sound may start.
2. The app saves the run's record if the dev screen asked for it. Then the flow advances its screen timers, and runs the steps that are due with the current walking direction.
3. The look takes the frame's events and moments, starts their effects, and draws.
4. The sound hears the same frame, its events and moments, and queues its voices.
5. The app writes the save if it changed, and stops if the flow says to quit.

## The Same Run on Every Build

A record made on one build replays exactly on every other build of the same version, so one record is a bug report on Windows or in the browser. The two are made by different compilers with different libraries: Visual C++ and Microsoft's library for Windows, and Emscripten's Clang and its own library for the browser. So the rules, and the math in base that they use, keep these habits:

- **Fractions get only plain arithmetic and exact functions:** `+`, `-`, `*` and `/`, and from `<cmath>` only `sqrt`, `fabs`, `floor`, `ceil`, `round` and `fmod`. IEEE 754 defines each of these exactly, so both builds get the same bits.
- **Sine, cosine, arctangent and exponential come from base.** The versions in `<cmath>` are only nearly exact, and the two libraries can differ in the last bit. In a crowd of creatures, one bit can grow into a different run within seconds.
- **No two random draws share a statement.** C++ leaves the order of `a() * b()` to the compiler, and the two compilers can choose differently.
- **Nothing depends on a library's own choices:** no unordered containers, no random distributions from `std`, and any sort breaks ties by id. Whole numbers have fixed sizes where size matters, since `size_t` is 64 bits on Windows and 32 in the browser.
- **Steering reaches the rules as whole numbers,** from −100 to 100 on each axis, so a record holds exactly what the rules were given.
- **The compilers never fuse a multiply and an add** into one step that rounds once instead of twice. Visual C++ keeps `/fp:precise`, its default, and never gets `/fp:fast` or `/fp:contract`. The browser build gets `-ffp-contract=off`, and never `-ffast-math`. The build refuses each such setting given to every part, and base's `exact.h`, which every one of base's headers includes, fails the build of any file given one that its compiler names, even for one part alone (decision 28). In the browser build, every compile and link also runs through `tests/exact.cmake`, which refuses one given any such setting as Emscripten would really receive it, on its command line, in a file of arguments or in `EMCC_CFLAGS`, which reaches what no macro names, such as `-ffp-model=fast` given to one target (decision 30).

The look and the sound never feed back into a run, so they may use `<cmath>` freely. So may the tools, since a record holds the steering a bot chose, not how it chose it. The bot keeps the rules' habits all the same, so that a batch of its runs plays the same on every build. The tests check the habits (see "Testing"), and why they're worth keeping is decision 5 in `docs/DECISIONS.md`.

## What It Leaves Out

There's no entity-component system, scripting, data files for the numbers, event bus, layer over SDL's renderer, or extra threads of our own. At 13,000 lines, plain structs, plain functions and a list of events still do the job, and a fresh instance can read them quickly, starting from `docs/HANDOFF.md`, the parts' READMEs and `docs/MAP.md`.

## Testing

### The Test Program

One program, `tests`, is built with the game and run by CTest, and it's quick enough to run after every change. It uses doctest, the one-header test library in `third_party/doctest`, as Wickdown does, so tests are written the same way in both games. With the checks CTest runs beside it, it holds ten kinds of check.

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
   - A run the bot plays replays from its record to its own fingerprint, and the same seed gives the same record.
   - The bot outlasts a player that stands still and one that walks by chance.
   - The same seed and steering give the same events twice over.
   - At every step, no more than 300 creatures are out.
   - No more than one bat is ever in its tell or swoop.
   - Nothing stands inside a stalagmite or the wall.
   - The caver's health stays between 0 and its most.
3. **Stored records.** A few records in `tests/records`, the golden runs, are replayed, and each one's run must reach the fingerprint stored with it. Each record is named after what its run shows, such as `walk_in_circles.txt`, and its fingerprint is beside it in `walk_in_circles.fingerprint`, taken once the record's last call is made. A record with no fingerprint stored fails, saying what to store and where. A job that changes play on purpose updates them, with the replay tool, which prints each one's fingerprint, and says so in its report. A job that shouldn't change play leaves them alone, and their passing proves it didn't. CTest also replays each of them with the replay tool, which must print the same fingerprint, alone and as the last of its fingerprints at every second, and runs that check on planted faults and on nothing, as it does the checks of the standing orders. The browser build replays the same records against the same fingerprints, in Node, and its CTest replays each a second at a time with its own replay tool and with Windows Release's and Debug's, and fails at the first second where any differs (decision 28), or where either prints anything but a line for each whole second of the record and one for its end, and when the two tools are one and the same (decision 30).
4. **Base's math.** Its sine, cosine, arctangent and exponential stay close to `<cmath>`'s, and they match stored answers bit for bit on every build.
5. **The flow,** driven by scripted commands and times:
   - Any key lights the lamp.
   - The cards ignore presses for 0.4 seconds.
   - The number keys, the arrows with Enter, and clicks all choose a card.
   - Pausing, starting again and quitting work, and there's no quitting in the browser.
   - On a device like a browser's, the first press or click that lets the sound start only starts it, one that doesn't, such as Escape, does nothing while the sound waits, and the dev screen's record is to be handed over as a download. A minute away from a hidden page, with the run paused, runs no steps, even if the run goes on before the next frame comes.
   - The results come 3.4 seconds after a fall, or 4.5 after a win, and Enter after the first second skips ahead to them.
   - The best time, "A new best!" and the runs won all update the save.
   - M turns the sound off, and the note at the foot says so.
   - F1 brings up the dev screen, which holds the run, makes its commands as calls on the run, and asks for the record so far, which replays to the run it shows.
6. **The words.** Everything the player reads uses only the font's characters and fits its place: banners at twice the size inside the view, each card's sentence and number inside its card, and the upgrades taken inside their columns, on the pause screen and beneath the cards. Every number a card's sentence says is the one in `tuning.h` that it describes, and every number a card shows, now and once taken, is what the rules make of the same levels.
7. **The sound and the art.** The tests of their fronts, which are in the contract, check that every sound the design's table lists and every picture its screen needs has a name, that each sound plays by itself, that the same hearings make the same samples however the frames are split, that a sound turned off makes silence and starts nothing it hears, that each picture has the size the look asks for and shows something, and that the font has its letters and edges. The sound's own tests add that every sound plays, isn't silent and doesn't clip, that the whoosh still matches a fingerprint taken from the prototype's, where the math library is the one it was taken with, and its loudness on any, and that a paused run is heard as held, its heartbeat waiting.
8. **The program itself.** A test builds `main.cpp` without SDL's own `main` and calls the four callbacks itself, under SDL's offscreen video and dummy audio drivers, with its save in a folder of the test's own. It expects only what the device it's built for allows, so it runs in Node too. It presses a key and runs a few hundred frames without a failure, brings up the dev screen and works it, turns the sound off and sees the save keep it, pauses with Escape and quits with a second where the device can quit, pauses when its window loses focus, is hidden or is minimized, running no steps until it goes on, as the steps in the names of the records it hands over show, fits the view to a window of any size as the size changes, and starts whatever its save holds. Given `--as-browser`, it opens no speakers until a first click, never quits, and hands the dev screen's record over as a download. The save's folder packs as text and unpacks again, as the browser's storage keeps it, and two sessions sharing one store in memory, as two tabs share a browser's, keep each other's progress. An error in a frame, made by a hook only the tests' build of `main.cpp` has, leaves a crash log with the record the dev screen handed over a frame before and no place of the player's, where a throw can be caught, and the next start tells of one once, under a name of its own; the log begins with the game's version and says when the title is up. Another test runs the replay tool on records of other versions, which it must refuse with a message saying so, where one program can start another, and is skipped where it can't, as in Node.
9. **The borders and habits.** A short CMake script reads every source file. It fails if an `#include` crosses the parts table or reaches past a part's front, or if `src/rules` or `src/base` uses a `<cmath>` function that isn't exact, makes two random draws in one statement, or includes `<random>`, an unordered container or a clock. Given the bot's folder, it fails, too, if what the bot sees includes more than base and the standard library, whether a header is written in quotes or angle brackets, if the bot's rules include more than what they see, the flow's commands and base, or base's random numbers, or if any of the bot's files breaks one of those habits (decision 31). CTest also runs it on a few files with planted faults, to show that it finds every one, and on a folder with no source file, to show that it fails rather than pass on nothing.
10. **The standing orders.** Four more short CMake scripts check what `AGENTS.md` asks of every file, and each runs on planted faults and on nothing as the check of borders does:
    - no line of code is over 80 characters, and no file over 500 lines;
    - every file of tests is built into the test program, by the program's own list of its test cases;
    - the contract's files, which a brief fixes before a job is done against them, are as `tests/contract.txt` lists them, each by a hash of its text, so that a change to one stands out in the diff as a change to the list, and every file of the contract's kinds is in the list, so that a new one can't go unguarded;
    - the map of the code, `docs/MAP.md`, is the one the files' first comments make, every file of code has a first comment, and every part has a README that names each of its files, so that the map can't go stale.

    A build with AddressSanitizer runs the whole test program as well, and stops it at the first read or write of memory that isn't its own. And every build tries the guards against fast math, building a file once with each setting they must refuse, which must fail, and fail by a guard's own words, and once with the strictest exact setting, which must build. The browser build tries its launcher's check too, with settings that no macro names and with `EMCC_CFLAGS` set as the build runs.

### The Release

The one command ends by making the release, with `release.cmd`, once every preset has passed: a folder of the Windows release and one of the web, in `out/release`, each named by the version, with the game, a `LICENSES.txt` of every notice its parts ask for, gathered only from this computer's own copies of them, and a short `README.txt` for players. Its check, `tests/release.cmake`, copies the Windows folder away from the project and starts it unseen and silent, and passes only if its log says it drew its title, it left no crash log, and it and SDL3.dll need no DLL but Windows' own and the folder's; it checks that each folder holds just its files, each notice and the README's version and controls, and that the web folder holds every file its page needs, as the web build made them. It runs on planted faults, where it must find exactly those planted, and on folders that hold nothing, where it must fail, as the other checks do (decision 37).

### The Tools

The bot and five small programs live in `tools`, and none of them is shipped:

- **The bot,** in `tools/bot`, is a library that the tests and the other tools share: a player in code, given only what the screen shows, as a `Sight`, which plays through the flow and gives the commands a player's keys would (decision 31). `tools/bot/README.md` says what it sees and what its rules are.
  - It acts late, as a person does (decision 32): on each screen a tenth of a second after it came, `kSwarmSteps` in `tools/bot/bot.h`, since a person follows what they're watching closely, but on a bat's tell or swoop a quarter of a second after it began, `kReactionSteps`, since a person is slow to a surprise.
  - It walks by five named rules: across a bat's swoop, clear of the crawlers close by, at prey while healthy and not crowded, to the sparks while nothing is close, and back toward the middle, away from the wall. Glowcaps wait for the rules to have them. A crawler counts as within the pick's reach by the reach the screen's arc shows, so Long Haft changes how the bot hunts (decision 34).
  - It takes cards by plain rules: the upgrade it leans toward whenever it's offered, never one it leans from, healing when it's at half health or less, and otherwise the upgrade it has the fewest levels of. For the design's aim for winning, a batch can take the cards at random instead, keeping to the lean, drawn outside the bot's rules from a stream of the run's seed.
  - It's measured against two other players, one that stands still and one that walks by chance.
- **The batch tool** has the bot play a number of runs from a first seed, each to its end, on the fixed step with no window and no sound, on Windows and in Node. It writes a summary, a line for each run, saying how long it lasted, how it ended, what hurt it most and what it took, and each run's record. A run still going past its time, or one that crashes, is named by its seed, and the batch goes on, but in Node, where a throw isn't caught, a crash ends the tool, its console naming the seed. Each record is written whole before its run's line, and CTest checks a frozen run of the bot's against every build's batch tool (decision 35). It's in `tools/batch.cpp`, and the runs it plays are the bot's, in `tools/bot/batch.h`.
- **The balance tool** plays a number of seeds with each kind of bot. It prints each aim from "What the Balance Runs Aim For" next to what it measured, marked as met or not. It measures only from events, so the rules never need counters added. It plays thousands of runs, so it's run from an optimized build, when the numbers change.
- **The shots tool** runs under SDL's offscreen video driver. It plays a fixed seed with the bot, or replays a record, and saves a PNG at each moment asked for, such as the title, a ring, the cards, the last minute, a fall, the pause screen or the results.
- **The sounds tool** writes every sound alone, plus a minute of the cave's ambience and a busy minute of play, to WAV files to listen to. It's in `tools/sounds.cpp`, and it's built in Debug and Release, though not with AddressSanitizer.
- **The replay tool** replays a record without a window, and prints the fingerprint its run reaches, in the form a stored fingerprint takes, or the fingerprint at every second of the record's steps, beside the steps made and the run's clock, so that two replays of one record that part, such as two builds' or a record saved from the dev screen and its replay, can be compared to find the second they part. It counts seconds by the record's steps, since the run's clock stops on the title and while the run is held, and jumps at a skip. It's in `tools/replay.cpp`, and it needs only the rules, and the flow's `crash.h`, by which it reads a crash log as the record it holds, to the moment before its error. With `--tally`, it measures one record or several as a person's runs are measured, from `tools/tally.h`: how each run ended and when, the damage a minute and the share each kind of creature dealt, the swoops that hit and those dodged, and the creatures felled a minute, and for several, all of them together, since the bats' aim is a share of all a person's damage (decision 34). Still to come is making new stored records by letting the bot play a seed.

What no test can judge is left to people: whether it's fun, whether the text reads well, and whether the mix sounds right.

## Folders and Build

| Folder | Its front | What else it holds |
|---|---|---|
| `src/base` | all of its headers | the vectors, angles, random numbers, noise and math |
| `src/rules` | `run.h`, `world.h`, `events.h`, `tuning.h` and `record.h` | `systems.h`, which declares the systems; `measures.h`, the measures they share; the chamber, in `chamber.h` and `chamber.cpp`, which lay it out and measure bodies against its rock; a `.cpp` for each system, such as `caver.cpp`, `pick.cpp`, `lamp.cpp`, `crawlers.cpp`, `bats.cpp`, `spawning.cpp`, `loot.cpp` and `upgrades.cpp`; and `step.cpp`, which runs them in order |
| `src/flow` | `flow.h`, `commands.h`, `device.h`, `layout.h`, `save.h`, `arc.h`, `shown.h` and `crash.h` | the screens, the pause screen and the steps; the save's text, in `save.cpp`; the dev screen's presses, in `dev.cpp`; the pick's arc as the screen shows it, in `arc.cpp`; what the screen shows, which the look draws by and the bot sees by, in `shown.cpp`; a crash log's text, and its record read back, in `crash.cpp` |
| `src/art` | `art.h` | the font, icons, sprites and tiles |
| `src/look` | `look.h` and `words.h` | `paint.h`, the colors, measures and ways of drawing its files share, with the batch and the brush, which keeps the art's pictures as textures; `fit.h`, where each word goes; `cards.h`, what each card's number is now and once taken; `signs.h`, a bat's tell, the pick's arc and the crawlers' tints as plain numbers; the effects, the world, the creatures, the light and the screens; the pause screen and the note at the foot, in `pause.cpp`; the dev screen, in `dev.cpp` |
| `src/sound` | `sound.h` | the voices and the echo, in `synth`; the recipes; the drone and the lamp's hiss, in `bed`; the mixing desk, in `desk`; and the soundscape, in `scape` |
| `src/app` | none, since nothing uses the app | `main.cpp`, the input, the speakers, in `speakers.h` and `speakers.cpp`, and what each device allows, in `devices.h`, the files it writes: the save's, and the dev screen's records, beside the game or as downloads, in `files.h` and `files.cpp`, with the browser's storage for the save's folder, in `storage.h` and `storage.cpp`, and the crash log in the saves folder, with faults caught on Windows, in `crash.h` and `crash.cpp` |
| `tools` | none | the replay tool, `replay.cpp`, the sounds tool, `sounds.cpp`, the batch tool, `batch.cpp`, the record's tally, `tally.h` and `tally.cpp`, which the replay tool and the tests build; the long job, `longjob.cmd`, `longjob.ps1` and its checks, `longjob-checks.ps1`; `tools.cmd`, which sets up Visual Studio's and Emscripten's tools for the one command and the release; what goes in the release's folders, in `release/release.cmake`, with the players' READMEs, `release/README-windows.txt` and `release/README-web.txt`; and to come, the balance and shots tools |
| `tools/bot` | `bot.h`, `sight.h`, `see.h` and `batch.h` | the bot: what it sees, made from the flow; its rules; and the runs it plays through the flow, with what each did |
| `tests` | none | a file of tests for each part, or more, as the flow's share the helpers in `flow_scripts.h` and the app's the folders for the save in `app_save_folder.h`, and for the rules one for each system too, one for the dev screen's commands, and more for the bats and the chamber, which have helpers of their own in `rules_bat_helpers.h` and `rules_chamber_helpers.h`, all sharing the helpers in `rules_worlds.h`; the tests of the sound's and the art's fronts, `sound_front_tests.cpp` and `art_front_tests.cpp`; the bot's tests, `bot_sight_tests.cpp`, `bot_tests.cpp` and `bot_play_tests.cpp`; the five checks, `borders.cmake`, `sizes.cmake`, `test_files.cmake`, `contract.cmake` and `map.cmake`, the check of the replay tool, `replay.cmake`, and the release's, `release.cmake`, which the one command runs, each with its planted faults in a folder of its name; what CTest runs, in `checks.cmake`, which `CMakeLists.txt` includes; `contract.txt`, the contract's files and their hashes; and `records` for the stored records |
| `docs` | none | the design, the architecture, the decisions, the reviews, the handover, `HANDOFF.md`, and the map of the code, `MAP.md`, which `tests/map.cmake` makes from each file's first comment |
| `third_party` | none | SDL3 and doctest, as they came |

Each part's folder also holds a `README.md`, which says what the part does, its files, what it may use and where to start reading it. Each part is a static library, and the game, the tools and the tests link only what they need. Headers are included by their part's folder, as in `"rules/run.h"`, so that every include shows which part it reaches into. The build uses warning level 4 with every warning an error (`/W4 /WX`), so it stays free of warnings, as the prototype's did. `CMakePresets.json` names its three Windows builds: `windows-debug`, `windows-release`, and `windows-asan`, which builds the tests and the replay tool with AddressSanitizer, and a fourth, `web`, for the browser, which Emscripten makes from the same parts, with the tests and the replay tool run in Node (decision 27). Each has a workflow of the same name that configures, builds and tests it, and `check.cmd` runs them all, one after another, stopping at the first step that fails, and sets up Emscripten itself wherever it's installed, so the web is built last, every time (decision 28). The compilers' settings for fractions are under "The Same Run on Every Build". Clang, which Emscripten uses, gets `-Wall -Wextra -Werror` in place of `/W4 /WX`. A Release build carries Visual C++'s runtime inside each program (`/MT`), so that the shipped game needs nothing installed but Windows, while Debug builds keep its DLLs (decision 37). `release.cmd` makes the release from `windows-release` and `web`.

## From the Prototype

The `prototype` branch is never merged. These pieces come over by copying, and each is brought up to the standing orders on the way:

| From the prototype | Into | What changes |
|---|---|---|
| `mathx.h` | base | Little. Where the rules use sine, cosine, arctangent or exponential, base's own versions take over. |
| `art.cpp` | art | Little. Icons are named by art's own list, rather than by the upgrades. |
| `audio.cpp` | sound | The voices, echo and recipes come over unchanged, and the whoosh exactly. The choice of what plays moves from the rules into the soundscape. |
| `painter.cpp` and `hud.cpp` | look | The drawing comes over, pointed at the new parts. The effects come over from `game.cpp`. |
| `game.cpp` and `upgrades.cpp` | rules and flow | Rewritten from the design, borrowing what fits. |
| `main.cpp` | app | Rewritten, borrowing the input mapping. |
| `build/design-check/bot.cpp` | the bot | Its steering comes over. It's in a folder git ignores, not on any branch. |

## Dividing the Work

1. **The skeleton,** by one instance:
   - the folders, the libraries, doctest, and the check of borders and habits;
   - the base part, with its math and the math's tests;
   - the app's fixed steps, with the 640 by 360 view scaled to the window.
2. **A playable slice,** by one instance:
   - the rules for the caver, crawlers, pick, sparks, levels and cards, with the run's record and fingerprint;
   - the flow;
   - a plain look of circles and rings.

   From here on, it can be played.
3. **Five jobs at once,** each in its own files:
   - the bats, rings and spawning;
   - the look, carried over from the prototype;
   - the sound, carried over;
   - the save, with pausing and the sound's switch;
   - the bot, the balance tool, the replay tool and more stored records, since the first came with the chamber. The replay tool came first, with the dev screen, and a sixth stored record with it. The bot came next, with the batch tool.
4. **The balance runs,** which change only `tuning.h`, and with it the sentence on any card whose number they change.
5. **The browser build,** whose tests replay the same stored records.

Each job arrives with its tests. It changes another part's front only when its brief says so.

The look, the sound and the save were built at once, each by a builder in a working copy of its own, against the sound's and the art's fronts, which were fixed first (decision 20), and then joined up on `main`.
