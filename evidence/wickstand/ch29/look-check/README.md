# The Look Check: Wickstand's `main` Beside the Looks the Owner Approved

This compares Wickstand's look as it is now with the looks its owner judged and approved along the way, situation by situation, from a player's side. It's the check that Wickdown's look survey (`evidence\ch29\pilot\look-survey`) says should come at every part's end. Nothing was changed in `C:\LCPPBBG\WITH AI\wickstand`, which is still clean on `main` at `6bd3ee3`, and nothing in `C:\_tools`.

The pictures of `main` were made on 29 November 2026 from a copy cloned into the system's temporary folder, `%TEMP%\wickstand-ch29-look`. Each is the game's own frame, drawn by its real flow and look under SDL's offscreen driver, with no sound, at 1280 by 720, the size of every reference. The references are:

- **The prototype,** on the branch `prototype` (`d49a7af`), which the owner called genuinely fun to play: its own eight frames, in `wickstand\build\shots`.
- **Chapter 21's look,** the lit cave drawn in code (`cbdfd37`), in `evidence\wickstand\ch21\shots`.
- **Chapter 28's evening,** the pick's arc, the bat's tell and the tinted crawlers (`f949344`), in `evidence\wickstand\ch28\shots`, which the owner played in his fifth playtest.

In each picture below, the references come first and `main` as it is now comes last. Every picture of `main` is also in `now`, at full size.

## The Pictures

Three kinds of run were drawn. **Seed 7** is Chapter 21's own script played again: seed 7, the dev screen's skip to 2:30, the caver walking in slow circles, the first card taken, and then the dev screen's health set low for a fall. **John's run** is the record of his fifth playtest, the win at level 25 that he played on `f949344`, made again through the flow step by step and choice by choice. **The bot's runs** are three records from the batch tool, leaning toward Wide Swing, Backswing and Long Haft, as Chapter 28's pictures were.

| Picture | What it shows | References | `main` now |
|---|---|---|---|
| `01_title.png` | The title | Prototype; Chapter 21 | Seed 7, 2 s on the title |
| `02_start.png` | A run's start | Prototype at 0:05; Chapter 21, seed 7, at 0:02 | Seed 7 at 0:02, and John's run at 0:05 |
| `03_first_ring.png` | The first ring, as play reaches it | Prototype at 2:31, level 9 | John's run at 2:31, level 9 |
| `04_ring_skip.png` | The first ring, after the dev screen's skip | Chapter 21, seed 7, at 2:31 | Seed 7 at 2:31 |
| `05_rush.png`, `06_busy_later.png`, `07_busy_after.png` | Chapter 21's busy minute: the rush, the crowd, the swarm | Chapter 21, seed 7, at 2:33, 2:39 and 2:53 | Seed 7 at the same times |
| `08_five_minutes.png` | A crowded moment in mid-run | Prototype at 5:30, level 16 | John's run at the second ring, 5:02, and at 5:30, level 15 |
| `09_tell.png` | A bat's tell beside the swarm | Chapter 28, a bot run, at 3:13 | John's run at 4:36 and 6:50 |
| `10_tell_zoom.png` | A tell's ring up close, at four times | Chapter 28's two zooms | John's run at 4:36; the bot at 2:05 |
| `11_arc_wide_swing.png`, `12_arc_backswing.png`, `13_arc_long_haft.png` | The pick's arc with each upgrade, with a tell | Chapter 28's three | The bot's runs, seeds 1, 5 and 4 |
| `14_cards_first.png` | The first upgrade choice | Prototype, level 2; Chapter 21, seed 7, level 2 | Seed 7, level 2, and John's run, level 2 |
| `15_cards_later.png` | A later choice, with upgrades taken | Chapter 21, level 2 | John's run at level 13 (4:04) and at the 20th offer (7:54) |
| `16_last_minute.png` | The Dark near the end | Prototype at 9:01, level 24 | John's run at 9:01 and 9:50 |
| `17_falling.png` | A second after a fall | Chapter 21, seed 7 | Seed 7 |
| `18_end_fell.png` | The run's end after a fall | Prototype, fell at 1:35; Chapter 21, seed 7, fell at 2:53 | Seed 7, fell at 2:53 |
| `19_end_won.png` | A win, and the run's end after it | Prototype's win | John's win, 0.6 s and 2 s after 10:00 |
| `20_web_title.png` to `23_web_cards.png` | The web build in a phone-sized page: the title, a run's start, the first ring after a dev skip, and the first cards | No phone reference exists, so each is beside the same screen on Windows | Edge, headless and muted, as a phone held sideways, 844 by 390 at three times the pixels |

`tools` holds what made them: the picture program, `lookshots.cpp`, its plans and records, the web page's driver, `web_shot.mjs`, and `pair.py` and `pairs.sh`, which put the pairs together. "How They Were Made" says more.

## What Matters Most

1. **Nothing the owner approved has been undone.** Seed 7, played as Chapter 21's builder played it, draws what Chapter 21 drew: the same chamber, the same banner at 2:31, the same crowd at 2:39, the same swarm at 2:53 and the same fall at 2:53 (`04` to `07`, `17`). Chapter 28's arc, the tell and the tints are all there on top, and they look as they did. The last change to the look, decision 35's fixes after Codex's review, moved the flicker, the blink, the eyes' reach and the tell's ring into `flow/shown.h`, so the bot sees by them too. The code shows that every number came across unchanged: the flicker's 0.012 and 0.035, the blink every 2.5 to 4.5 seconds for 0.14 of one, and the ring from 48 to 12 pixels. The pictures agree. This isn't the drift Wickdown had.
2. **One screen reads worse than an approved look: the run's end.** The tally now runs down onto the caver. On a win, "Runs won" sits on the caver and its pick (`19`). After a fall, "A new best!" and "Runs won" sit on the fallen caver's pool of light, among the eyes (`17`, `18`, and the crop `now\falling_text.png`). The prototype drew the view drifted up, with the caver below the tally and a row of the upgrades taken between them. Chapter 21's stand-in had four lines that stopped short of the caver. The two lines the save added later, and the Elder line on a win, now reach it. The design already asks for the drift, the upgrades taken and the timing, so this is the stand-in showing its age, not a new mistake. But it's the one place where the game now reads worse than both references.
3. **The cave is still emptier than the prototype's.** The prototype's glowcaps glowed cyan on the floor at 2:31 (`03`), and its drips rippled. Neither is in the game yet, as the handover's "What's Left" says, so the floor between the fights is plainer than the one the owner first liked.

Everything else is the same or better, and three things read clearly better: the cards, the arc and the tell.

## Screen by Screen

### The Title (`01`)

The same. The title, the lamp's small pool, the fungus and "Press any key to light your lamp" are as Chapter 21 drew them, which was as the prototype drew them. The third line of help now names Esc or P and M, which is better than Chapter 21's, which left them out. The prototype's "F11 fills the screen" and "Sound off" lines aren't there, since F11 and the note at the foot came later in other forms.

### A Run's Start (`02`)

The same, with the arc added. The warm pool, the cracked floor, the pebbles, the puddles, the bones and the first crawler are as before. In John's run at 0:05, the footprints and the first sparks are there as in the prototype's. The pick's faint arc in front of the caver is the one new thing, and it doesn't hide anything.

### The Crowd: the Rings and the Swarm (`03` to `08`)

- **The first ring** (`03`): John's run at 2:31 and the prototype's are both at level 9, under the same banner, "They come from every side". The prototype's has more going on in the light: the glowcaps, a cloud of dust from the sweep, the sweep itself. John's shows the arc at its Backswing, front and back, and the crawlers in their tints. Both read at a glance.
- **After the dev skip** (`04`): the banner is "Drip bats. Step aside when one hangs still." rather than the ring's, since the skip brings the first pair of bats and the first ring in the same step. It was so in Chapter 21 too. Only the dev screen can do it, so no player sees it.
- **The busy minute** (`05` to `07`): frame for frame as in Chapter 21, with the arc and a tell (`06`, top right) added. The crowd's tints are a little warmer and more varied than Chapter 21's, as Chapter 28 meant.
- **The packed swarm** (`07`, `08`, `11`): a big crowd still packs into a honeycomb of round backs with red eyes, as in Chapter 21's `busy_after` and in all of Chapter 28's pictures. The design makes a crowd a wall, and the owner has played it so since Chapter 21, so it isn't drift. The prototype's crowds, in its pictures, were thinner, each crawler drawn whole with its legs. The crop `now\crawlers_close.png` shows a single crawler drawn nearly the same in all three builds. In the prototype, a crawler shows its red eyes in the light too. Since Chapter 21, its head glows pale instead.
- **The wedge of shadow** (`07`, `12`, `16`): a stalagmite beside the caver still throws a very large black wedge, as Chapter 21's builder said it would, and as is still left for John to judge.

### A Bat's Tell (`09`, `10`)

The same as Chapter 28's, or better. The red eyes and the white ring that closes and blinks are all there, and they still read against the swarm (`11`) and in the dark (`09`). In `10`, Chapter 28's two zooms show the ring grey and these show it white. The code hasn't changed since. The ring blinks between full white and a dim grey, and Chapter 28's stills caught the dim half. The ring still loses its bottom row of pixels, as Chapter 28's builder found. That's the software renderer that the offscreen pictures are drawn with. Once, in `12`, a tell at the top of the view sat behind the clock. The clock's digits have a dark backing, so both still read (`now\hud_tell.png`).

### The Pick's Arc (`11` to `13`)

The same as Chapter 28's. Wide Swing's arc is wider (`11`). Backswing's twin is behind (`12`). Long Haft's arc is longer (`13`). With Backswing and a wide enough swing, the arc is drawn as one closed circle with no sides (`09` at 6:50, and `16`). The owner called the arc "[...]" in his fifth playtest, and nothing about it has changed.

### The Upgrade Choice (`14`, `15`)

Better. The cards are the prototype's cards, with each one now showing what its number is and what it will be once taken, such as "Your pick's reach 32 > 36.8", with its pips lit for the levels already taken. Beneath them, "Your upgrades" lists every upgrade taken, with its icon and its levels, in up to three rows (`15`). "Level up" moved up a little to make room, and the cards are still easy to read.

### The Dark Near the End (`16`)

Darker than the prototype's, on purpose. The prototype's picture at 9:01 is from a run with Bright Lamp at 5. Its win picture shows the sun at 5, and it looks like the same run: level 24 at 9:01 and 26 at the end. So its light reached far past the end lamp. John's run took Bright Lamp once. Beyond that, the lamp now ends at 48 pixels where the prototype's ended at 58, which is decision 33's change for 0.5.0. So by 9:50 the light is a small disc, and the arc's closed circle, at Long Haft's full reach, lies close to where the light fades. The rest is eyes and the sparks he left behind. That's the Dark the design means, and John won this run on it in his fifth playtest. One thing is harsher than anything either reference showed: at 9:50, a stalagmite beside the caver blacks out about a third of what light is left.

### The Run's End (`17` to `19`)

This screen reads worse than the prototype's, as "What Matters Most" says:

- **After a fall** (`17`, `18`): the heading, "You lasted 2:53." and the tally are as before. Below them, "A new best!" and "Runs won" are new since Chapter 21, and they sit on the fallen caver's pool, by a crawler's eye. In the prototype, the view had drifted up, so the eyes ringing the caver lay below the tally, with "Best 1:35" and the upgrades taken between them.
- **After a win** (`19`): "The dark draws back." reads well, the sparks fly in, and the light swells. On the results, though, "Runs won 1" is on top of the caver. The prototype put its caver below a row of seven upgrade icons with their levels.
- **Still missing:** the results come as soon as Enter can go again, rather than 3.4 or 4.5 seconds after the end, and they don't list the upgrades taken. Both are decision 23's stand-in, and both are on the handover's list.

### The Web Build in a Phone-Sized Page (`20` to `23`)

It fits, and it's sharp, but its words are small. The canvas fills the page, 2,532 by 1,170 pixels. The view is drawn at a whole three times, 1,920 by 1,080, with bars at the sides, so nothing blurs. At a phone's size the game's 7-pixel letters come to about 7.6 of the page's points. They can be read in these pictures. On a phone held at arm's length they'd be small, which is why `docs/DESIGN.md` leaves phones out: the browser build is for computers. The title asked "Press any key to hear the cave", as it should. A key started the sound and a second lit the lamp. A tap started the sound but couldn't light the lamp, which is right by decision 26: touch is out of scope. None of this has drifted, since there was never a phone look to drift from.

## What's Drifted, and What I'd Do

| | What | From a player's side | What I'd do | Size |
|---|---|---|---|---|
| 1 | The run's end runs onto the caver | "Runs won" sits on the caver after a win, and the new lines sit among the fallen caver's eyes after a fall. Both references kept the text and the scene apart | Do the rest of decision 23 as one job: drift the view up after a fall, as the design says, and after a win too, as the prototype did; list the upgrades taken under the tally, reusing the cards' and pause screen's `drawTaken`; and the 3.4 and 4.5 second timing. It's all in the look and the flow, so no golden run changes | About 200 to 300 lines with tests: `look/screens.cpp`, the view's corner in `look/look.cpp`, `look/fit.h` with `tests/look_fit_tests.cpp`, and the flow's timing with its tests. The drift alone is about 40 to 60 |
| 2 | No glowcaps and no drips | The floor is plainer than the prototype's, with no cyan glowcaps and no ripples. The art's picture, the sound's heal and the plink are ready | Bring them in the rules, as the handover lists. Glowcaps were tried in a copy and moved the bot's wins by no more than chance. Each changes play, so each raises the version and saves the golden runs again | Medium: about 150 to 250 lines with tests for glowcaps, and about 100 to 200 for drips, the look and the sound included |
| 3 | The wedge at the end | Not drift, since it's been left for John since Chapter 21. But with the end lamp at 48, a stalagmite beside the caver can black out a third of the light that's left (`16`, 9:50) | Ask John, now that he's played to 10:00 with it. If he wants it softer: shorten the wedge, or lift its dark a little near the stalagmite, in the look alone | Small: about 20 to 40 lines in `drawStalagmiteShadows`, in `look/light.cpp`. The rules don't count shadows (decision 7) |

I'd leave the rest as it is:
- the packed swarm, which is the design's wall and which the owner has played since Chapter 21;
- the darker end, which was chosen for balance and which John won on;
- the tell's ring behind the clock, which still reads;
- the dev skip's banner, which only we see;
- the small words on a phone, since phones are out of scope.

One thing outside the look came up. The bot sees by `flow/shown.h`, and its `glimpseOf` counts a creature inside the lamp's reach as seen even when it's in a stalagmite's shadow, which the screen draws dark. So the bot still sees a little more than the screen shows, inside the wedges. Decision 35 meant to close gaps of that kind. Whether this one matters is the lead's call. It's small, since a wedge is rarely near the bot for long. If the wedge is softened (item 3), the gap narrows by itself.

## What Reads Better Now

- **The cards,** with each number now and once taken, and the upgrades taken beneath (`14`, `15`).
- **The pick's arc,** which shows where the next swing goes and how far it reaches (`11` to `13`).
- **The bat's tell,** a white ring closing on red eyes, which reads against the swarm and in the dark (`09`, `10`).
- **The tinted crawlers,** whose crowd now reads as many creatures (`06`).
- **The title's help,** which now names pausing and the sound (`01`).
- **The run's end,** which says "A new best!" and how many runs you've won (`18`), though it says them in the wrong place.

## How They Were Made

- **The copy:** `main` at `6bd3ee3`, cloned into `%TEMP%\wickstand-ch29-look\wickstand`. It was built with its `windows-release` preset in Visual Studio's x64 tools, and with its `web` preset, using Emscripten set up as `check.cmd` sets it up. That means `EM_FROZEN_CACHE=1` and no `emsdk_env.bat`, run from the copy's folder, never from `C:\_tools`. Nothing in `C:\_tools` is newer than the brief. Every build and program ran pinned to six processors (`start /affinity 3F`, and `-j 6`).
- **The one change to the copy:** a picture program, `tools\lookshots.cpp`, kept outside the copy and added to the copy's `CMakeLists.txt` as one target (`tools\CMakeLists-addition.txt`). The game's own code wasn't touched. `check.cmd` wasn't run, since nothing in the game changed.
- **The pictures:** `lookshots` draws the real `Flow` and `Look` into a 1280 by 720 window under `SDL_VIDEO_DRIVER=offscreen`, with SDL's software renderer and `SDL_AUDIO_DRIVER=dummy`. It draws every frame, at sixty a second of real time, since the look's effects move by the real clock.
  - `lookshots seven` is Chapter 21's script again. It drives the dev screen with its own presses, as Chapter 21's builder's harness did: the skip to 2:30, then the health. Its record is `tools\records\seven-record.txt`. The replay tool gives it `a502bf981ef12e6c`, the fingerprint the program printed at its end.
  - `lookshots follow` makes a record's run again through the flow: its steps a frame at a time, each frame's steps with one steering, as the game takes them; the lamp lit where the record lights it; and each card taken by its place after the cards' 0.4 seconds. For John's record, the run's own record at the end was the record followed, line for line. Its fingerprint, `941987c0f244d3e1`, is the one `replay.exe` prints for his record. The bot's three runs were followed the same way, but their pictures came before their records ended, so they weren't checked to the end.
  - **The pictures' moments** are in the plans, in `tools\plans`. A tell is pictured as Chapter 28's were: a bat in its tell within 120 pixels of the caver, its ring about half closed, with at least four crawlers within 90. For Backswing and Long Haft, the bot's runs never met that, so a looser rule found theirs: within 160 pixels, any crawlers, and the upgrade taken.
- **The bot's runs:** `batch.exe --runs 6 --first 1 --take <upgrade> --cards random`, and from each batch, the seed that took its upgrade and showed it best. Those records are in `tools\records`.
- **The web pages:** the `web` preset's page was served on 127.0.0.1 by `web_shot.mjs`, run in Emscripten's Node. The same script shows the page in Edge, headless and muted, with a profile of its own in the temp folder, as a phone held sideways, 844 by 390 at three times the pixels, with touch. It presses keys as `tools\plans\phone.plan` says, with F1 for the dev screen's skip.
- **The pairs:** `pair.py` scales each picture to 720 high and sets them side by side under their names, and `pairs.sh` makes all 23.
- **Nothing was downloaded, and nothing was written to the Desktop.**

### Worth Knowing

- **The software renderer:** the offscreen driver draws with SDL's software renderer, so a ring loses its bottom row and fine detail may differ a little from the game on a graphics card. Every picture here, and every reference, was drawn the same way.
- **Stills:** the pictures can't show motion, the flicker or the blink.
- **Late frames:** with four picture programs running at once, some frames took longer than a sixtieth of a second. Their effects, the dust, ichor and sweeps, then moved a little ahead of the run for that frame. That can't change the run itself, which the record checks show.
- **John's run in two passes:** I stopped the first pass by mistake after its tenth picture, the cards at 7:54. A second pass followed the same record from the start without drawing, then drew at full pace from 8:40 for the last five pictures. It ended with the record check above.
- **The prototype's moments:** its pictures came from its own harness and its own rules, so its seeds can't be played again here. Its pairs are matched by time and level instead, which is closest at 2:31, where both runs are at level 9.
